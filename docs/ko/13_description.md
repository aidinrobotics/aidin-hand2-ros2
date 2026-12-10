[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/13_description.md) | 한국어

# 로봇 모델

로봇 핸드 모델을 RViz로 보는 방법과 ROS 2 밖의 도구에서 여는 URDF를 설명합니다. 로봇의 URDF에 로봇 핸드를 붙이는
방법은 [14.1 URDF에 매크로 추가](14_ros2_control_integration.md#1-urdf에-매크로-추가)에 있습니다.

이 문서는 [`aidin_hand2_description`](../../aidin_hand2_description/README.ko.md) package를 다룹니다. 명령어는 ROS 2와
워크스페이스 환경을 적용한 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

> [!NOTE]
> 현재 모델의 link 질량과 관성에는 실제 로봇 핸드의 값이 반영되어 있지 않습니다. 실제 값은 반영 예정입니다.

## 목차

&nbsp;&nbsp;[**1. 모델 보기**](#1-모델-보기)<br>
&nbsp;&nbsp;[**2. 다른 도구용 URDF**](#2-다른-도구용-urdf)

## 1. 모델 보기

[`description.launch.py`](../../aidin_hand2_description/launch/description.launch.py)는 hardware 없이 로봇 핸드 모델만
RViz에 표시합니다. 이 launch 파일도 `/joint_states` topic과 TF를 발행하므로, 로봇 핸드나 mock hardware component를 실행한
`ros2 launch`가 있으면 먼저 종료하십시오.

```bash
ros2 launch aidin_hand2_description description.launch.py                        # 양손
ros2 launch aidin_hand2_description description.launch.py use_right_hand:=false  # 왼손만
```

| 인자 | 기본값 | 설명 |
|---|---|---|
| `use_left_hand` | `true` | 왼손을 표시합니다 |
| `use_right_hand` | `true` | 오른손을 표시합니다 |
| `use_gui` | `true` | `joint_state_publisher_gui`의 슬라이더 창으로 joint를 움직입니다 |

## 2. 다른 도구용 URDF

[`urdf/`](../../aidin_hand2_description/urdf) 디렉터리의 URDF는 `package://`를 해석하지 않는 도구용입니다.
