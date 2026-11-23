[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_msgs

State messages and a service for the robot hand, defined in [msg/](msg) and [srv/](srv). Commands use the
standard `sensor_msgs/JointState` message. The guides are in Korean.

- [State](../docs/ko/08_state.md) — `HandState` and `CommandState` fields and units, joint and actuator order, `GetTactileBias`
- [Read the diagnostics](../docs/ko/06_hand_operation.md#61-read-the-diagnostics) — `HandDiagnostics` fields
- [Settings in effect](../docs/ko/07_commands.md#83-settings-in-effect) — `ControllerConfig` fields
- [Command message](../docs/ko/07_commands.md#3-command-message) — the rules for the `JointState` sent as a command
