[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_hardware

`aidin_hand2_hardware` package는 SDK로 로봇 핸드와 통신하는 `ros2_control` hardware component와 mock hardware
component를 제공합니다.

## Plugin

| Plugin | 역할 | 문서 |
|---|---|---|
| `aidin_hand2_hardware/AidinHand2SystemInterface` | SDK로 로봇 핸드와 통신하는 hardware component. 손마다 하나이고 이름은 `{side}_hand_control` | [동작 상태 제어](../docs/ko/08_hand_operation.md) |
| `aidin_hand2_hardware/AidinHand2MockSystemInterface` | 로봇 핸드 없이 SDK의 kinematics로 자세를 계산하는 mock hardware component | [Mock 하드웨어](../docs/ko/12_run_without_the_robot_hand.md) |

hardware component의 설정(`can_interface`·`hand_model`·`auto_home` 등)은 `aidin_hand2_description` package의
`aidin_hand2_ros2_control` 매크로 인자로 정합니다([매크로 인자](../docs/ko/14_ros2_control_integration.md#4-매크로-인자)).

## Service와 action

hardware component가 띄우는 hardware node `/{side}_hand_control`이 제공합니다.

| 이름 | 타입 | 역할 | 문서 |
|---|---|---|---|
| `~/run` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | 제어 시작 | [Run](../docs/ko/08_hand_operation.md#21-run) |
| `~/stop` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | 제어 정지 | [Stop](../docs/ko/08_hand_operation.md#22-stop) |
| `~/home` | [`aidin_hand2_msgs/action/Home`](../aidin_hand2_msgs/action/Home.action) action | homing과 완료 대기 | [Home](../docs/ko/08_hand_operation.md#23-home) |
| `~/clear_fault` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | `Faulted` 상태 해제와 actuator 오류 해제 | [Clear fault](../docs/ko/08_hand_operation.md#24-clear-fault) |
| `~/set_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | 지금의 tactile 값을 bias로 설정 | [Bias 설정과 초기화](../docs/ko/11_tactile_sensors.md#21-bias-설정과-초기화) |
| `~/reset_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | tactile bias 해제 | [Bias 설정과 초기화](../docs/ko/11_tactile_sensors.md#21-bias-설정과-초기화) |
| `~/get_tactile_bias` | [`aidin_hand2_msgs/srv/GetTactileBias`](../aidin_hand2_msgs/srv/GetTactileBias.srv) | 설정된 tactile bias 읽기 | [Bias 읽기](../docs/ko/11_tactile_sensors.md#22-bias-읽기) |

## Parameter

hardware node의 ROS parameter이며 실행 중에 `ros2 param set`으로 바꿀 수 있습니다.

| Parameter | 역할 | 문서 |
|---|---|---|
| `max_effort` | actuator별 effort 상한 | [설정 목록](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |
| `joint_position.filter_enabled`·`cutoff_freq`·`deadband` | joint position 명령의 filter | [설정 목록](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |
| `joint_impedance.stiffness`·`filter_enabled`·`cutoff_freq` | joint impedance의 stiffness와 filter | [설정 목록](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |
| `workspace_clamp` | 동작 범위 밖의 joint 목표를 범위 안으로 투영하는 방식 | [설정 목록](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |

## 관련 문서

- [동작 상태 제어](../docs/ko/08_hand_operation.md): 상태 확인, run·stop·clear fault service와 home action, 복구
- [오류 메시지와 조치](../docs/ko/16_error_messages.md): service 응답과 log의 error code별 조치
- [Controller 설정](../docs/ko/07_launch_and_configuration.md#3-controller-설정): parameter 목록과 기본값, 초깃값 파일, 실행 중 변경
- [Tactile 센서](../docs/ko/11_tactile_sensors.md): tactile bias service
- [Mock 하드웨어](../docs/ko/12_run_without_the_robot_hand.md): mock hardware component 실행과 로봇 핸드와의 차이
