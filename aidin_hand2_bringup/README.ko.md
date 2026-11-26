[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_bringup

`aidin_hand2_bringup` package는 로봇 핸드, mock hardware component, controller, GUI bridge를 실행하는 launch 파일과 설정 파일을
제공합니다.

## Launch 파일

| 파일 | 역할 | 문서 |
|---|---|---|
| `aidin_hand2.launch.py` | 로봇 핸드를 단독으로 실행 | [인자](../docs/ko/07_launch_and_configuration.md#2-인자) |
| `aidin_hand2_mock.launch.py` | 로봇 핸드 없이 mock hardware component로 실행 | [실행](../docs/ko/12_run_without_the_robot_hand.md#2-실행) |
| `aidin_hand2_controllers.launch.py` | 실행 중인 controller_manager에 controller만 spawn | [Launch 파일에 include 추가](../docs/ko/14_ros2_control_integration.md#2-launch-파일에-include-추가) |
| `gui_bridge.launch.py` | GUI가 접속하는 rosbridge 실행 | [GUI bridge](../docs/ko/07_launch_and_configuration.md#4-gui-bridge) |

## 설정 파일

| 파일 | 역할 | 문서 |
|---|---|---|
| `config/hand_bringup.yaml` | `aidin_hand2.launch.py` 파일의 launch 인자 기본값 | [인자 파일](../docs/ko/07_launch_and_configuration.md#222-인자-파일) |
| `config/controllers.yaml` | controller 목록과 설정, hardware component 설정의 초깃값 | [Controller 설정](../docs/ko/07_launch_and_configuration.md#3-controller-설정) |
| `config/controllers_mock.yaml` | `aidin_hand2_mock.launch.py` 파일이 쓰는 controller 목록 | [실행](../docs/ko/12_run_without_the_robot_hand.md#2-실행) |

## 관련 문서

- [첫 실행](../docs/ko/06_first_run.md): 로봇 핸드의 첫 실행
- [Launch 파일과 설정](../docs/ko/07_launch_and_configuration.md): launch 인자와 기본값, 설정 파일, GUI bridge
- [로봇 핸드 없이 실행](../docs/ko/12_run_without_the_robot_hand.md): `aidin_hand2_mock.launch.py` 파일
- [ros2_control 통합](../docs/ko/14_ros2_control_integration.md): 로봇의 launch 파일에서 로봇 핸드 controller 실행
