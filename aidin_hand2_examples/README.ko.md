[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_examples

`aidin_hand2_examples` package는 command controller마다 하나씩, user controller skeleton 4개를 제공합니다.

## Skeleton

| Plugin | 설정 파일 | Command controller | 문서 |
|---|---|---|---|
| `aidin_hand2_examples/JointPositionUpperController` | `config/upper_controllers/joint_position_upper.yaml` | `{side}_joint_position_controller` | [제공하는 skeleton](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/JointImpedanceUpperController` | `config/upper_controllers/joint_impedance_upper.yaml` | `{side}_joint_impedance_controller` | [제공하는 skeleton](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/ActuatorPositionUpperController` | `config/upper_controllers/actuator_position_upper.yaml` | `{side}_actuator_position_controller` | [제공하는 skeleton](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/ActuatorEffortUpperController` | `config/upper_controllers/actuator_effort_upper.yaml` | `{side}_actuator_effort_controller` | [제공하는 skeleton](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |

`Command controller` 열은 skeleton이 reference interface를 claim하는 `aidin_hand2_controllers` package의 controller입니다.

## 관련 문서

- [User controller 작성](../docs/ko/15_user_controllers.md): 연결 방식, 제공하는 skeleton, interface 이름, 실행과 작성
