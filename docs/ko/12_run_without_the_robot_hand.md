[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/12_run_without_the_robot_hand.md) | 한국어

# Mock 하드웨어

로봇 핸드 없이 mock hardware component로 wrapper를 실행하고, controller를 확인한 뒤 명령을 발행해 봅니다.
로봇 핸드가 도착하기 전에 wrapper를 살펴볼 때와 user controller를 개발할 때 사용합니다. 먼저 [5. 빌드와 설치](05_installation.md)를 마치십시오. RT kernel·CAN 설정과 homing은
필요하지 않습니다.

이 문서는 [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md)·[`aidin_hand2_description`](../../aidin_hand2_description/README.ko.md)
package를 다룹니다. 예제는 왼손을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. 제공하는 것**](#1-제공하는-것)<br>
&nbsp;&nbsp;[**2. 실행**](#2-실행)<br>
&nbsp;&nbsp;[**3. Controller 확인**](#3-controller-확인)<br>
&nbsp;&nbsp;[**4. 명령 발행**](#4-명령-발행)

## 1. 제공하는 것

mock hardware component는 로봇 핸드 없이 다음을 제공합니다.

- [joint position](09_commands.md#4-joint-position) 명령: `{side}_joint_position_controller`의 `~/cmd` topic으로 입력받습니다.
  homing 없이, 동작 범위 안으로 투영한 자세로 바로 이동합니다.
- [joint impedance](09_commands.md#5-joint-impedance) 명령: `{side}_joint_impedance_controller`의 `~/cmd` topic으로
  입력받습니다. joint position 명령과 같이 동작 범위 안으로 투영한 자세로 바로 이동합니다.
- [`/joint_states`](10_state.md#2-joint-state): joint 각도
- [state interface](15_user_controllers.md#3-interface): joint 각도, actuator 위치(`position_count`), tactile 값(모두 0).
  user controller에서 읽습니다.

명령 상태·diagnostics·controller 설정은 제공하지 않습니다. 이 값을 읽는 `{side}_hand_state_broadcaster`·
`{side}_diagnostics_broadcaster`·`{side}_controller_config_broadcaster`는 mock hardware component로 activate할 수 없고,
`aidin_hand2_mock.launch.py` 파일도 실행하지 않습니다. 직접 load하면 다음 메시지로 activate에 실패해 `inactive` 상태로
남습니다. `hand_state`·`hand_diagnostics`·`controller_config` topic은 로봇 핸드로 실행해 확인합니다.

```text
Can't activate controller 'left_hand_state_broadcaster': State interface with key 'left_commanded/command_mode' does not exist
```

`~/run`·`~/stop`·`~/clear_fault` service와 `~/home` action도 mock hardware component로 실행하면 호출할 수 없습니다.

## 2. 실행

새 터미널을 열 때마다 ROS 2와 워크스페이스 환경을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

양손 mock hardware component와 RViz를 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py
```

RViz에 양손이 나타납니다.
`ros2 launch`는 실행한 터미널에서 계속 실행되므로 이후 명령어는 다른 터미널에서 실행합니다.
출력의 `[Deprecated] Passing the robot description parameter ...`와
`Could not enable FIFO RT scheduling policy` warning은 `aidin_hand2_mock.launch.py` 실행에 영향을 주지 않습니다.

인자는 다음 3개입니다.

| 인자 | 기본값 | 설명 |
|---|---|---|
| `use_left_hand` | `true` | 왼손 mock hardware component를 만듭니다 |
| `use_right_hand` | `true` | 오른손 mock hardware component를 만듭니다 |
| `use_rviz` | `true` | RViz를 실행합니다. config는 `aidin_hand2_description/rviz/view_robot.rviz` |

다음은 왼손만 RViz 없이 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_right_hand:=false use_rviz:=false
```

## 3. Controller 확인

다른 터미널에서 hardware component와 controller 상태를 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
```

출력에서 다음을 확인합니다.

- hardware component `left_hand_control`과 `right_hand_control`이 `active` 상태이고, `plugin name`이
  `aidin_hand2_hardware/AidinHand2MockSystemInterface`입니다. 실제 로봇 핸드이면
  `aidin_hand2_hardware/AidinHand2SystemInterface`입니다.
- `joint_state_broadcaster`, `left_joint_position_controller`, `right_joint_position_controller`가
  `active` 상태입니다.

hardware component와 controller의 `active` 상태가 뜻하는 것은 [ros2_control 문서](https://control.ros.org/humble/doc/getting_started/getting_started.html)에 있습니다.

## 4. 명령 발행

`left_joint_position_controller`의 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 발행합니다.
첫 명령에는 active joint 16개의 이름을 모두 포함합니다. 이름과 필드 규칙은
[9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

다음은 왼손에 grasp 자세를 발행하는 예입니다. 값의 단위는 rad입니다.

```bash
ros2 topic pub --once \
  /left_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25,
               0.08, 0.45, 0.30,
               0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50,
               -0.08, 0.75, 0.60]}"
```

RViz에서 왼손이 grasp 자세로 굽습니다. `/joint_states` topic에서 명령한 각도를 확인합니다.

```bash
ros2 topic echo /joint_states --once
```

첫 명령 뒤에는 명령을 바꿀 joint의 이름과 값만 포함해 발행해도 됩니다. `joint_state_publisher_gui`의 슬라이더 창으로
명령을 발행하는 방법은 [9.8 슬라이더 명령](09_commands.md#8-슬라이더-명령)에 있습니다.

joint impedance 명령을 발행하려면 command controller를 전환합니다. `aidin_hand2_mock.launch.py`는 joint position
controller만 실행하므로, joint impedance controller를 `inactive` 상태로 load한 뒤 전환합니다.

```bash
ros2 control load_controller --set-state inactive left_joint_impedance_controller
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

전환한 뒤에는 grasp 자세 message를 `/left_joint_impedance_controller/cmd`로 발행합니다. 첫 명령에는 다시 16개 이름을
모두 포함합니다.
