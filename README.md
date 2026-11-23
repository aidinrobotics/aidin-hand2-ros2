<div align="center">

<a href="https://www.aidinrobotics.co.kr/"><img height="240" src="docs/assets/aidin_hand2_logo.webp" alt="AIDIN Hand Gen2 — AIDIN Robotics"></a>

<h1>AIDIN Hand Gen2 ROS 2</h1>

A `ros2_control` wrapper for controlling AIDIN Hand Gen2 from ROS 2. Send targets to a controller,
read state topics, and use services for homing, stopping and recovery. The wrapper provides a mock
that runs without the robot hand, plus URDF and launch configuration for integration into your robot.

[![version](https://img.shields.io/badge/version-0.8.1-blue)](CHANGELOG.md) [![SDK](https://img.shields.io/badge/SDK-0.9.x-blue)](docs/ko/03_installation.md#2-install-the-sdk) [![ROS 2](https://img.shields.io/badge/ROS%202-Humble-brightgreen)](#system-requirements)

[Install](docs/ko/03_installation.md) | [Documentation](#documentation) | [Changelog](CHANGELOG.md) | [Official Site](https://www.aidinrobotics.co.kr/) | English | [한국어](README.ko.md)

</div>

## Latest release

- [0.8.1](CHANGELOG.md#081---2026-11-12)
  - Fixed the wrong URDF `thumb_joint1` `<origin>` pitch from 18.08° to 14.24°.
- [0.8.0](CHANGELOG.md#080---2026-10-07)
  - The tactile arrays of `HandState` changed from `uint16[]` to `int32[]`.
  - Added the tactile bias services (`~/set_tactile_bias`, `~/reset_tactile_bias`).

All changes are in the [CHANGELOG](CHANGELOG.md).

## System requirements

We verify that the wrapper builds and runs on the configuration below.

| Component | Requirement |
|---|---|
| Operating System | Ubuntu 22.04 |
| ROS 2 | Humble |
| Control framework | `ros2_control` |
| SDK | `aidin_hand2` 0.9.x (installed by `sdk/install.sh`) |
| CAN interface | For the robot hand: USB CAN-FD adapter (SocketCAN), 1 Mbit/s nominal, 5 Mbit/s data phase |

## Architecture

Built on [ros2_control](https://control.ros.org/humble/index.html), this wrapper provides controllers for commanding the robot hand and broadcasters for observing its state.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/architecture_dark.svg">
  <img src="docs/assets/architecture.svg" alt="Architecture">
</picture>

A user node sends a command by one of two paths.

- Publish `sensor_msgs/JointState` directly to a command controller's `~/cmd` topic. The name
  matching rule, the field read and the units are in
  [3. Command message](docs/ko/07_commands.md#3-command-message).
- Write a user controller and publish to the topic and message it defines. The user controller
  processes the command and writes the targets to the command controller's reference interfaces, and
  the command controller enters chained mode and stops reading its own `~/cmd` topic. The reference
  names and the switching order are in
  [1. How a user controller connects](docs/ko/11_user_controllers.md#1-how-a-user-controller-connects).

On either path, one command controller is active per robot hand.

Because the user controller runs inside the controller_manager, it can read actuator positions, joint
angles and tactile values through state interfaces in the same cycle, without a topic. Observation and
target computation close within one 500 Hz cycle, so the control loop has no topic round trip. The
`aidin_hand2_examples` skeletons are this template, with a single line that scales the input by zero
where the algorithm goes. The state interfaces they can read and the steps to run one are in
[User controllers](docs/ko/11_user_controllers.md).

A user node reads state through the `/joint_states`, `~/hand_state`, `~/hand_diagnostics` and
`~/controller_config` topics.
The `~` denotes the name of the node providing a topic or service; for example, `~/cmd` becomes
`/left_joint_position_controller/cmd`. Effort limits, filters and stiffness are ROS parameters of the
hardware node.

## Terms

The ros2_control terms this documentation uses throughout. If they are new to you, read them here
first. The full definitions are in the [ros2_control documentation](https://control.ros.org/humble/index.html).

| Term | Meaning |
|---|---|
| controller_manager | The node that loads, unloads and runs controllers every cycle. The launch files start it |
| hardware component | The plugin that talks to the hardware, reads state and writes targets. The kinds are System, Actuator and Sensor; the wrapper provides one System per robot hand, which calls the SDK and is named `{side}_hand_control` |
| hardware node | The node the hardware component starts. It offers the `~/run`, `~/stop`, `~/home`, `~/reconnect`, `~/set_tactile_bias`, `~/reset_tactile_bias` and `~/get_tactile_bias` services and the effort, filter and stiffness parameters |
| controller | Runs every cycle on top of the hardware component to produce targets or publish observations |
| broadcaster | A controller that produces no target and only publishes observations |
| `unconfigured` · `inactive` · `active` | The ROS 2 managed node states, held separately by controllers and by hardware components. An `active` controller runs every cycle. A hardware component starts controlling the robot hand when it becomes `active`, and stays `active` after `~/stop` or a fault, so the `lifecycle` field tells whether the robot hand is actually under control. `inactive` means loaded but not running, and `unconfigured` comes before it |
| command interface | Where a controller writes a target. Only one controller can claim it at a time |
| state interface | Where observations are read. Several readers can share one |
| reference interface | The input a command controller opens to a user controller. A target written here is used instead of the controller's own topic |
| chained mode | The state in which a command controller takes its target from its reference interfaces |
| spawner | The executable that loads a controller into the controller_manager. The launch files run one per controller |

`active` applies to both controllers and hardware components, and neither is the lifecycle the SDK
reports. The table that separates the three is in
[1.1 Lifecycle](docs/ko/06_hand_operation.md#11-lifecycle).

## Getting started

Choose a path below. The path without the robot hand needs no real-time kernel and no CAN adapter.
The detailed guides are currently in Korean.

| Goal | Reading order |
|---|---|
| Run the robot hand | [Real-time kernel setup](docs/ko/01_real_time_kernel_setup.md) and [CAN-FD setup](docs/ko/02_can_fd_setup.md) → [Installation](docs/ko/03_installation.md) → [First run](docs/ko/04_first_run.md) |
| Control a running robot hand | [Hand operation](docs/ko/06_hand_operation.md) → [Commands](docs/ko/07_commands.md) → [State](docs/ko/08_state.md) |
| Integrate into your robot | Check the robot hand on its own with [First run](docs/ko/04_first_run.md) → [Add to your robot](docs/ko/10_add_to_your_robot.md) |
| Write a user controller | [User controllers](docs/ko/11_user_controllers.md) |
| Try without the robot hand | [Installation](docs/ko/03_installation.md) → [Run without the robot hand](docs/ko/09_run_without_the_robot_hand.md) |

The joint names this documentation uses and each joint's rotation direction can be
checked by moving them in the viewer below.

<div align="center">

<a href="https://aidinrobotics.github.io/aidin-hand2-ros2/"><img src="docs/assets/viewer_preview.webp" alt="AIDIN Hand Gen2 joint viewer"></a>

</div>

## Documentation

The guides are in Korean.

### Getting started

- [Real-time kernel setup](docs/ko/01_real_time_kernel_setup.md) — PREEMPT_RT kernel and real-time permissions (recommended)
- [CAN-FD setup](docs/ko/02_can_fd_setup.md) — CAN interface setup and receive checks
- [Installation](docs/ko/03_installation.md) — SDK installation and wrapper build
- [First run](docs/ko/04_first_run.md) — Robot hand launch, state check, homing, first command, stop

### Guides

- [Launch and configuration](docs/ko/05_launch_and_configuration.md) — Launch arguments, configuration files, both hands, GUI bridge
- [Hand operation](docs/ko/06_hand_operation.md) — State check, run and stop, homing, shutdown, faults and recovery
- [Commands](docs/ko/07_commands.md) — Choosing and switching controllers, the command message, per-controller settings, max effort
- [State](docs/ko/08_state.md) — Topics, message fields, joint and actuator order, tactile sensors
- [Run without the robot hand](docs/ko/09_run_without_the_robot_hand.md) — Running the mock and what it does not provide
- [Add to your robot](docs/ko/10_add_to_your_robot.md) — URDF, controller configuration, launch, verification
- [User controllers](docs/ko/11_user_controllers.md) — Writing a controller that drives a command controller through its reference interfaces

### Troubleshooting

- [Troubleshooting](docs/ko/12_troubleshooting.md) — Build, launch, control and communication problems

### Packages

| Package | Role |
|---|---|
| [aidin_hand2_bringup](aidin_hand2_bringup/README.md) | Launch files and configuration files |
| [aidin_hand2_description](aidin_hand2_description/README.md) | xacro, URDF and meshes, and the `ros2_control` macro |
| [aidin_hand2_controllers](aidin_hand2_controllers/README.md) | Four command controllers and three broadcasters |
| [aidin_hand2_hardware](aidin_hand2_hardware/README.md) | The hardware component that calls the SDK, and the mock |
| [aidin_hand2_msgs](aidin_hand2_msgs/README.md) | State message and service definitions |
| [aidin_hand2_examples](aidin_hand2_examples/README.md) | Four user controller skeletons |

## Related repositories

- [aidin-hand2-sdk](https://github.com/aidinrobotics/aidin-hand2-sdk) — C++ SDK
- [aidin-hand2-gui](https://github.com/aidinrobotics/aidin-hand2-gui) — GUI

Three of the SDK documents matter to a reader of this wrapper.

- [C++ guide](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/07_cpp_usage_guide.md) — the lifecycle, homing and command semantics that this wrapper exposes
- [Workspace limits](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/14_workspace_limits.md) — the reachable range that the SDK projects a joint target into
- [Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/15_error_messages.md) — the text that a failed service returns
