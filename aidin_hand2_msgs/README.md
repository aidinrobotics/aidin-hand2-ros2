[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_msgs

State messages, a service and an action for the robot hand, defined in [msg/](msg), [srv/](srv) and
[action/](action). The robot hand model sets the length and order of each message array. Commands use the
standard [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message ([Command message](../docs/en/09_commands.md#3-command-message)).
## Messages

| Message | Role | Guide |
|---|---|---|
| [`aidin_hand2_msgs/HandState`](msg/HandState.msg) | Actuator, joint and tactile observations, plus `CommandedState` | [Hand state](../docs/en/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/ActuatorState`](msg/ActuatorState.msg), [`aidin_hand2_msgs/JointState`](msg/JointState.msg) | Actuator and joint values inside `HandState` | [Hand state](../docs/en/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/CommandedState`](msg/CommandedState.msg) | The command the SDK received and what it sent to the actuators | [Commanded state](../docs/en/10_state.md#32-commanded-state) |
| [`aidin_hand2_msgs/Diagnostics`](msg/Diagnostics.msg) | Alert, SDK lifecycle state, homing, fault cause, and actuator, comms and control loop health | [Diagnostics](../docs/en/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ActuatorHealth`](msg/ActuatorHealth.msg), [`aidin_hand2_msgs/CommsHealth`](msg/CommsHealth.msg), [`aidin_hand2_msgs/LoopHealth`](msg/LoopHealth.msg) | Actuator, comms and control loop health inside `Diagnostics` | [Diagnostics](../docs/en/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ControllerConfig`](msg/ControllerConfig.msg) | The `max_effort`, per-controller settings and workspace clamp mode in effect | [Settings in effect](../docs/en/10_state.md#4-applied-settings) |
| [`aidin_hand2_msgs/JointPositionConfig`](msg/JointPositionConfig.msg), [`aidin_hand2_msgs/JointImpedanceConfig`](msg/JointImpedanceConfig.msg) | Per-controller settings inside `ControllerConfig` | [Settings in effect](../docs/en/10_state.md#4-applied-settings) |

## Services

| Service | Role | Guide |
|---|---|---|
| [`aidin_hand2_msgs/srv/GetTactileBias`](srv/GetTactileBias.srv) | Request and response of the `~/get_tactile_bias` service | [Read the bias](../docs/en/11_tactile_sensors.md#22-read-the-bias) |

## Actions

| Action | Role | Guide |
|---|---|---|
| [`aidin_hand2_msgs/action/Home`](action/Home.action) | Result and progress of the `~/home` action | [Home](../docs/en/08_hand_operation.md#23-home) |
