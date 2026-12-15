// Run from the repository root with the EtherCAT cable connected.
#include "youbot/EthercatMaster.hpp"
#include "youbot/YouBotJoint.hpp"
#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

namespace {
volatile std::sig_atomic_t stopping = 0;
void requestStop(int) {
  stopping = 1;
}

void monitor() {
  using namespace std::chrono;
  auto& master = youbot::EthercatMaster::getInstance("youbot-ethercat.cfg", "./config/", true);
  std::cout << "Controllers: " << master.getNumberOfSlaves() << std::endl;
  youbot::YouBotJoint joint(1, "./config/");
  const auto start = steady_clock::now();
  auto nextReport = start;
  bool previous = false;
  while (!stopping) {
    const auto now = steady_clock::now();
    bool online = master.isEtherCATConnectionEstablished();
    if (online != previous || now >= nextReport) {
      youbot::YouBotSlaveMsg data;
      if (online) {
        try {
          joint.getData(data);
        } catch (const youbot::EtherCATConnectionException&) {
          online = false;
        }
      }
      std::cout << duration_cast<milliseconds>(now - start).count() << " ms ";
      if (online) {
        std::cout << "ONLINE joint1 ticks=" << data.stctInput.actualPosition
                  << " rpm=" << data.stctInput.actualVelocity
                  << " flags=0x" << std::hex << data.stctInput.errorFlags << std::dec;
      } else {
        std::cout << "OFFLINE";
      }
      std::cout << std::endl;
      previous = online;
      nextReport = now + milliseconds{500};
    }
    std::this_thread::sleep_for(milliseconds{20});
  }
}
}

int main() {
  std::signal(SIGINT, requestStop);
  std::signal(SIGTERM, requestStop);
  int result = 0;
  try {
    monitor();
  } catch (const std::exception& error) {
    std::cerr << error.what() << std::endl;
    result = 1;
  }
  youbot::EthercatMaster::destroy();
  return result;
}
