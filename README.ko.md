<div align="center">

<a href="https://www.aidinrobotics.co.kr/"><img height="240" src="docs/assets/readme/aidin_hand2_logo.webp" alt="AIDIN Hand Gen2, AIDIN Robotics"></a>

<h1>AIDIN Hand Gen2 ROS 2</h1>

촉각 센서가 통합된 로봇 핸드 AIDIN Hand Gen2용 ROS 2 wrapper입니다. ros2_control hardware component와 controller, URDF를 제공합니다.

[![version](https://img.shields.io/badge/version-0.8.1-blue)](CHANGELOG.md) [![SDK](https://img.shields.io/badge/SDK-0.9.x-blue)](docs/ko/05_installation.md#2-sdk-설치) [![ROS 2](https://img.shields.io/badge/ROS%202-Humble-brightgreen)](#시스템-요구-사항)

[빌드와 설치](docs/ko/05_installation.md) | [문서](#문서) | [변경 이력](CHANGELOG.md) | [공식 사이트](https://www.aidinrobotics.co.kr/) | [English](README.md) | 한국어

</div>

## 최신 릴리스

- [0.8.1](CHANGELOG.md#081---2026-11-12)
  - URDF `thumb_joint1`의 잘못된 `<origin>` pitch(18.08°)가 14.24°로 수정되었습니다.
- [0.8.0](CHANGELOG.md#080---2026-10-07)
  - [`aidin_hand2_msgs/HandState`](aidin_hand2_msgs/msg/HandState.msg) message의 tactile 배열이 `uint16[]`에서 `int32[]`로 바뀌었습니다.
  - tactile bias service(`~/set_tactile_bias`·`~/reset_tactile_bias`)가 추가되었습니다.

전체 변경은 [CHANGELOG](CHANGELOG.md)에 있습니다.

## 시스템 요구 사항

아래는 wrapper의 빌드·실행이 검증된 구성입니다.

| 구성 요소 | 요구 사항 |
|---|---|
| Operating System | Ubuntu 22.04 |
| ROS 2 | Humble |
| Control framework | `ros2_control` |
| SDK | `aidin_hand2` 0.9.x (`sdk/install.sh`로 설치) |
| CAN interface | USB to CAN FD adapter (SocketCAN), nominal 1 Mbit/s, data phase 5 Mbit/s |

## 아키텍처

다음 그림은 사용자 node의 명령과 로봇 핸드의 상태가 [ros2_control](https://control.ros.org/humble/index.html)의 controller와 hardware component를 거쳐 오가는 경로입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/readme/architecture_dark.svg">
  <img src="docs/assets/readme/architecture.svg" alt="아키텍처">
</picture>

사용자 node가 명령을 보내는 경로는 2가지입니다.

- command controller의 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 직접 보냅니다. 이름 대조 규칙과
  읽는 필드·단위는 [명령 message](docs/ko/09_commands.md#3-명령-message)에 있습니다.
- user controller를 만들어 직접 정의한 topic과 message로 보냅니다. user controller는 명령을
  처리해 목표값을 command controller의 reference interface에 쓰고, 그동안 command controller는 chained
  mode가 되어 `~/cmd` topic 대신 reference interface의 값을 씁니다. reference 이름과 mode 전환 순서는
  [명령 경로](docs/ko/15_user_controllers.md#1-명령-경로)에 있습니다.

어느 경로든 한 손에 active인 command controller는 하나입니다.

user controller는 controller_manager 안에서 작동하기 때문에 actuator 위치·joint 각도·tactile 같은 상태를
topic이 아니라 state interface로 같은 cycle 안에서 읽을 수 있습니다. 상태 관측과 목표값 계산이 500 Hz
cycle 하나에서 닫히므로 topic 왕복이 없는 제어 루프가 됩니다. `aidin_hand2_examples` package는 state
interface를 읽고 reference interface에 쓰는 user controller skeleton을 제공하며, 알고리즘 자리에는 입력에 0을
곱하는 한 줄이 들어 있습니다. 읽을 수 있는 state interface
목록과 실행 절차는 [User controller 작성](docs/ko/15_user_controllers.md)에 있습니다.

user node는 상태를 `/joint_states`, `~/hand_state`, `~/hand_diagnostics`, `~/controller_config` topic으로 읽습니다. `~`는
topic이나 service를 제공하는 node의 이름입니다. 예를 들어 `~/cmd` topic은 `/left_joint_position_controller/cmd`가 됩니다.
effort 상한과 filter·stiffness는 hardware node의 ROS parameter로 설정합니다.

## 용어

문서 전체가 쓰는 ros2_control 용어입니다. 처음 보신다면 여기서 뜻을 확인하고 읽으십시오. 자세한
정의는 [ros2_control 문서](https://control.ros.org/humble/index.html)에 있습니다.

| 용어 | 의미 |
|---|---|
| controller_manager | controller를 load·unload하고 매 cycle 실행하는 node입니다. 이 wrapper에서는 `aidin_hand2.launch.py`가 띄웁니다 |
| hardware component | 하드웨어와 통신하며 상태를 읽고 목표값을 쓰는 plugin입니다. 종류는 System·Actuator·Sensor 3가지이며, wrapper는 SDK를 호출하는 System을 로봇 핸드마다 하나씩 제공하고 이름은 `{side}_hand_control`입니다 |
| hardware node | hardware component가 띄우는 node입니다. `~/run`·`~/stop`·`~/home`·`~/reconnect`·`~/set_tactile_bias`·`~/reset_tactile_bias`·`~/get_tactile_bias` service와 effort·filter·stiffness parameter를 제공합니다 |
| controller | hardware component 위에서 매 cycle 실행되어 목표값을 만들거나 관측값을 발행합니다 |
| broadcaster | 목표값을 만들지 않고 관측값만 topic으로 발행하는 controller입니다 |
| `unconfigured` · `inactive` · `active` | ROS 2 managed node의 상태 이름이고 controller와 hardware component가 각각 가집니다. controller가 `active`면 매 cycle 실행됩니다. hardware component는 `active`가 될 때 로봇 핸드의 제어를 시작하고, 그 뒤 `~/stop`이나 fault로 제어가 멈춰도 `active`로 남습니다. 그래서 로봇 핸드가 실제로 제어 중인지는 `lifecycle` 필드로 확인합니다. `inactive`는 올라와 있지만 실행되지 않는 상태이며 `unconfigured`는 그 앞 단계입니다 |
| command interface | controller가 목표값을 쓰는 자리입니다. 한 번에 하나의 controller만 점유할 수 있습니다 |
| state interface | 관측값을 읽는 자리입니다. 여럿이 함께 읽을 수 있습니다 |
| reference interface | command controller가 user controller에게 열어 주는 입력입니다. 목표값이 들어오면 command controller는 `~/cmd` topic 대신 reference interface의 값을 씁니다 |
| chained mode | command controller가 reference interface의 값을 쓰는 상태입니다 |
| spawner | controller를 controller_manager에 load하는 실행 파일입니다. launch 파일이 controller마다 하나씩 실행합니다 |

`active` 상태는 controller와 hardware component 양쪽에 쓰이고, SDK가 `lifecycle` 필드로 나타내는 상태와도 다릅니다.
`lifecycle` 필드가 나타내는 상태는 [Lifecycle](docs/ko/08_hand_operation.md#1-lifecycle)에 있습니다.

## 시작하기

목적에 맞는 경로로 시작하십시오. 로봇 핸드 없이 확인하는 경로에는 RT kernel과 CAN adapter가 필요하지 않습니다.

| 목적 | 읽는 순서 |
|---|---|
| 로봇 핸드 구동 | [실시간 kernel 설정](docs/ko/03_real_time_kernel_setup.md)·[CAN FD 설정](docs/ko/04_can_fd_setup.md) → [빌드와 설치](docs/ko/05_installation.md) → [첫 실행](docs/ko/06_first_run.md) |
| 실행 중인 로봇 핸드 제어 | [동작 상태 제어](docs/ko/08_hand_operation.md) → [제어 모드와 명령](docs/ko/09_commands.md) → [상태 정보](docs/ko/10_state.md) |
| 기존 로봇에 통합 | [첫 실행](docs/ko/06_first_run.md)으로 단독 동작 확인 → [ros2_control 통합](docs/ko/14_ros2_control_integration.md) |
| user controller 작성 | [User controller 작성](docs/ko/15_user_controllers.md) |
| 로봇 핸드 없이 확인 | [빌드와 설치](docs/ko/05_installation.md) → [Mock 하드웨어](docs/ko/12_run_without_the_robot_hand.md) |

문서에서 쓰는 관절 이름과 회전 방향은 아래 뷰어에서 직접 움직여 확인할 수 있습니다.

<div align="center">

<a href="https://aidinrobotics.github.io/aidin-hand2-ros2/"><img src="docs/assets/readme/viewer_preview.webp" alt="AIDIN Hand Gen2 joint viewer"></a>

</div>

## 문서

### 하드웨어

- [사양](docs/ko/01_specification.md): 주요 사양, joint·actuator 순서, tactile 센서 번호
- [하드웨어 셋업](docs/ko/02_hardware_setup.md): 마운트와 배선

### 시작하기

- [실시간 kernel 설정](docs/ko/03_real_time_kernel_setup.md): PREEMPT_RT kernel 빌드와 real-time 설정(권장)
- [CAN FD 설정](docs/ko/04_can_fd_setup.md): CAN interface 설정
- [빌드와 설치](docs/ko/05_installation.md): SDK 설치와 wrapper 빌드
- [첫 실행](docs/ko/06_first_run.md): 실행부터 homing, 첫 명령, 정지까지

### 가이드

- [Launch 파일과 설정](docs/ko/07_launch_and_configuration.md): launch 인자와 controller 설정
- [동작 상태 제어](docs/ko/08_hand_operation.md): 제어 시작과 정지, homing, fault 복구
- [제어 모드와 명령](docs/ko/09_commands.md): controller 전환과 명령 보내기
- [상태 정보](docs/ko/10_state.md): topic, message 필드, 적용된 설정
- [Tactile 센서](docs/ko/11_tactile_sensors.md): tactile 값 읽기와 bias 설정
- [Mock 하드웨어](docs/ko/12_run_without_the_robot_hand.md): mock hardware component 실행과 로봇 핸드와의 차이
- [로봇 모델](docs/ko/13_description.md): 모델을 RViz로 보기, 다른 도구용 URDF
- [ros2_control 통합](docs/ko/14_ros2_control_integration.md): ros2_control로 실행하는 로봇의 URDF와 launch 파일에 로봇 핸드 추가
- [User controller 작성](docs/ko/15_user_controllers.md): reference interface로 command controller를 쓰는 controller 작성

### 문제 해결

- [문제 해결](docs/ko/16_troubleshooting.md): 빌드·실행·제어·통신 문제 해결

### Package

| Package | 역할 |
|---|---|
| [aidin_hand2_bringup](aidin_hand2_bringup/README.ko.md) | launch 파일과 설정 파일 |
| [aidin_hand2_description](aidin_hand2_description/README.ko.md) | xacro·URDF·mesh와 `ros2_control` 매크로 |
| [aidin_hand2_controllers](aidin_hand2_controllers/README.ko.md) | command controller 4개와 broadcaster 3개 |
| [aidin_hand2_hardware](aidin_hand2_hardware/README.ko.md) | SDK를 호출하는 hardware component와 mock hardware component |
| [aidin_hand2_msgs](aidin_hand2_msgs/README.ko.md) | 상태 message와 service 정의 |
| [aidin_hand2_examples](aidin_hand2_examples/README.ko.md) | user controller skeleton 4개 |

## 관련 저장소

- [aidin-hand2-sdk](https://github.com/aidinrobotics/aidin-hand2-sdk): C++ SDK
- [aidin-hand2-gui](https://github.com/aidinrobotics/aidin-hand2-gui): GUI

SDK 문서 중 wrapper 사용자가 함께 보는 것은 2개입니다. 오류 문구별 조치는 [오류 번호 목록](docs/ko/16_troubleshooting.md#31-오류-번호-목록)에 있습니다.

- [C++ 가이드](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/06_cpp_usage_guide.md): wrapper가 드러내는 SDK lifecycle 상태·homing·명령의 뜻
- [Joint 동작 범위](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/12_workspace_limits.md): joint 목표가 투영되는 동작 범위
