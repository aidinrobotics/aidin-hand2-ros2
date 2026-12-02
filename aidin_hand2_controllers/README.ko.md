[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_controllers

`aidin_hand2_controllers` package는 command controller 4개와 상태를 발행하는 broadcaster 3개를 제공합니다.
`Controller` 열은 `aidin_hand2_bringup` package의 `controllers.yaml`이 붙인 이름이며, `{side}`는 `left` 또는
`right`입니다.

## Command controller

한 손에 하나만 active로 둡니다. 목표는 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message로 보냅니다.

| Plugin | Controller | 역할 | 문서 |
|---|---|---|---|
| `aidin_hand2_controllers/JointPositionController` | `{side}_joint_position_controller` | joint 각도 목표 | [Joint position](../docs/ko/09_commands.md#4-joint-position) |
| `aidin_hand2_controllers/JointImpedanceController` | `{side}_joint_impedance_controller` | joint 각도 목표와 stiffness | [Joint impedance](../docs/ko/09_commands.md#5-joint-impedance) |
| `aidin_hand2_controllers/ActuatorPositionController` | `{side}_actuator_position_controller` | actuator encoder count 목표 | [Actuator position](../docs/ko/09_commands.md#6-actuator-position) |
| `aidin_hand2_controllers/ActuatorEffortController` | `{side}_actuator_effort_controller` | actuator effort 목표 | [Actuator effort](../docs/ko/09_commands.md#7-actuator-effort) |

## Broadcaster

| Plugin | Controller | 역할 | 문서 |
|---|---|---|---|
| `aidin_hand2_controllers/HandStateBroadcaster` | `{side}_hand_state_broadcaster` | `~/hand_state` topic에 [`aidin_hand2_msgs/HandState`](../aidin_hand2_msgs/msg/HandState.msg) message 발행 | [Hand state](../docs/ko/10_state.md#3-hand-state) |
| `aidin_hand2_controllers/DiagnosticsBroadcaster` | `{side}_diagnostics_broadcaster` | `~/hand_diagnostics` topic에 [`aidin_hand2_msgs/HandDiagnostics`](../aidin_hand2_msgs/msg/HandDiagnostics.msg) message 발행 | [Diagnostics](../docs/ko/08_hand_operation.md#3-diagnostics) |
| `aidin_hand2_controllers/ControllerConfigBroadcaster` | `{side}_controller_config_broadcaster` | `~/controller_config` topic에 적용 중인 설정 발행 | [적용된 설정](../docs/ko/10_state.md#4-적용된-설정) |

## 관련 문서

- [제어 모드와 명령](../docs/ko/09_commands.md): controller 고르기와 전환, 명령 message, controller별 설정
- [상태 정보](../docs/ko/10_state.md): broadcaster가 발행하는 topic과 필드
- [Controller 설정](../docs/ko/07_launch_and_configuration.md#3-controller-설정): controller 설정 파일
- [User controller 작성](../docs/ko/15_user_controllers.md): reference interface로 command controller를 쓰는 user controller
