#include "youbot/YouBotBase.hpp"
#include <array>
#include <chrono>
#include <csignal>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <termios.h>
#include <unistd.h>

namespace {
using namespace youbot;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

volatile std::sig_atomic_t interrupted = 0;
void interrupt(int) {
  interrupted = 1;
}

constexpr int motorRpm = 50;
constexpr auto pulseTime = 500ms;
constexpr std::array<const char*, 4> names{"front left", "front right", "rear left", "rear right"};
using Speeds = std::array<int, 4>;

class Stand {
 public:
  explicit Stand(EthercatMasterWithThread& master) : master(master), base("youbot-base", "./config/") {}

  void run() {
    std::cout << "Wheels off the ground. Keep clear. Ctrl+C exits.\n"
              << "status | enable | init (may turn ALL wheels) | stop | quit\n"
              << "1+ 1- ... 4+ 4- (one motor, +/-50 rpm for 500 ms) | all (1..4 sequentially)\n"
              << "lock-test (wheel 1, then software stop) | lock | release | probe | recovery\n"
              << "forward | backward | left | right | rotate-left | rotate-right (500 ms)\n";
    std::string command;
    while (!interrupted) {
      // Never replay commands typed during a pulse or a link interruption.
      tcflush(STDIN_FILENO, TCIFLUSH);
      std::cout << (master.isEtherCATConnectionEstablished() ? "ONLINE" : "OFFLINE")
                << (master.isMotionEnabled() ? " ENABLED" : " DISABLED") << " > ";
      if (!std::getline(std::cin, command) || interrupted || command == "quit")
        break;
      try {
        execute(command);
      } catch (const std::exception& error) {
        lock();
        master.AutomaticReceiveOn(true);
        master.AutomaticSendOn(true);
        std::cerr << "Aborted: " << error.what() << ". Motion locked.\n";
      }
    }
  }

  ~Stand() {
    lock();
    std::this_thread::sleep_for(50ms);
  }

 private:
  EthercatMasterWithThread& master;
  YouBotBase base;
  bool initialized = false;

  void lock() {
    master.setEmergencyStopActive(true);
    initialized = false;
  }

  Speeds speeds() {
    Speeds values{};
    for (unsigned i = 0; i < values.size(); ++i) {
      JointSensedRoundsPerMinute reading;
      base.getBaseJoint(i + 1).getData(reading);
      values[i] = reading.rpm;
    }
    return values;
  }

  void checkStopped() {
    const auto deadline = Clock::now() + 1500ms;
    int stable = 0;
    while (!interrupted && Clock::now() < deadline) {
      if (speeds() == Speeds{}) {
        if (++stable == 10)
          return;
      } else {
        stable = 0;
      }
      std::this_thread::sleep_for(10ms);
    }
    throw std::runtime_error("Could not confirm all motors stopped");
  }

  void stop() {
    for (unsigned i = 1; i <= names.size(); ++i)
      base.getBaseJoint(i).stopJoint();
    checkStopped();
  }

  void requireEnabled() {
    if (interrupted || !master.isEtherCATConnectionEstablished() || !master.isMotionEnabled())
      throw std::runtime_error("Motion interrupted or disabled");
  }

  void pulse(unsigned wheel, int rpm, bool testLock = false) {
    requireEnabled();
    checkStopped();
    std::cout << "Wheel " << wheel << " (" << names[wheel - 1] << "), target " << rpm << " rpm\n" << std::flush;
    base.getBaseJoint(wheel).setData(JointRoundsPerMinuteSetpoint(rpm));
    const auto deadline = Clock::now() + pulseTime;
    int measured = 0;
    while (!interrupted && Clock::now() < deadline) {
      requireEnabled();
      const auto values = speeds();
      for (unsigned i = 0; i < values.size(); ++i) {
        if (i + 1 != wheel && values[i] != 0)
          throw std::runtime_error("Unexpected motion on another wheel");
      }
      measured = values[wheel - 1];
      if ((rpm > 0 && measured < 0) || (rpm < 0 && measured > 0))
        throw std::runtime_error("Motor turned in the wrong direction");
      std::this_thread::sleep_for(10ms);
    }
    requireEnabled();
    if (testLock) {
      lock();
      checkStopped();
    } else {
      stop();
    }
    std::cout << "Measured " << measured << " rpm before stop. All motors stopped.\n";
    if (measured == 0)
      throw std::runtime_error("No rotation measured");
  }

  void checkBlockedCommand() {
    if (master.isMotionEnabled()) {
      std::cout << "Probe requires disabled motion.\n";
      return;
    }
    checkStopped();
    auto& joint = base.getBaseJoint(1);
    joint.setData(JointRoundsPerMinuteSetpoint(motorRpm));
    for (int i = 0; i < 25; ++i) {
      YouBotSlaveMsg data;
      joint.getData(data);
      if (interrupted || master.isMotionEnabled() || data.stctOutput.controllerMode != MOTOR_STOP || speeds() != Speeds{})
        throw std::runtime_error("Blocked command check failed");
      std::this_thread::sleep_for(10ms);
    }
    std::cout << "PASS: command discarded, MOTOR_STOP retained, all motors stationary.\n";
  }

