[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_description

`aidin_hand2_description` package는 로봇 핸드의 xacro·URDF·mesh와 `ros2_control` 매크로를 제공합니다.

## 매크로

| 매크로 | 파일 | 역할 | 문서 |
|---|---|---|---|
| `aidin_hand2_left`·`aidin_hand2_right` | `xacro/aidin_hand2_left.urdf.xacro`·`xacro/aidin_hand2_right.urdf.xacro` | 왼손·오른손의 링크·joint·mesh | [URDF에 매크로 추가](../docs/ko/14_ros2_control_integration.md#1-urdf에-매크로-추가) |
| `aidin_hand2_ros2_control` | `ros2_control/aidin_hand2.ros2_control.xacro` | hardware component와 interface 선언 | [매크로 인자](../docs/ko/14_ros2_control_integration.md#4-매크로-인자) |

## 파일

| 파일 | 역할 | 문서 |
|---|---|---|
| `xacro/aidin_hand2.urdf.xacro` | 단독 실행 launch 파일(`aidin_hand2.launch.py`·`aidin_hand2_mock.launch.py`·`description.launch.py`)이 쓰는 최상위 xacro | [Launch 파일](../docs/ko/07_launch_and_configuration.md#1-launch-파일) |
| `urdf/aidin_hand2_left.urdf`·`urdf/aidin_hand2_right.urdf` | `package://`를 해석하지 않는 도구용 URDF | [다른 도구용 URDF](../docs/ko/13_description.md#2-다른-도구용-urdf) |
| `launch/description.launch.py` | 모델을 RViz로 보기 | [모델 보기](../docs/ko/13_description.md#1-모델-보기) |

## 관련 문서

- [Description](../docs/ko/13_description.md): 모델을 RViz로 보기, 다른 도구용 URDF
- [ros2_control 통합](../docs/ko/14_ros2_control_integration.md): 로봇의 URDF에 로봇 핸드 붙이기
