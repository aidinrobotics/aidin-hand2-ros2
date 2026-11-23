[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_msgs

`aidin_hand2_msgs` package는 상태 message와 service를 정의합니다. 정의 파일은 [msg/](msg)와 [srv/](srv)에
있습니다. command는 표준 `sensor_msgs/JointState` message를 씁니다.

- [State](../docs/ko/08_state.md) — `HandState`·`CommandState` 필드와 단위, joint·actuator 순서, `GetTactileBias`
- [Read the diagnostics](../docs/ko/06_hand_operation.md#61-read-the-diagnostics) — `HandDiagnostics` 필드
- [Settings in effect](../docs/ko/07_commands.md#83-settings-in-effect) — `ControllerConfig` 필드
- [Command message](../docs/ko/07_commands.md#3-command-message) — command로 보내는 `JointState`의 규칙