  void recovery() {
    requireEnabled();
    stop();
    requireEnabled();
    initialized = false;
    std::cout << "Stopped. Waiting for link loss on the stand (60 s).\n" << std::flush;
    const auto deadline = Clock::now() + 60s;
    while (!interrupted && master.isMotionEnabled() && Clock::now() < deadline)
      std::this_thread::sleep_for(10ms);
    if (interrupted || master.isMotionEnabled())
      throw std::runtime_error("No link loss observed");
    std::cout << "Motion disabled. Waiting for EtherCAT recovery.\n" << std::flush;
    while (!interrupted && !master.isEtherCATConnectionEstablished())
      std::this_thread::sleep_for(50ms);
    if (interrupted || master.isMotionEnabled())
      throw std::runtime_error("Recovery interrupted or unexpectedly enabled");
    checkStopped();
    std::cout << "ONLINE and stopped. Use probe, then enable, init and a fresh command.\n";
  }

  void drive(int x, int y, int turn) {
    requireEnabled();
    checkStopped();
    base.setBaseVelocity(x * 0.01 * meter_per_second, y * 0.01 * meter_per_second,
                         turn * 0.025 * radian_per_second);
    const auto deadline = Clock::now() + pulseTime;
    Speeds measured{};
    while (!interrupted && Clock::now() < deadline) {
      requireEnabled();
      measured = speeds();
      std::this_thread::sleep_for(10ms);
    }
    stop();
    const Speeds expectedSigns{-x + y + turn, x + y + turn, -x - y + turn, x - y + turn};
    for (unsigned i = 0; i < measured.size(); ++i) {
      std::cout << names[i] << ": " << measured[i] << " rpm\n";
      if (measured[i] == 0 || (measured[i] > 0) != (expectedSigns[i] > 0))
        throw std::runtime_error("Unexpected wheel direction or no rotation");
    }
    std::cout << "Stopped. Verify wheel directions visually.\n";
  }

  void execute(const std::string& command) {
    if (command == "status") {
      const auto values = speeds();
      for (unsigned i = 0; i < values.size(); ++i)
        std::cout << i + 1 << " " << names[i] << ": " << values[i] << " rpm\n";
    } else if (command == "lock") {
      lock();
      checkStopped();
    } else if (command == "release") {
      master.setEmergencyStopActive(false);
    } else if (command == "enable") {
      if (!master.isMotionEnabled()) {
        initialized = false;
        checkStopped();
        if (!master.enableMotion()) {
          std::cout << "Enable refused. Check the link and software lock.\n";
          return;
        }
        checkStopped();
      }
    } else if (command == "stop") {
      stop();
    } else if (command == "probe") {
      checkBlockedCommand();
    } else if (command == "recovery") {
      recovery();
    } else if (command == "init") {
      requireEnabled();
      checkStopped();
      base.doJointCommutation();
      requireEnabled();
      stop();
      initialized = true;
      std::cout << "Commutation complete. All motors stopped.\n";
    } else if (!initialized || !master.isMotionEnabled()) {
      std::cout << "Motion tests require enable followed by init.\n";
    } else if (command.size() == 2 && command[0] >= '1' && command[0] <= '4' &&
               (command[1] == '+' || command[1] == '-')) {
      pulse(command[0] - '0', command[1] == '+' ? motorRpm : -motorRpm);
    } else if (command == "all") {
      for (unsigned i = 1; i <= names.size(); ++i)
        pulse(i, motorRpm);
    } else if (command == "lock-test") {
      pulse(1, motorRpm, true);
    } else if (command == "forward") {
      drive(1, 0, 0);
    } else if (command == "backward") {
      drive(-1, 0, 0);
    } else if (command == "left") {
      drive(0, 1, 0);
    } else if (command == "right") {
      drive(0, -1, 0);
    } else if (command == "rotate-left") {
      drive(0, 0, 1);
    } else if (command == "rotate-right") {
      drive(0, 0, -1);
    } else {
      std::cout << "Unknown command.\n";
    }
  }
};
} // namespace

int main() {
  if (!isatty(STDIN_FILENO)) {
    std::cerr << "Use an interactive terminal on a test stand.\n";
    return 1;
  }
  std::cout << "Confirm all wheels are raised, the work area is clear and hardware E-stop is ready. Type STAND: ";
  std::string confirmation;
  if (!std::getline(std::cin, confirmation) || confirmation != "STAND")
    return 1;
  struct sigaction action{};
  action.sa_handler = interrupt;
  sigemptyset(&action.sa_mask);
  sigaction(SIGINT, &action, nullptr);
  sigaction(SIGTERM, &action, nullptr);
  int result = 0;
  try {
    auto& master = youbot::EthercatMaster::getInstance("youbot-ethercat.cfg", "./config/", true);
    Stand stand(dynamic_cast<youbot::EthercatMasterWithThread&>(master));
    stand.run();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    result = 1;
  }
  youbot::EthercatMaster::destroy();
  return result;
}
