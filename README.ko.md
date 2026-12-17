<div align="center">

<a href="https://www.aidinrobotics.co.kr/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/readme/aidin_robotics_logo_dark.png">
    <img width="640" src="docs/assets/readme/aidin_robotics_logo_light.png" alt="AIDIN ROBOTICS">
  </picture>
</a>

<h1>AIDIN Hand Gen2 ROS 2</h1>

촉각 센서가 통합된 로봇 핸드 AIDIN Hand Gen2용 ROS 2 wrapper입니다. ros2_control hardware component와 controller, URDF를 제공합니다.

[![version](https://img.shields.io/badge/version-1.0.1-blue)](CHANGELOG.md) [![SDK](https://img.shields.io/badge/SDK-1.x-blue)](docs/ko/05_installation.md#2-sdk-설치) [![ROS 2](https://img.shields.io/badge/ROS%202-Humble-brightgreen)](#시스템-요구-사항)

[빌드와 설치](docs/ko/05_installation.md) | [문서](#문서) | [변경 이력](CHANGELOG.md) | [공식 사이트](https://www.aidinrobotics.co.kr/) | [English](README.md) | 한국어

</div>

## 지원 ROS 2 배포판

| 브랜치 | ROS 2 | Ubuntu | 버전 |
|---|---|---|---|
| [`main`](https://github.com/aidinrobotics/aidin-hand2-ros2/tree/main) | Humble | 22.04 | 1.x |
| [`jazzy`](https://github.com/aidinrobotics/aidin-hand2-ros2/tree/jazzy) | Jazzy | 24.04 | 2.x |

두 브랜치가 제공하는 topic·service·action과 interface 이름은 같습니다.

## 최신 릴리스

- [1.0.1](CHANGELOG.md#101---2026-12-17) (2026-12-17)
- [1.0.0](CHANGELOG.md#100---2026-12-11) (2026-12-11)
- [0.8.1](CHANGELOG.md#081---2026-11-12) (2026-11-12)

전체 변경은 [CHANGELOG](CHANGELOG.md)에 있습니다.

## 시스템 요구 사항

아래는 wrapper의 빌드·실행이 검증된 구성입니다.

| 구성 요소 | 요구 사항 |
|---|---|
| Operating System | Ubuntu 22.04 |
| ROS 2 | Humble |
| Control framework | `ros2_control` |
| SDK | `aidin_hand2` 1.x (`sdk/install.sh`로 설치) |
| CAN interface | USB to CAN FD adapter (SocketCAN), nominal 1 Mbit/s, data phase 5 Mbit/s |

## 아키텍처

다음 그림은 사용자 node의 명령과 로봇 핸드의 상태가 [ros2_control](https://control.ros.org/humble/index.html)의 controller와 hardware component를 거쳐 오가는 경로입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/readme/architecture_dark.svg">
  <img src="docs/assets/readme/architecture.svg" alt="아키텍처">
</picture>

사용자 node가 명령을 발행하는 경로는 2가지입니다. command controller의 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html)를 발행하는 방법([명령 message](docs/ko/09_commands.md#3-명령-message))과, user controller를 만들어 직접 정의한 topic으로 발행하는 방법([User controller 작성](docs/ko/15_user_controllers.md))입니다. 어느 경로든 한 손에 active인 command controller는 하나입니다.

상태는 `/joint_states`, `~/hand_state`, `~/hand_diagnostics`, `~/controller_config` topic으로 읽습니다([상태 정보](docs/ko/10_state.md)). `~`는 topic이나 service를 제공하는 node의 이름이고, `~/cmd` topic은 `/left_joint_position_controller/cmd`가 됩니다.

이 문서는 ros2_control의 controller_manager, hardware component, controller 개념을 씁니다. 개념은 [Getting Started](https://control.ros.org/humble/doc/getting_started/getting_started.html)에, chained mode와 reference interface는 [Controller Chaining](https://control.ros.org/humble/doc/ros2_control/controller_manager/doc/controller_chaining.html)에, spawner는 [controller_manager](https://control.ros.org/humble/doc/ros2_control/controller_manager/doc/userdoc.html)에 있습니다.

## 핸드 뷰어

문서에서 쓰는 joint 이름과 회전 방향은 아래 뷰어에서 직접 움직여 확인할 수 있습니다. Kapandji 동작을 테스트해 볼 수 있습니다.

<div align="center">

<a href="https://aidinrobotics.github.io/aidin-hand2-ros2/"><img src="docs/assets/readme/viewer_preview.webp" alt="AIDIN Hand Gen2 joint viewer"></a>

</div>

## 문서

### 하드웨어

- [사양](docs/ko/01_specification.md): 주요 사양, 관절·액추에이터 순서, 촉각 센서 번호
- [하드웨어 셋업](docs/ko/02_hardware_setup.md): 마운트와 배선

### 시작하기

- [실시간 설정](docs/ko/03_real_time_kernel_setup.md): 실시간 권한 설정(필수)과 PREEMPT_RT 커널(권장)
- [CAN FD 설정](docs/ko/04_can_fd_setup.md): CAN interface 설정
- [빌드와 설치](docs/ko/05_installation.md): SDK 설치와 wrapper 빌드
- [첫 실행](docs/ko/06_first_run.md): 실행부터 homing, 첫 명령, 정지까지

### 가이드

- [Launch 파일과 설정](docs/ko/07_launch_and_configuration.md): launch 인자와 controller 설정
- [동작 상태 제어](docs/ko/08_hand_operation.md): 제어 시작과 정지, homing, fault 복구
- [제어 모드와 명령](docs/ko/09_commands.md): controller 전환과 명령 발행
- [상태 정보](docs/ko/10_state.md): topic, message 필드, 적용된 설정
- [Tactile 센서](docs/ko/11_tactile_sensors.md): tactile 값 읽기와 bias 설정
- [Mock 하드웨어](docs/ko/12_run_without_the_robot_hand.md): mock hardware component 실행과 로봇 핸드와의 차이
- [로봇 모델](docs/ko/13_description.md): 모델을 RViz로 보기, 다른 도구용 URDF
- [ros2_control 통합](docs/ko/14_ros2_control_integration.md): ros2_control로 실행하는 로봇의 URDF와 launch 파일에 로봇 핸드 추가
- [User controller 작성](docs/ko/15_user_controllers.md): reference interface로 command controller를 쓰는 controller 작성

### 문제 해결

- [오류 메시지와 조치](docs/ko/16_error_messages.md): `E401` 같은 error code별 원인과 조치
- [문제 해결](docs/ko/17_troubleshooting.md): 빌드·실행·controller·service 문제 해결

### 참조

- [명령어 모음](docs/ko/19_command_reference.md): 왼손·오른손 실행·상태 확인·명령 발행·설정 명령어

### 도구

- [웹 대시보드](docs/ko/18_dashboard.md): 브라우저에서 상태 확인·동작 제어·설정 변경

### Package

| Package | 역할 |
|---|---|
| [aidin_hand2_bringup](aidin_hand2_bringup/README.ko.md) | launch 파일과 설정 파일 |
| [aidin_hand2_description](aidin_hand2_description/README.ko.md) | xacro·URDF·mesh와 `ros2_control` 매크로 |
| [aidin_hand2_controllers](aidin_hand2_controllers/README.ko.md) | command controller 4개와 broadcaster 3개 |
| [aidin_hand2_hardware](aidin_hand2_hardware/README.ko.md) | SDK를 호출하는 hardware component와 mock hardware component |
| [aidin_hand2_msgs](aidin_hand2_msgs/README.ko.md) | 상태 message와 service·action 정의 |
| [aidin_hand2_dashboard](aidin_hand2_dashboard/README.ko.md) | 진단·동작·controller·parameter를 다루는 웹 대시보드 |
| [aidin_hand2_examples](aidin_hand2_examples/README.ko.md) | user controller skeleton 4개 |

## 관련 저장소

- [aidin-hand2-sdk](https://github.com/aidinrobotics/aidin-hand2-sdk): C++ SDK
- [aidin-hand2-gui](https://github.com/aidinrobotics/aidin-hand2-gui): GUI

SDK 문서 중 wrapper 사용자가 함께 보는 것은 2개입니다. error code별 조치는 [오류 메시지와 조치](docs/ko/16_error_messages.md)에 있습니다.

- [C++ 가이드](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/06_cpp_usage_guide.md): wrapper가 드러내는 SDK lifecycle 상태·homing·명령의 뜻
- [Joint 동작 범위](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/12_workspace_limits.md): joint 목표가 투영되는 동작 범위
