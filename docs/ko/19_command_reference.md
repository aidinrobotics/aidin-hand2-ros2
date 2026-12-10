[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/19_command_reference.md) | 한국어

# 명령어 모음

wrapper를 사용하는 명령어를 왼손과 오른손으로 나누어 모은 찾아보기용 문서입니다. 각 행과 블록의 링크는 명령어의 조건과 결과를
설명하는 절로 이어지므로, 처음 실행하는 명령어는 그 절을 먼저 읽으십시오.
먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

왼손은 `left`와 CAN interface `can0`, 오른손은 `right`와 CAN interface `can1`을 기준으로 합니다. 명령어는 ROS 2와
워크스페이스 환경을 적용한 터미널에서 실행하고, `ros2 launch`는 한 터미널에서 계속 실행합니다.

이 문서는 [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md)·[`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)
package의 명령어를 다룹니다.

## 목차

&nbsp;&nbsp;[**1. 환경 적용**](#1-환경-적용)<br>
&nbsp;&nbsp;[**2. 실행**](#2-실행)<br>
&nbsp;&nbsp;[**3. 상태 확인**](#3-상태-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 양손 공통](#31-양손-공통)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 손별](#32-손별)<br>
&nbsp;&nbsp;[**4. 제어 시작·정지·복구**](#4-제어-시작정지복구)<br>
&nbsp;&nbsp;[**5. Controller 전환**](#5-controller-전환)<br>
&nbsp;&nbsp;[**6. 명령 발행**](#6-명령-발행)<br>
&nbsp;&nbsp;[**7. 설정 변경**](#7-설정-변경)<br>
&nbsp;&nbsp;[**8. Tactile bias**](#8-tactile-bias)<br>
&nbsp;&nbsp;[**9. 슬라이더 명령**](#9-슬라이더-명령)

## 1. 환경 적용

새 터미널을 열 때마다 ROS 2와 워크스페이스 환경을 적용합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## 2. 실행

> [!WARNING]
> `aidin_hand2.launch.py`를 실행하면 actuator가 enable되어 토크가 걸립니다. `auto_home:=true`이면 실행 직후 로봇 핸드가 hard stop까지
> 움직이므로 주변을 비운 뒤 실행하십시오.

양손을 `can0`·`can1`에서 homing 없이 실행합니다([7.2 인자](07_launch_and_configuration.md#2-인자)).

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can0 right_hand_interface:=can1 auto_home:=false
```

왼손만 `can0`에서 homing 없이 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

오른손만 `can1`에서 homing 없이 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_left_hand:=false right_hand_interface:=can1 auto_home:=false
```

로봇 핸드 없이 양손 mock hardware component와 RViz를 실행합니다([12.2 실행](12_run_without_the_robot_hand.md#2-실행)).

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py
```

## 3. 상태 확인

### 3.1 양손 공통

| 작업 | 명령어 | 절 |
|---|---|---|
| hardware component 상태 | `ros2 control list_hardware_components` | [6.3 상태 확인](06_first_run.md#3-상태-확인) |
| controller 상태 | `ros2 control list_controllers` | [6.3 상태 확인](06_first_run.md#3-상태-확인) |
| 전체 joint 각도·속도·effort | `ros2 topic echo /joint_states --once` | [10.2 Joint state](10_state.md#2-joint-state) |

### 3.2 손별

| 작업 | 왼손 | 오른손 | 절 |
|---|---|---|---|
| Diagnostics 한 번 읽기 | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --once` | [8.3 Diagnostics](08_hand_operation.md#3-diagnostics) |
| homing 진행 상태 | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --field homing_state` | [8.2.3 Home](08_hand_operation.md#23-home) |
| `Faulted` 원인 error code | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field error_code` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --once --field error_code` | [8.5 Faulted와 복구](08_hand_operation.md#5-faulted와-복구) |
| 제어·통신 루프 cycle 수 | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field loop_health.cycles` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --field loop_health.cycles` | [6.3 상태 확인](06_first_run.md#3-상태-확인) |
| Hand state 한 번 읽기 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once` | [10.3 Hand state](10_state.md#3-hand-state) |
| 로봇 핸드를 제어한 명령 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field commanded --flow-style` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field commanded --flow-style` | [10.3.2 Commanded state](10_state.md#32-commanded-state) |
| joint 각도 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field joints.position_rad` | [10.3.1 Actuator와 joint](10_state.md#31-actuator와-joint) |
| actuator 위치 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.position_count` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field actuators.position_count` | [10.3.1 Actuator와 joint](10_state.md#31-actuator와-joint) |
| actuator 전류 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.current_ma` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field actuators.current_ma` | [9.7.2 명령 발행](09_commands.md#72-명령-발행) |
| 적용된 설정 | `ros2 topic echo /left_controller_config_broadcaster/controller_config --once` | `ros2 topic echo /right_controller_config_broadcaster/controller_config --once` | [10.4 적용된 설정](10_state.md#4-적용된-설정) |

## 4. 제어 시작·정지·복구

| 작업 | 왼손 | 오른손 | 절 |
|---|---|---|---|
| 제어 시작 | `ros2 service call /left_hand_control/run std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/run std_srvs/srv/Trigger` | [8.2.1 Run](08_hand_operation.md#21-run) |
| 정지 | `ros2 service call /left_hand_control/stop std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/stop std_srvs/srv/Trigger` | [8.2.2 Stop](08_hand_operation.md#22-stop) |
| homing | `ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"` | `ros2 action send_goal --feedback /right_hand_control/home aidin_hand2_msgs/action/Home "{}"` | [8.2.3 Home](08_hand_operation.md#23-home) |
| fault 해제 | `ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/clear_fault std_srvs/srv/Trigger` | [8.2.4 Clear fault](08_hand_operation.md#24-clear-fault) |

복구 순서는 [8.5 Faulted와 복구](08_hand_operation.md#5-faulted와-복구)에 있습니다.

## 5. Controller 전환

command controller는 한 손에 하나만 활성화할 수 있습니다. 다음은 전환 방향마다 하나씩 고르는 명령어이므로, 필요한 줄 하나만 실행합니다
([9.2 Controller 전환](09_commands.md#2-controller-전환)). 다음은 왼손입니다.

```bash
# joint position → joint impedance
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_joint_impedance_controller
# joint impedance → joint position
ros2 control switch_controllers --strict --deactivate left_joint_impedance_controller --activate left_joint_position_controller
# joint position → actuator position
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_actuator_position_controller
# joint position → actuator effort
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_actuator_effort_controller
```

다음은 오른손입니다.

```bash
# joint position → joint impedance
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_joint_impedance_controller
# joint impedance → joint position
ros2 control switch_controllers --strict --deactivate right_joint_impedance_controller --activate right_joint_position_controller
# joint position → actuator position
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_actuator_position_controller
# joint position → actuator effort
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_actuator_effort_controller
```

## 6. 명령 발행

명령은 활성화된 command controller의 `~/cmd` topic에 발행합니다. 조건과 이름 대조 규칙은 [9.3 명령 message](09_commands.md#3-명령-message)에 있고,
`lifecycle` 값이 `Running`이며 `homing_state` 값이 `Succeeded`여야 적용됩니다.

다음은 joint position controller로 왼손에 grasp 자세를 발행하는 예입니다([9.4.2 명령 발행](09_commands.md#42-명령-발행)).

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

다음은 joint position controller로 오른손에 grasp 자세를 발행하는 예입니다.

```bash
ros2 topic pub --once \
  /right_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [right_thumb_joint0, right_thumb_joint1, right_thumb_joint2, right_thumb_joint3,
           right_index_joint1, right_index_joint2, right_index_joint3,
           right_middle_joint1, right_middle_joint2, right_middle_joint3,
           right_ring_joint1, right_ring_joint2, right_ring_joint3,
           right_baby_joint1, right_baby_joint2, right_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25,
               0.08, 0.45, 0.30,
               0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50,
               -0.08, 0.75, 0.60]}"
```

joint impedance controller는 topic을 `/left_joint_impedance_controller/cmd`나 `/right_joint_impedance_controller/cmd`로 바꾸고 같은 message를 발행합니다([9.5.2 명령 발행](09_commands.md#52-명령-발행)).

바꿀 joint의 이름과 값만 발행할 수도 있습니다. 다음은 index finger의 joint2만 0.90 rad로 바꾸는 예입니다.

| 왼손 | 오른손 |
|---|---|
| `ros2 topic pub --once /left_joint_position_controller/cmd sensor_msgs/msg/JointState "{name: [left_index_joint2], position: [0.90]}"` | `ros2 topic pub --once /right_joint_position_controller/cmd sensor_msgs/msg/JointState "{name: [right_index_joint2], position: [0.90]}"` |

다음은 actuator position controller로 index finger의 actuator2만 발행하는 예입니다. 현재 값에서 시작하십시오([9.6.2 명령 발행](09_commands.md#62-명령-발행)).

| 왼손 | 오른손 |
|---|---|
| `ros2 topic pub --once /left_actuator_position_controller/cmd sensor_msgs/msg/JointState "{name: [left_index_actuator2], position: [9192.0]}"` | `ros2 topic pub --once /right_actuator_position_controller/cmd sensor_msgs/msg/JointState "{name: [right_index_actuator2], position: [9192.0]}"` |

다음은 actuator effort controller로 왼손의 actuator 16개에 effort `300`을 발행하는 예입니다. 전환한 뒤 첫 message에는 16개 이름을 모두 포함합니다([9.7.2 명령 발행](09_commands.md#72-명령-발행)).

```bash
ros2 topic pub --once \
  /left_actuator_effort_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_thumb_actuator0, left_thumb_actuator1, left_thumb_actuator2, left_thumb_actuator3,
           left_index_actuator1, left_index_actuator2, left_index_actuator3,
           left_middle_actuator1, left_middle_actuator2, left_middle_actuator3,
           left_ring_actuator1, left_ring_actuator2, left_ring_actuator3,
           left_baby_actuator1, left_baby_actuator2, left_baby_actuator3],
    effort: [300.0, 300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0]}"
```

다음은 같은 명령을 오른손의 actuator 16개에 발행하는 예입니다.

```bash
ros2 topic pub --once \
  /right_actuator_effort_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [right_thumb_actuator0, right_thumb_actuator1, right_thumb_actuator2, right_thumb_actuator3,
           right_index_actuator1, right_index_actuator2, right_index_actuator3,
           right_middle_actuator1, right_middle_actuator2, right_middle_actuator3,
           right_ring_actuator1, right_ring_actuator2, right_ring_actuator3,
           right_baby_actuator1, right_baby_actuator2, right_baby_actuator3],
    effort: [300.0, 300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0]}"
```

## 7. 설정 변경

hardware node의 parameter를 실행 중에 바꿉니다. 형식과 허용 값은 [7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)에, 바꾸는 방법은
[7.3.2 설정 방법](07_launch_and_configuration.md#32-설정-방법)에 있습니다.

| Parameter | 왼손 | 오른손 |
|---|---|---|
| `max_effort` | `ros2 param set /left_hand_control max_effort "[800.0]"` | `ros2 param set /right_hand_control max_effort "[800.0]"` |
| `joint_position.filter_enabled` | `ros2 param set /left_hand_control joint_position.filter_enabled false` | `ros2 param set /right_hand_control joint_position.filter_enabled false` |
| `joint_position.cutoff_freq` | `ros2 param set /left_hand_control joint_position.cutoff_freq 5.0` | `ros2 param set /right_hand_control joint_position.cutoff_freq 5.0` |
| `joint_position.deadband` | `ros2 param set /left_hand_control joint_position.deadband 0.001` | `ros2 param set /right_hand_control joint_position.deadband 0.001` |
| `joint_impedance.stiffness` | `ros2 param set /left_hand_control joint_impedance.stiffness "[0.5]"` | `ros2 param set /right_hand_control joint_impedance.stiffness "[0.5]"` |
| `joint_impedance.filter_enabled` | `ros2 param set /left_hand_control joint_impedance.filter_enabled false` | `ros2 param set /right_hand_control joint_impedance.filter_enabled false` |
| `joint_impedance.cutoff_freq` | `ros2 param set /left_hand_control joint_impedance.cutoff_freq 5.0` | `ros2 param set /right_hand_control joint_impedance.cutoff_freq 5.0` |
| `workspace_clamp` | `ros2 param set /left_hand_control workspace_clamp preserve_flexion` | `ros2 param set /right_hand_control workspace_clamp preserve_flexion` |
| 현재 `max_effort` 읽기 | `ros2 param get /left_hand_control max_effort` | `ros2 param get /right_hand_control max_effort` |

## 8. Tactile bias

아무것도 로봇 핸드에 닿지 않은 상태에서 설정합니다([11.2 Bias](11_tactile_sensors.md#2-bias)).

| 작업 | 왼손 | 오른손 |
|---|---|---|
| bias 설정 | `ros2 service call /left_hand_control/set_tactile_bias std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/set_tactile_bias std_srvs/srv/Trigger` |
| bias 초기화 | `ros2 service call /left_hand_control/reset_tactile_bias std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/reset_tactile_bias std_srvs/srv/Trigger` |
| bias 읽기 | `ros2 service call /left_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias` | `ros2 service call /right_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias` |
| index finger tactile 값 읽기 | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field tactile_index` |

## 9. 슬라이더 명령

`joint_state_publisher_gui`의 슬라이더로 joint position controller에 명령을 발행합니다. 창을 열자마자 모든 joint `0`의 자세를 발행하므로
주의 사항을 먼저 읽으십시오([9.8 슬라이더 명령](09_commands.md#8-슬라이더-명령)). 다음은 왼손입니다.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/left_joint_position_controller/cmd -r __node:=left_cmd_slider -p rate:=120
```

다음은 오른손입니다.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/right_joint_position_controller/cmd -r __node:=right_cmd_slider -p rate:=120
```
