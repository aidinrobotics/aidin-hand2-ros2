[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_msgs

`aidin_hand2_msgs` package는 상태 message, service, action을 정의합니다. 정의 파일은 [msg/](msg), [srv/](srv),
[action/](action)에 있습니다. message의 배열 길이와 순서는 로봇 핸드 모델이 정합니다. 명령은 표준 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 씁니다([명령 message](../docs/ko/09_commands.md#3-명령-message)).

## Message

| Message | 역할 | 문서 |
|---|---|---|
| [`aidin_hand2_msgs/HandState`](msg/HandState.msg) | actuator·joint·tactile 관측값과 `CommandedState` | [Hand state](../docs/ko/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/ActuatorState`](msg/ActuatorState.msg)·[`aidin_hand2_msgs/JointState`](msg/JointState.msg) | `HandState` message 안의 actuator 값과 joint 값 | [Hand state](../docs/ko/10_state.md#3-hand-state) |
| [`aidin_hand2_msgs/CommandedState`](msg/CommandedState.msg) | SDK가 받은 명령과 actuator로 보낸 값 | [Commanded state](../docs/ko/10_state.md#32-commanded-state) |
| [`aidin_hand2_msgs/Diagnostics`](msg/Diagnostics.msg) | alert, SDK lifecycle 상태, homing, fault 원인, actuator·통신·제어 루프 상태 | [Diagnostics](../docs/ko/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ActuatorHealth`](msg/ActuatorHealth.msg)·[`aidin_hand2_msgs/CommsHealth`](msg/CommsHealth.msg)·[`aidin_hand2_msgs/LoopHealth`](msg/LoopHealth.msg) | `Diagnostics` message 안의 actuator·통신·제어 루프 상태 | [Diagnostics](../docs/ko/08_hand_operation.md#3-diagnostics) |
| [`aidin_hand2_msgs/ControllerConfig`](msg/ControllerConfig.msg) | 적용 중인 `max_effort`, controller별 설정, workspace clamp 방식 | [적용된 설정](../docs/ko/10_state.md#4-적용된-설정) |
| [`aidin_hand2_msgs/JointPositionConfig`](msg/JointPositionConfig.msg)·[`aidin_hand2_msgs/JointImpedanceConfig`](msg/JointImpedanceConfig.msg) | `ControllerConfig` message 안의 controller별 설정 | [적용된 설정](../docs/ko/10_state.md#4-적용된-설정) |

## Service

| Service | 역할 | 문서 |
|---|---|---|
| [`aidin_hand2_msgs/srv/GetTactileBias`](srv/GetTactileBias.srv) | `~/get_tactile_bias` service의 요청과 응답 | [Bias 읽기](../docs/ko/11_tactile_sensors.md#22-bias-읽기) |

## Action

| Action | 역할 | 문서 |
|---|---|---|
| [`aidin_hand2_msgs/action/Home`](action/Home.action) | `~/home` action의 결과와 진행 상태 | [Home](../docs/ko/08_hand_operation.md#23-home) |
