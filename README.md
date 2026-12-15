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

The repository is mounted at `/workspace`. Run these commands inside the container to compile the driver.

```sh
mkdir build && cd build
cmake ..
make
```

The same CMake commands work on a Linux host with CMake 3.28 or newer, a C/C++ toolchain with C++17 support, and Boost development headers. Building the hardware tests also requires `pkg-config` and CppUnit 1.12 or newer. The Docker image includes these dependencies.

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
