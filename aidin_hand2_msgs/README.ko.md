[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_msgs

`aidin_hand2_msgs` package는 상태 message와 service를 정의합니다. 정의 파일은 [msg/](msg)와 [srv/](srv)에
있습니다. 명령은 표준 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 씁니다([명령 message](../docs/ko/09_commands.md#3-명령-message)).

## Message

| Message | 역할 | 문서 |
|---|---|---|
| [`aidin_hand2_msgs/HandState`](msg/HandState.msg) | joint·actuator·tactile 관측값과 `CommandState` | [Hand state](../docs/ko/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/CommandState`](msg/CommandState.msg) | SDK가 받은 명령과 그 명령의 적용 여부 | [Command state](../docs/ko/10_state.md#31-command-state) |
| [`aidin_hand2_msgs/HandDiagnostics`](msg/HandDiagnostics.msg) | SDK lifecycle 상태, homing, fault, 제어·통신 루프 통계 | [Diagnostics](../docs/ko/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ControllerConfig`](msg/ControllerConfig.msg) | 적용 중인 `max_effort`와 controller별 설정 | [적용된 설정](../docs/ko/10_state.md#4-적용된-설정) |
| [`aidin_hand2_msgs/JointPositionControllerConfig`](msg/JointPositionControllerConfig.msg)·[`aidin_hand2_msgs/JointImpedanceControllerConfig`](msg/JointImpedanceControllerConfig.msg) | `ControllerConfig` message 안의 controller별 설정 | [적용된 설정](../docs/ko/10_state.md#4-적용된-설정) |

## Service

| Service | 역할 | 문서 |
|---|---|---|
| [`aidin_hand2_msgs/srv/GetTactileBias`](srv/GetTactileBias.srv) | `~/get_tactile_bias` service의 요청과 응답 | [Bias 읽기](../docs/ko/11_tactile_sensors.md#22-bias-읽기) |
