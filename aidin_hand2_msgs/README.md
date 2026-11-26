[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_msgs

State messages and a service for the robot hand, defined in [msg/](msg) and [srv/](srv). Commands use the
standard [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message ([Command message](../docs/ko/09_commands.md#3-명령-message)).
The guides are in Korean.

## Messages

| Message | Role | Guide |
|---|---|---|
| [`aidin_hand2_msgs/HandState`](msg/HandState.msg) | Joint, actuator and tactile observations, plus `CommandState` | [Hand state](../docs/ko/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/CommandState`](msg/CommandState.msg) | The command the SDK received and whether it was applied | [Command state](../docs/ko/10_state.md#31-command-state) |
| [`aidin_hand2_msgs/HandDiagnostics`](msg/HandDiagnostics.msg) | SDK lifecycle state, homing, faults and control loop statistics | [Diagnostics](../docs/ko/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ControllerConfig`](msg/ControllerConfig.msg) | The `max_effort` and per-controller settings in effect | [Settings in effect](../docs/ko/10_state.md#4-적용된-설정) |
| [`aidin_hand2_msgs/JointPositionControllerConfig`](msg/JointPositionControllerConfig.msg), [`aidin_hand2_msgs/JointImpedanceControllerConfig`](msg/JointImpedanceControllerConfig.msg) | Per-controller settings inside `ControllerConfig` | [Settings in effect](../docs/ko/10_state.md#4-적용된-설정) |

## Services

| Service | Role | Guide |
|---|---|---|
| [`aidin_hand2_msgs/srv/GetTactileBias`](srv/GetTactileBias.srv) | Request and response of the `~/get_tactile_bias` service | [Read the bias](../docs/ko/11_tactile_sensors.md#22-bias-읽기) |
