[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_controllers

Four command controllers and three state broadcasters for the robot hand. The `Controller` column gives the
names that `controllers.yaml` in the `aidin_hand2_bringup` package assigns, where `{side}` is `left` or `right`.
## Command controllers

One is active per robot hand. Targets go to its `~/cmd` topic as [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html).

| Plugin | Controller | Role | Guide |
|---|---|---|---|
| `aidin_hand2_controllers/JointPositionController` | `{side}_joint_position_controller` | Joint angle targets | [Joint position](../docs/en/09_commands.md#4-joint-position) |
| `aidin_hand2_controllers/JointImpedanceController` | `{side}_joint_impedance_controller` | Joint angle targets with stiffness | [Joint impedance](../docs/en/09_commands.md#5-joint-impedance) |
| `aidin_hand2_controllers/ActuatorPositionController` | `{side}_actuator_position_controller` | Actuator encoder count targets | [Actuator position](../docs/en/09_commands.md#6-actuator-position) |
| `aidin_hand2_controllers/ActuatorEffortController` | `{side}_actuator_effort_controller` | Actuator effort targets | [Actuator effort](../docs/en/09_commands.md#7-actuator-effort) |

## Broadcasters

| Plugin | Controller | Role | Guide |
|---|---|---|---|
| `aidin_hand2_controllers/HandStateBroadcaster` | `{side}_hand_state_broadcaster` | Publishes [`aidin_hand2_msgs/HandState`](../aidin_hand2_msgs/msg/HandState.msg) on `~/hand_state` | [Hand state](../docs/en/10_state.md#3-hand-state) |
| `aidin_hand2_controllers/DiagnosticsBroadcaster` | `{side}_diagnostics_broadcaster` | Publishes [`aidin_hand2_msgs/Diagnostics`](../aidin_hand2_msgs/msg/Diagnostics.msg) on `~/hand_diagnostics` | [Diagnostics](../docs/en/08_hand_operation.md#3-diagnostics) |
| `aidin_hand2_controllers/ControllerConfigBroadcaster` | `{side}_controller_config_broadcaster` | Publishes the settings in effect on `~/controller_config` | [Settings in effect](../docs/en/10_state.md#4-applied-settings) |

## Guides

- [Control modes and commands](../docs/en/09_commands.md): choosing and switching controllers, the command message, per-controller settings
- [State information](../docs/en/10_state.md): the topics and fields the broadcasters publish
- [Controller settings](../docs/en/07_launch_and_configuration.md#3-controller-settings): the controller configuration file
- [Writing a user controller](../docs/en/15_user_controllers.md): user controllers that drive a command controller through its reference interfaces
