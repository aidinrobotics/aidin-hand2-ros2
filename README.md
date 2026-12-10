<div align="center">

<a href="https://www.aidinrobotics.co.kr/"><img height="240" src="docs/assets/readme/aidin_hand2_logo.webp" alt="AIDIN Hand Gen2, AIDIN Robotics"></a>

<h1>AIDIN Hand Gen2 ROS 2</h1>

The ROS 2 wrapper for the AIDIN Hand Gen2, a robot hand with integrated tactile sensors. It provides the ros2_control hardware component, controllers and URDF for the robot hand.

[![version](https://img.shields.io/badge/version-0.8.1-blue)](CHANGELOG.md) [![SDK](https://img.shields.io/badge/SDK-1.x-blue)](docs/ko/05_installation.md#2-sdk-설치) [![ROS 2](https://img.shields.io/badge/ROS%202-Humble-brightgreen)](#system-requirements)

[Build and installation](docs/ko/05_installation.md) | [Documentation](#documentation) | [Changelog](CHANGELOG.md) | [Official Site](https://www.aidinrobotics.co.kr/) | English | [한국어](README.ko.md)

</div>

## Latest release

- [0.8.1](CHANGELOG.md#081---2026-11-12)
  - Fixed the wrong URDF `thumb_joint1` `<origin>` pitch from 18.08° to 14.24°.
- [0.8.0](CHANGELOG.md#080---2026-10-07)
  - The tactile arrays of [`aidin_hand2_msgs/HandState`](aidin_hand2_msgs/msg/HandState.msg) changed from `uint16[]` to `int32[]`.
  - Added the tactile bias services (`~/set_tactile_bias`, `~/reset_tactile_bias`).

All changes are in the [CHANGELOG](CHANGELOG.md).

## System requirements

The table below lists the tested configuration for building and running the wrapper.

| Component | Requirement |
|---|---|
| Operating System | Ubuntu 22.04 |
| ROS 2 | Humble |
| Control framework | `ros2_control` |
| SDK | `aidin_hand2` 1.x (installed by `sdk/install.sh`) |
| CAN interface | USB to CAN FD adapter (SocketCAN), 1 Mbit/s nominal, 5 Mbit/s data phase |

## Architecture

The figure shows how commands from your node and the state of the robot hand pass through the [ros2_control](https://control.ros.org/humble/index.html) controllers and hardware component.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/readme/architecture_dark.svg">
  <img src="docs/assets/readme/architecture.svg" alt="Architecture">
</picture>

A user node sends a command by one of two paths.

- Publish [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) directly to a command controller's `~/cmd` topic. The name
  matching rule, the field read and the units are in
  [Command message](docs/ko/09_commands.md#3-명령-message).
- Write a user controller and publish to the topic and message it defines. The reference
  names and the switching order are in
  [Command paths](docs/ko/15_user_controllers.md#1-명령-경로).

On either path, one command controller is active per robot hand.

Because the user controller runs inside the controller_manager, it can read actuator positions, joint
angles and tactile values through state interfaces in the same cycle, without a topic. The
`aidin_hand2_examples` package provides user controller skeletons. The state interfaces they can read
and the steps to run one are in [Writing a user controller](docs/ko/15_user_controllers.md).

A user node reads state through the `/joint_states`, `~/hand_state`, `~/hand_diagnostics` and
`~/controller_config` topics.
The `~` denotes the name of the node providing a topic or service; for example, `~/cmd` becomes
`/left_joint_position_controller/cmd`. Effort limits, filters, stiffness and the workspace clamp mode are
ROS parameters of the hardware node.

## Terms

The ros2_control terms this documentation uses throughout. If they are new to you, read them here
first. The full definitions are in the [ros2_control documentation](https://control.ros.org/humble/index.html).

| Term | Meaning |
|---|---|
| controller_manager | The node that loads, unloads and runs controllers every cycle. The launch files start it |
| hardware component | The plugin that talks to the hardware, reads state and writes targets. There is one per robot hand, named `{side}_hand_control` |
| hardware node | The node the hardware component starts. It offers the `~/run`, `~/stop`, `~/clear_fault`, `~/set_tactile_bias`, `~/reset_tactile_bias` and `~/get_tactile_bias` services, the `~/home` action and the effort, filter, stiffness and workspace clamp parameters |
| controller | Runs every cycle on top of the hardware component to produce targets or publish observations |
| broadcaster | A controller that produces no target and only publishes observations |
| `unconfigured` · `inactive` · `active` | The ROS 2 managed node states, held separately by controllers and by hardware components. An `active` controller runs every cycle. A hardware component starts controlling the robot hand when it becomes `active`, and stays `active` after `~/stop` or a fault, so the `lifecycle` field tells whether the robot hand is actually under control. `inactive` means configured but not running, and `unconfigured` means not yet configured |
| command interface | Where a controller writes a target. Only one controller can claim it at a time |
| state interface | Where observations are read. Several readers can share one |
| reference interface | The input a command controller opens to a user controller. The command controller reads the targets a user controller writes to the reference interfaces instead of its `~/cmd` topic |
| chained mode | The state in which a command controller takes its target from its reference interfaces |
| spawner | The executable that loads a controller into the controller_manager |

The states that the `lifecycle` field reports are in
[Lifecycle](docs/ko/08_hand_operation.md#1-lifecycle).

## Getting started

Choose a path below. The path without the robot hand needs no real-time kernel and no CAN adapter.
The detailed guides are currently in Korean.

| Goal | Reading order |
|---|---|
| Run the robot hand | [Real-time kernel setup](docs/ko/03_real_time_kernel_setup.md) and [CAN FD setup](docs/ko/04_can_fd_setup.md) → [Build and installation](docs/ko/05_installation.md) → [First run](docs/ko/06_first_run.md) |
| Control a running robot hand | [Operating state control](docs/ko/08_hand_operation.md) → [Control modes and commands](docs/ko/09_commands.md) → [State information](docs/ko/10_state.md) |
| Integrate into your robot | Check the robot hand on its own with [First run](docs/ko/06_first_run.md) → [ros2_control integration](docs/ko/14_ros2_control_integration.md) |
| Write a user controller | [Writing a user controller](docs/ko/15_user_controllers.md) |
| Try without the robot hand | [Build and installation](docs/ko/05_installation.md) → [Mock hardware](docs/ko/12_run_without_the_robot_hand.md) |

The joint names this documentation uses and each joint's rotation direction can be
checked by moving them in the viewer below.

<div align="center">

<a href="https://aidinrobotics.github.io/aidin-hand2-ros2/"><img src="docs/assets/readme/viewer_preview.webp" alt="AIDIN Hand Gen2 joint viewer"></a>

</div>

## Documentation

The guides are in Korean.

### Hardware

- [Specification](docs/ko/01_specification.md): Key specifications, joint and actuator order, tactile sensor numbers
- [Hardware setup](docs/ko/02_hardware_setup.md): Mounting and wiring

### Getting started

- [Real-time kernel setup](docs/ko/03_real_time_kernel_setup.md): Building the PREEMPT_RT kernel and real-time settings (recommended)
- [CAN FD setup](docs/ko/04_can_fd_setup.md): CAN interface bring-up
- [Build and installation](docs/ko/05_installation.md): SDK installation and wrapper build
- [First run](docs/ko/06_first_run.md): From launch through homing and a first command to stop

### Guides

- [Launch and configuration](docs/ko/07_launch_and_configuration.md): Launch arguments and controller settings
- [Operating state control](docs/ko/08_hand_operation.md): Starting and stopping control, homing, fault recovery
- [Control modes and commands](docs/ko/09_commands.md): Switching controllers and sending commands
- [State information](docs/ko/10_state.md): Topics, message fields, settings in effect
- [Tactile sensors](docs/ko/11_tactile_sensors.md): Reading tactile values and setting the bias
- [Mock hardware](docs/ko/12_run_without_the_robot_hand.md): Running with the mock hardware component and how it differs from the robot hand
- [Robot model](docs/ko/13_description.md): Viewing the model in RViz, URDF for other tools
- [ros2_control integration](docs/ko/14_ros2_control_integration.md): Adding the robot hand to the URDF and launch file of a robot run by ros2_control
- [Writing a user controller](docs/ko/15_user_controllers.md): Writing a controller that drives a command controller through its reference interfaces

### Troubleshooting

- [Error messages](docs/ko/16_error_messages.md): Cause and action for each error code such as `E401`
- [Troubleshooting](docs/ko/17_troubleshooting.md): Build, launch, controller and service problems

### Packages

| Package | Role |
|---|---|
| [aidin_hand2_bringup](aidin_hand2_bringup/README.md) | Launch files and configuration files |
| [aidin_hand2_description](aidin_hand2_description/README.md) | xacro, URDF and meshes, and the `ros2_control` macro |
| [aidin_hand2_controllers](aidin_hand2_controllers/README.md) | Four command controllers and three broadcasters |
| [aidin_hand2_hardware](aidin_hand2_hardware/README.md) | The hardware component that calls the SDK, and the mock hardware component |
| [aidin_hand2_msgs](aidin_hand2_msgs/README.md) | State message, service and action definitions |
| [aidin_hand2_examples](aidin_hand2_examples/README.md) | Four user controller skeletons |

## Related repositories

- [aidin-hand2-sdk](https://github.com/aidinrobotics/aidin-hand2-sdk): C++ SDK
- [aidin-hand2-gui](https://github.com/aidinrobotics/aidin-hand2-gui): GUI

Two of the SDK documents matter to a reader of this wrapper. The action for each error code is in
[Error messages](docs/ko/16_error_messages.md).

- [C++ guide](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/06_cpp_usage_guide.md): the SDK lifecycle states, homing and command semantics that this wrapper exposes
- [Workspace limits](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/12_workspace_limits.md): the reachable range that the SDK projects a joint target into
