#include "youbot/EthercatMailbox.hpp"

#include <cstdint>
#include <iostream>

namespace youbot::detail {
namespace {

constexpr int tmclMessageSize = 8;
constexpr int mailboxPollInterval = 200;
constexpr uint16 mailboxFull = 0x0008;
constexpr uint16 repeatRequest = 0x0200;
constexpr uint8 repeatAcknowledged = 0x02;

bool readMailboxStatus(ecx_portt& port, uint16 address, uint16& status, int timeout, osal_timert& timer) {
  do {
    uint16 rawStatus = 0;
    if (ecx_FPRD(&port, address, ECT_REG_SM1STAT, sizeof(rawStatus), &rawStatus, EC_TIMEOUTRET) > 0) {
      status = etohs(rawStatus);
      if (status & mailboxFull)
        return true;
    }
    if (timeout > mailboxPollInterval)
      osal_usleep(mailboxPollInterval);
  } while (!osal_timer_is_expired(&timer));
  return false;
}

} // namespace

void fixupMailboxSizes(ecx_contextt& context) {
  for (int slave = 1; slave <= context.slavecount; ++slave) {
    auto& sl = context.slavelist[slave];
    if (sl.mbx_l == 0 && sl.mbx_wo > 0 && sl.mbx_ro > sl.mbx_wo) {
      const uint16 inferred = sl.mbx_ro - sl.mbx_wo;
      std::cerr << "[MBX FIXUP] slave=" << slave
                << " mbx_wo=" << sl.mbx_wo << " mbx_ro=" << sl.mbx_ro
                << " inferred size=" << inferred << std::endl;
      sl.mbx_l = inferred;
      if (sl.mbx_rl == 0) {
        sl.mbx_rl = inferred;
      }
      // Update and rewrite the mailbox sync managers so the slave accepts
      // mailbox traffic even though SOEM configured them with length 0.
      sl.SM[0].SMlength = htoes(sl.mbx_l);
      sl.SM[1].SMlength = htoes(sl.mbx_rl);
      ecx_FPWR(&context.port, sl.configadr, ECT_REG_SM0, sizeof(ec_smt) * 2,
               &sl.SM[0], EC_TIMEOUTRET3);
    }
  }
}

bool sendTmclMailbox(ecx_contextt& context, const YouBotSlaveMailboxMsg& message, int timeout) {
  const auto& slave = context.slavelist[message.slaveNumber];
  std::cerr << "[MBX SEND] slave=" << message.slaveNumber
            << " mbx_l=" << slave.mbx_l << " mbx_wo=" << slave.mbx_wo
            << " cmd=" << (int)message.stctOutput.commandNumber
            << " type=" << (int)message.stctOutput.typeNumber << std::endl;
  if (slave.mbx_l < tmclMessageSize || slave.mbx_l > EC_MAXMBX) {
    std::cerr << "[MBX SEND] FAIL: bad mbx_l" << std::endl;
    return false;
  }
  if (!ecx_mbxempty(&context, message.slaveNumber, timeout)) {
    std::cerr << "[MBX SEND] FAIL: mbxempty timeout=" << timeout << std::endl;
    return false;
  }

  const auto& output = message.stctOutput;
  ec_mbxbuft buffer{
    output.moduleAddress, output.commandNumber, output.typeNumber, output.motorNumber,
    static_cast<uint8>(output.value >> 24), static_cast<uint8>(output.value >> 16),
    static_cast<uint8>(output.value >> 8), static_cast<uint8>(output.value)
  };
  int wkc = ecx_FPWR(&context.port, slave.configadr, slave.mbx_wo, slave.mbx_l, buffer, EC_TIMEOUTRET);
  std::cerr << "[MBX SEND] FPWR wkc=" << wkc << std::endl;
  return wkc > 0;
}

bool receiveTmclMailbox(ecx_contextt& context, YouBotSlaveMailboxMsg& message, int timeout) {
  const auto& slave = context.slavelist[message.slaveNumber];
  std::cerr << "[MBX RECV] slave=" << message.slaveNumber
            << " mbx_rl=" << slave.mbx_rl << " mbx_ro=" << slave.mbx_ro
            << " timeout=" << timeout << std::endl;
  if (slave.mbx_rl < tmclMessageSize || slave.mbx_rl > EC_MAXMBX) {
    std::cerr << "[MBX RECV] FAIL: bad mbx_rl" << std::endl;
    return false;
  }

  // youBot sends raw TMCL bytes at the start of the mailbox. SOEM 2's
  // ecx_mbxreceive expects an EtherCAT mailbox header at that position.
  auto& port = context.port;
  const auto address = slave.configadr;
  osal_timert timer;
  osal_timer_start(&timer, timeout);
  ec_mbxbuft buffer;
  uint16 status = 0;
  int loops = 0;
  while (readMailboxStatus(port, address, status, timeout, timer)) {
    std::cerr << "[MBX RECV] loop=" << loops << " SM1STAT=0x" << std::hex << status << std::dec << std::endl;
    int wkc = ecx_FPRD(&port, address, slave.mbx_ro, slave.mbx_rl, buffer, EC_TIMEOUTRET);
    if (wkc > 0) {
      auto& input = message.stctInput;
      input.replyAddress = buffer[0];
      input.moduleAddress = buffer[1];
      input.status = buffer[2];
      input.commandNumber = buffer[3];
      input.value = (std::uint32_t{buffer[4]} << 24) | (std::uint32_t{buffer[5]} << 16) |
                    (std::uint32_t{buffer[6]} << 8) | std::uint32_t{buffer[7]};
      std::cerr << "[MBX RECV] OK bytes="
                << (int)buffer[0] << " " << (int)buffer[1] << " " << (int)buffer[2] << " " << (int)buffer[3] << " "
                << (int)buffer[4] << " " << (int)buffer[5] << " " << (int)buffer[6] << " " << (int)buffer[7]
                << std::endl;
      return true;
    }
    std::cerr << "[MBX RECV] FPRD lost wkc=" << wkc << std::endl;

    // If the mailbox read was lost, request a repeat through SyncManager 1.
    status ^= repeatRequest;
    uint16 rawStatus = htoes(status);
    if (ecx_FPWR(&port, address, ECT_REG_SM1STAT, sizeof(rawStatus), &rawStatus, EC_TIMEOUTRET) <= 0)
      return false;

    const auto expectedAck = static_cast<uint8>((status >> 8) & repeatAcknowledged);
    while (!osal_timer_is_expired(&timer)) {
      uint8 control = 0;
      if (ecx_FPRD(&port, address, ECT_REG_SM1CONTR, sizeof(control), &control, EC_TIMEOUTRET) > 0 &&
          (control & repeatAcknowledged) == expectedAck)
        break;
      if (timeout > mailboxPollInterval)
        osal_usleep(mailboxPollInterval);
    }
    if (osal_timer_is_expired(&timer))
      return false;
    ++loops;
  }
  std::cerr << "[MBX RECV] FAIL: timeout, loops=" << loops << std::endl;
  return false;
}

} // namespace youbot::detail
