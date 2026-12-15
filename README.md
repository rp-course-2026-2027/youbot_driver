# youBot Driver

A C++17 library for controlling the KUKA youBot base, arm, and gripper over EtherCAT. Use `YouBotBase` and `YouBotManipulator` for subsystem control and `YouBotJoint` for direct access to individual motors. The driver supports EtherCAT communication with or without a background thread.

## Get the source

Clone the driver and its SOEM submodule together.

```sh
git clone --recurse-submodules https://github.com/rp-course-2026-2027/youbot_driver.git
cd youbot_driver
```

The `SOEM/` submodule pins [SOEM v2.0.1](https://github.com/OpenEtherCATsociety/SOEM/releases/tag/v2.0.1). CMake builds SOEM from that directory and links it statically into `libYouBotDriver.so`.

## Build on Ubuntu 26.04

The Docker workflow requires Docker Compose and Make on the host. From the repository root, build the image and open a shell in the container.

```sh
make build
make run
```

On Linux, `make run` uses host networking and the `NET_RAW` capability to access the EtherCAT interface. The repository is mounted at `/workspace`. Run these commands inside the container to compile the driver.

```sh
./scripts/build.sh
```

The build script also works on a Linux host with CMake 3.28 or newer, a C/C++ toolchain with C++17 support, and Boost development headers. Building the hardware tests also requires `pkg-config` and CppUnit 1.12 or newer. The Docker image includes these dependencies.

| Build output | Description |
| --- | --- |
| `build/lib/libYouBotDriver.so` | Shared driver library |
| `build/lib/libsoem.a` | Static SOEM library used by the driver |
| `build/bin/displayIpAddress` | Utility for displaying IP addresses |
| `build/bin/base_arm_gripper_test` | Hardware test suite for the base, arm, and gripper |

To build the driver without the hardware test suite, configure with `-DYOUBOT_BUILD_HARDWARE_TESTS=OFF`. The suite can move the wheels and arm. Run it on a test stand with the wheels off the ground and the arm clear.

## Install

Install the libraries, headers, configuration files, and executables into a local prefix.

```sh
cmake --install build --prefix "$PWD/build/install"
```

The driver library is installed under `lib/`. The include roots are `include/youbot/youbot/` for driver headers and `include/` for SOEM headers. Robot configuration files are installed under `config/`.

## Connect to a robot

Set `EthernetDevice` in [config/youbot-ethercat.cfg](config/youbot-ethercat.cfg) to the Linux interface connected to the robot. The default is `eth0`. Run the application in an environment with access to that interface.

The application that loads the driver needs permission to open a raw Ethernet socket. On Linux, you can grant that permission to the executable with `setcap` from the `libcap2-bin` package. Replace `./your-program` with the application path.

```sh
sudo setcap cap_net_raw+ep ./your-program
```

Apply the capability again after rebuilding or replacing the executable.

For joint control, use `YouBotJoint::setData` with a setpoint such as `JointVelocitySetpoint`, or `getData` with a reading such as `JointSensedCurrent`. Use joint parameter classes to read or change controller configuration. Examples are available in [youbot_applications](https://github.com/youbot/youbot_applications).

## Check recovery on the robot

Set `EthernetDevice` in `config/youbot-ethercat.cfg` and connect the robot before starting the monitor. Inside the container opened by `make run`, run the following commands.

```sh
./scripts/build-recovery.sh
./scripts/recovery.sh
```

The first script builds the monitor and its dependencies. The second starts the threaded EtherCAT master with motion disabled. It prints `ONLINE` or `OFFLINE` and shows readings from the first controller while connected. Output is appended to `recovery.log` in the repository root. Press Ctrl+C to exit.

## Interactive wheel tests

Use a secured stand with all four wheels off the ground. Keep the work area clear and the physical emergency stop accessible. Stop other EtherCAT masters before starting. Run these commands inside the container.

```sh
./scripts/build-motion.sh
./scripts/motion.sh
```

Confirm the setup by typing `STAND`. Enter one command at a time and wait for the next prompt. Commands entered during a test are discarded. The prompt shows the state at the time it was printed. Use `status` for current readings.

| Commands in order | Expected result |
| --- | --- |
| `status`, `probe` | All four motors report zero rpm. The driver discards a wheel 1 speed request while disabled. |
| `enable`, `init` | Explicitly authorize motion and run commutation. Initialization may turn all four wheels for several seconds. |
| `1+`, `1-` | Front left motor runs at a requested +50 or −50 motor rpm for 500 ms per command. Check measured rpm and the physical wheel. Use 2, 3 or 4 for the other wheels. |
| `all` | Front left, front right, rear left and rear right run in sequence. Check physical order. |
| `lock-test`, `probe`, `release`, `probe` | The software lock stops wheel 1. Both probes must pass. Releasing the lock keeps motion disabled. |
| `enable`, `init`, `recovery` | Wait for the stopped message. If permitted on the stand, disconnect the EtherCAT cable within 60 seconds, then reconnect it. Expect ONLINE and DISABLED. |
| `probe`, `enable`, `init`, `1+` | A blocked command is discarded. A fresh command turns wheel 1. |
| `forward`, `backward`, `left`, `right`, `rotate-left`, `rotate-right` | Each command requests 0.01 m/s translation or 0.025 rad/s rotation for 500 ms. Compare wheel directions with the printed feedback. |

`stop` requests a motor stop at the prompt. `lock` engages the software lock. `quit` exits. Ctrl+C requests an exit, which can be delayed during commutation or other blocking driver calls. Use the physical emergency stop for an emergency. This program simulates the software stop input and has no physical button integration. After a fault inspect the stand and link before releasing the lock and authorizing motion again.

## Recover from an EtherCAT interruption

In background-thread mode, the driver checks the EtherCAT working counter against the expected value for the configured chain. The first incomplete exchange disables motion and clears buffered setpoints, active trajectories, and pending mailbox requests. When the configured error threshold is reached, the driver starts recovery probes. If a probe fails, retries are spaced at 250 ms, 500 ms, 1 s, and then 2 s. The same process and EtherCAT socket stay open.

The driver sends `MOTOR_STOP` while checking the connection. It reports the connection restored once every configured device is operational (`OP`) and three consecutive exchanges complete. The application can resume reading data at that point. Handle `EtherCATConnectionException` from joint methods during the interruption so the application keeps running.

Movement starts disabled. In background-thread mode, use the master interface to supply the physical emergency-stop signal and enable motion on a separate operator action.

- Call `setEmergencyStopActive(true)` when the hardware signal indicates a stop, even if EtherCAT still exchanges data. Keep the physical stop circuit responsible for stopping the robot.
- Call `setEmergencyStopActive(false)` when that signal clears. The transport can recover automatically and the motion lock remains engaged.
- Call `enableMotion()` after the operator explicitly authorizes movement. It returns `false` while the link is unavailable or the emergency stop is active. Submit fresh setpoints or trajectories after it succeeds. This authorization is also required before startup routines that move or initialize the joints, such as `doJointCommutation()` and calibration.

An external supervisor must restart the application if its process exits. Use a restart delay so a disconnected robot does not cause a tight restart loop. Each new master starts with motion disabled. If the drives lost power, check whether their firmware requires commutation or calibration before resuming motion.

## Generate API documentation

Doxygen and Graphviz are available in the Docker image. After configuring the build, generate the local API reference.

```sh
cmake --build build --target doc
```

Open `doc/html/index.html`. Doxygen is required for the `doc` target, and Graphviz is optional for diagrams. Install a LaTeX toolchain separately to render formulas.

## License

The driver source is available under either the [BSD license](BSDlicense) or the [LGPL 2.1](LGPL-2.1). The SOEM submodule is separately available under GPLv3 or a commercial license. See the [SOEM license](SOEM/LICENSE.md).
