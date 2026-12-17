<div align="center">

<a href="https://www.aidinrobotics.co.kr/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/readme/aidin_robotics_logo_dark.png">
    <img width="640" src="docs/assets/readme/aidin_robotics_logo_light.png" alt="AIDIN ROBOTICS">
  </picture>
</a>

<h1>AIDIN Hand Gen2 ROS 2</h1>

The ROS 2 wrapper for the AIDIN Hand Gen2, a robot hand with integrated tactile sensors. It provides the ros2_control hardware component, controllers and URDF for the robot hand.

[![version](https://img.shields.io/badge/version-1.0.1-blue)](CHANGELOG.md) [![SDK](https://img.shields.io/badge/SDK-1.x-blue)](docs/en/05_installation.md#2-install-the-sdk) [![ROS 2](https://img.shields.io/badge/ROS%202-Humble-brightgreen)](#system-requirements)

[Build and installation](docs/en/05_installation.md) | [Documentation](#documentation) | [Changelog](CHANGELOG.md) | [Official Site](https://www.aidinrobotics.co.kr/) | English | [한국어](README.ko.md)

</div>

## Supported ROS 2 distributions

| Branch | ROS 2 | Ubuntu | Version |
|---|---|---|---|
| [`main`](https://github.com/aidinrobotics/aidin-hand2-ros2/tree/main) | Humble | 22.04 | 1.x |
| [`jazzy`](https://github.com/aidinrobotics/aidin-hand2-ros2/tree/jazzy) | Jazzy | 24.04 | 2.x |

Both branches offer the same topics, services, actions and interface names.

## Latest release

- [1.0.1](CHANGELOG.md#101---2026-12-17) (2026-12-17)
- [1.0.0](CHANGELOG.md#100---2026-12-11) (2026-12-11)
- [0.8.1](CHANGELOG.md#081---2026-11-12) (2026-11-12)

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

A user node sends a command by one of two paths: publish [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) to a command controller's `~/cmd` topic ([Command message](docs/en/09_commands.md#3-command-message)), or write a user controller and publish to the topic it defines ([Writing a user controller](docs/en/15_user_controllers.md)). On either path, one command controller is active per robot hand.

State is read from the `/joint_states`, `~/hand_state`, `~/hand_diagnostics` and `~/controller_config` topics ([State information](docs/en/10_state.md)). The `~` denotes the name of the node providing a topic or service; for example, `~/cmd` becomes `/left_joint_position_controller/cmd`.

This documentation uses the ros2_control concepts of controller_manager, hardware component and controller. They are explained in [Getting Started](https://control.ros.org/humble/doc/getting_started/getting_started.html), chained mode and reference interfaces in [Controller Chaining](https://control.ros.org/humble/doc/ros2_control/controller_manager/doc/controller_chaining.html), and the spawner in [controller_manager](https://control.ros.org/humble/doc/ros2_control/controller_manager/doc/userdoc.html).

## Hand Viewer

The joint names this documentation uses and each joint's rotation direction can be
checked by moving them in the viewer below. You can test the Kapandji motion.

<div align="center">

<a href="https://aidinrobotics.github.io/aidin-hand2-ros2/"><img src="docs/assets/readme/viewer_preview.webp" alt="AIDIN Hand Gen2 joint viewer"></a>

</div>

## Documentation

### Hardware

- [Specification](docs/en/01_specification.md): Key specifications, joint and actuator order, tactile sensor numbers
- [Hardware setup](docs/en/02_hardware_setup.md): Mounting and wiring

### Getting started

- [Real-time setup](docs/en/03_real_time_kernel_setup.md): real-time permission (required) and PREEMPT_RT kernel (recommended)
- [CAN FD setup](docs/en/04_can_fd_setup.md): CAN interface bring-up
- [Build and installation](docs/en/05_installation.md): SDK installation and wrapper build
- [First run](docs/en/06_first_run.md): From launch through homing and a first command to stop

### Guides

- [Launch and configuration](docs/en/07_launch_and_configuration.md): Launch arguments and controller settings
- [Operating state control](docs/en/08_hand_operation.md): Starting and stopping control, homing, fault recovery
- [Control modes and commands](docs/en/09_commands.md): Switching controllers and publishing commands
- [State information](docs/en/10_state.md): Topics, message fields, settings in effect
- [Tactile sensors](docs/en/11_tactile_sensors.md): Reading tactile values and setting the bias
- [Mock hardware](docs/en/12_run_without_the_robot_hand.md): Running with the mock hardware component and how it differs from the robot hand
- [Robot model](docs/en/13_description.md): Viewing the model in RViz, URDF for other tools
- [ros2_control integration](docs/en/14_ros2_control_integration.md): Adding the robot hand to the URDF and launch file of a robot run by ros2_control
- [Writing a user controller](docs/en/15_user_controllers.md): Writing a controller that drives a command controller through its reference interfaces

### Troubleshooting

- [Error messages](docs/en/16_error_messages.md): Cause and action for each error code such as `E401`
- [Troubleshooting](docs/en/17_troubleshooting.md): Build, launch, controller and service problems

### Reference

- [Command reference](docs/en/19_command_reference.md): Run, state check, command, setting and tactile bias commands for the left and right hands

### Tools

- [Web dashboard](docs/en/18_dashboard.md): Status, operations and settings in a browser

### Packages

| Package | Role |
|---|---|
| [aidin_hand2_bringup](aidin_hand2_bringup/README.md) | Launch files and configuration files |
| [aidin_hand2_description](aidin_hand2_description/README.md) | xacro, URDF and meshes, and the `ros2_control` macro |
| [aidin_hand2_controllers](aidin_hand2_controllers/README.md) | Four command controllers and three broadcasters |
| [aidin_hand2_hardware](aidin_hand2_hardware/README.md) | The hardware component that calls the SDK, and the mock hardware component |
| [aidin_hand2_msgs](aidin_hand2_msgs/README.md) | State message, service and action definitions |
| [aidin_hand2_dashboard](aidin_hand2_dashboard/README.md) | Browser dashboard for diagnostics, operations, controllers and parameters |
| [aidin_hand2_examples](aidin_hand2_examples/README.md) | Four user controller skeletons |

## Related repositories

- [aidin-hand2-sdk](https://github.com/aidinrobotics/aidin-hand2-sdk): C++ SDK
- [aidin-hand2-gui](https://github.com/aidinrobotics/aidin-hand2-gui): GUI

Two of the SDK documents matter to a reader of this wrapper. The action for each error code is in
[Error messages](docs/en/16_error_messages.md).

- [C++ guide](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/06_cpp_usage_guide.md): the SDK lifecycle states, homing and command semantics that this wrapper exposes
- [Workspace limits](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/12_workspace_limits.md): the reachable range that the SDK projects a joint target into
