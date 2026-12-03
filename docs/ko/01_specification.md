[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 사양

AIDIN Hand Gen2의 하드웨어 사양입니다.

## 목차

&nbsp;&nbsp;[**1. 주요 사양**](#1-주요-사양)<br>
&nbsp;&nbsp;[**2. Joint와 actuator**](#2-joint와-actuator)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Active joint](#21-active-joint)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 전체 joint](#22-전체-joint)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Actuator](#23-actuator)<br>
&nbsp;&nbsp;[**3. Tactile 센서**](#3-tactile-센서)

## 1. 주요 사양

다음 그림은 정면과 측면에서 본 외형 치수이며, 단위는 mm입니다. 엄지를 펼친 그림의 자세에서 전체 폭은
243.5 mm입니다.

<img src="../assets/specification/dimensions.png" alt="AIDIN Hand Gen2 정면과 측면 외형 치수, 단위 mm" width="900">

| 항목 | 값 |
|---|---|
| Degrees of freedom (hand) | 21 DoF(active 16, passive 5) |
| Degrees of freedom (finger) | thumb 4 DoF, finger 3 DoF |
| Fingertip force | 23 N |
| Payload | 28 kg |
| Joint speed | 140°/s |
| Size | 220 × 95 × 75.5 mm |
| Weight | 1.25 kg |
| Tactile sensor | 143 EA(finger 85 EA, palm 58 EA) |
| Tactile sampling rate | 100 Hz |
| Communication | CAN FD |
| Control rate | 500 Hz |
| Mount | ISO 9409-1-50-4-M6 |
| Hand type | A, B, C |

hand type은 로봇 핸드를 전달할 때 함께 안내하며, SDK를 빌드할 때 선택합니다(SDK의 [SDK build & install](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/v0.8.x/docs/ko/06_sdk_build_and_install.md#2-build)).

## 2. Joint와 actuator

다음 그림은 모든 joint가 0 rad인 양손의 joint 위치와 + 회전 방향입니다. middle·ring·baby finger는 index finger와
같아 위치만 표시했습니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/joints_dark.svg">
  <img src="../assets/specification/joints.svg" alt="AIDIN Hand Gen2 joint 위치와 회전 방향">
</picture>

### 2.1 Active joint

명령과 controller 설정의 joint 배열은 active joint 16개입니다. thumb 4개 뒤에 index, middle, ring, baby가 3개씩
이어집니다. 다음 표의 인덱스는 배열 위치입니다.

| 배열 인덱스 | Active joint |
|---|---|
| 0~3 | `thumb_joint0`~`thumb_joint3` |
| 4~6 | `index_joint1`~`index_joint3` |
| 7~9 | `middle_joint1`~`middle_joint3` |
| 10~12 | `ring_joint1`~`ring_joint3` |
| 13~15 | `baby_joint1`~`baby_joint3` |

### 2.2 전체 joint

passive `joint4`를 포함한 joint 배열은 길이가 21입니다. [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) message의 joint 필드가 이 순서를 따릅니다.

| 배열 인덱스 | Joint | Active joint 인덱스 |
|---|---|---|
| 0~3 | `thumb_joint0`~`thumb_joint3` | 0~3 |
| 4 | `thumb_joint4` | passive |
| 5~7 | `index_joint1`~`index_joint3` | 4~6 |
| 8 | `index_joint4` | passive |
| 9~11 | `middle_joint1`~`middle_joint3` | 7~9 |
| 12 | `middle_joint4` | passive |
| 13~15 | `ring_joint1`~`ring_joint3` | 10~12 |
| 16 | `ring_joint4` | passive |
| 17~19 | `baby_joint1`~`baby_joint3` | 13~15 |
| 20 | `baby_joint4` | passive |

### 2.3 Actuator

actuator 배열의 길이는 16이고, finger 순서는 active joint와 같습니다.

| 배열 인덱스 | Actuator |
|---|---|
| 0~3 | `thumb_actuator0`~`thumb_actuator3` |
| 4~6 | `index_actuator1`~`index_actuator3` |
| 7~9 | `middle_actuator1`~`middle_actuator3` |
| 10~12 | `ring_actuator1`~`ring_actuator3` |
| 13~15 | `baby_actuator1`~`baby_actuator3` |

같은 인덱스의 joint와 actuator가 물리적으로 일대일 대응하는 것은 아닙니다. SDK가 kinematics로 두 공간 사이의
값을 변환합니다.

## 3. Tactile 센서

그림의 번호 하나가 taxel(감지 점) 하나입니다. 다음 그림은 양손을 손바닥 쪽에서 본 모습입니다. thumb은 패드가 보이도록 손에서 떼어 옆에 세웠습니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/tactile_dark.svg">
  <img src="../assets/specification/tactile.svg" alt="AIDIN Hand Gen2 tactile sensor 번호, 배열별">
</picture>

**(ROS 2)**

`hand_state` 필드와 그림 번호는 다음과 같이 대응합니다.

| 영역 | 그림 번호 | `hand_state` 필드 | 필드 인덱스 |
|---|---|---|---|
| finger | 0~16 | `tactile_thumb`~`tactile_baby` | 그림 번호 |
| palm1 upper | 0~19 | `tactile_palm1_upper` | 그림 번호 |
| palm1 lower | 20~39 | `tactile_palm1_lower` | 그림 번호 − 20 |
| palm2 | 40~57 | `tactile_palm2` | 그림 번호 − 40 |

tactile 값을 읽는 방법은 [7.4 Read state](07_control_guide.md#4-read-state), bias를 다루는 방법은 [7.4.3 Tactile bias](07_control_guide.md#43-tactile-bias)에 있습니다.

다음 그림은 SDK의 tactile 번호(0~142)이며 참고용입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/tactile_flat_dark.svg">
  <img src="../assets/specification/tactile_flat.svg" alt="AIDIN Hand Gen2 tactile sensor 번호, 0~142">
</picture>

**(SDK)**
