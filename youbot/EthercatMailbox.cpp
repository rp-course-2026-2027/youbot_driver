#include "youbot/EthercatMailbox.hpp"

#include <cstdint>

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

bool sendTmclMailbox(ecx_contextt& context, const YouBotSlaveMailboxMsg& message, int timeout) {
  const auto& slave = context.slavelist[message.slaveNumber];
  if (slave.mbx_l < tmclMessageSize || slave.mbx_l > EC_MAXMBX ||
      !ecx_mbxempty(&context, message.slaveNumber, timeout))
    return false;

  const auto& output = message.stctOutput;
  ec_mbxbuft buffer{
    output.moduleAddress, output.commandNumber, output.typeNumber, output.motorNumber,
    static_cast<uint8>(output.value >> 24), static_cast<uint8>(output.value >> 16),
    static_cast<uint8>(output.value >> 8), static_cast<uint8>(output.value)
  };
  return ecx_FPWR(&context.port, slave.configadr, slave.mbx_wo, slave.mbx_l, buffer, EC_TIMEOUTRET) > 0;
}

bool receiveTmclMailbox(ecx_contextt& context, YouBotSlaveMailboxMsg& message, int timeout) {
  const auto& slave = context.slavelist[message.slaveNumber];
  if (slave.mbx_rl < tmclMessageSize || slave.mbx_rl > EC_MAXMBX)
    return false;

  // youBot sends raw TMCL bytes at the start of the mailbox. SOEM 2's
  // ecx_mbxreceive expects an EtherCAT mailbox header at that position.
  auto& port = context.port;
  const auto address = slave.configadr;
  osal_timert timer;
  osal_timer_start(&timer, timeout);
  ec_mbxbuft buffer;
  uint16 status = 0;
  while (readMailboxStatus(port, address, status, timeout, timer)) {
    if (ecx_FPRD(&port, address, slave.mbx_ro, slave.mbx_rl, buffer, EC_TIMEOUTRET) > 0) {
      auto& input = message.stctInput;
      input.replyAddress = buffer[0];
      input.moduleAddress = buffer[1];
      input.status = buffer[2];
      input.commandNumber = buffer[3];
      input.value = (std::uint32_t{buffer[4]} << 24) | (std::uint32_t{buffer[5]} << 16) |
                    (std::uint32_t{buffer[6]} << 8) | std::uint32_t{buffer[7]};
      return true;
    }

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
  }
  return false;
}

} // namespace youbot::detail
