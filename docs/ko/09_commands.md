[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/09_commands.md) | 한국어

# 제어 모드와 명령

homing을 마친 로봇 핸드에 목표값을 발행하는 방법을 설명합니다. 제어 방식에 맞는 controller를 선택하고 전환한 뒤
명령을 발행하고, controller별 설정과 effort 상한을 조정합니다. 먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

이 문서는 [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)·[`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.ko.md)
package를 다룹니다. 예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. Controller**](#1-controller)<br>
&nbsp;&nbsp;[**2. Controller 전환**](#2-controller-전환)<br>
&nbsp;&nbsp;[**3. 명령 message**](#3-명령-message)<br>
&nbsp;&nbsp;[**4. Joint position**](#4-joint-position)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 전환](#41-전환)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 명령 발행](#42-명령-발행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 설정](#43-설정)<br>
&nbsp;&nbsp;[**5. Joint impedance**](#5-joint-impedance)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 전환](#51-전환)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 명령 발행](#52-명령-발행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 설정](#53-설정)<br>
&nbsp;&nbsp;[**6. Actuator position**](#6-actuator-position)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 전환](#61-전환)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 명령 발행](#62-명령-발행)<br>
&nbsp;&nbsp;[**7. Actuator effort**](#7-actuator-effort)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[7.1 전환](#71-전환)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[7.2 명령 발행](#72-명령-발행)<br>
&nbsp;&nbsp;[**8. 슬라이더 명령**](#8-슬라이더-명령)

> [!IMPORTANT]
> 이 문서의 예제는 왼손을 다음 명령어로 실행하고 homing을 마친 상태를 기준으로 합니다. `ros2 launch`는 이 터미널에서
> 계속 실행하고, 나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```
>
> homing은 실행할 때마다 다시 해야 합니다. homing은 finger를 hard stop까지 움직이므로 주변을 비운 뒤
> `~/home` action을 호출하고, 마지막 줄이 `Goal finished with status: SUCCEEDED`인지 확인합니다([8.2.3 Home](08_hand_operation.md#23-home)).
>
> ```bash
> ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
> ```

## 1. Controller

로봇 핸드마다 command controller는 하나만 활성화할 수 있습니다. `aidin_hand2.launch.py`는 command controller
4개를 모두 load하고 `{side}_joint_position_controller`만 활성화합니다.

| Controller | 입력 | 용도 |
|---|---|---|
| [`{side}_joint_position_controller`](#4-joint-position) | active joint 16개의 목표 각도 [rad] | joint 각도로 자세를 지정합니다 |
| [`{side}_joint_impedance_controller`](#5-joint-impedance) | active joint 16개의 목표 각도 [rad] | joint 각도 목표를 부드럽게 따릅니다. finger가 외력에 밀리게 두거나 쥐는 힘을 조절할 때 사용합니다 |
| [`{side}_actuator_position_controller`](#6-actuator-position) | actuator 16개의 목표 위치 [encoder count] | actuator 위치를 직접 지정합니다 |
| [`{side}_actuator_effort_controller`](#7-actuator-effort) | actuator 16개의 목표 effort [정격 전류(400 mA)의 0.1%] | actuator effort를 직접 지정합니다. 부호는 방향입니다 |

모든 command controller의 actuator effort는 `max_effort` parameter 값으로 제한됩니다. 형식과 기본값은
[7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)에 있고, SDK에 적용된 값은
[10.4 적용된 설정](10_state.md#4-적용된-설정)으로 확인합니다. 다음은 actuator 전체에 같은 값을 주는 예입니다.

```bash
ros2 param set /left_hand_control max_effort "[800.0]"
```

## 2. Controller 전환

제어 방식을 바꿀 때는 지금 `active` 상태인 command controller를 비활성화하고 다른 command controller를 활성화합니다.
두 동작은 `switch_controllers` 명령어 하나로 요청합니다. 다음은 joint position에서 joint impedance로 바꾸는 예입니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

`--strict`를 붙이면 2개 중 하나라도 실패하면 상태를 변경하지 않습니다. `ros2 control list_controllers`에서
`left_joint_impedance_controller`가 `active` 상태이면 전환된 것입니다. controller별 명령어는 4~7장의 첫 절에 있습니다.

- 전환한 controller는 첫 명령을 수신할 때까지 전환한 순간의 자세를 유지합니다. actuator effort controller는 예외입니다
  ([9.7.1 전환](#71-전환)).
- command controller를 모두 비활성화하면 actuator는 enable 상태로 effort `0`을 입력받습니다. 제어를 종료하려면
  `~/stop` service를 호출합니다([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 3. 명령 message

활성화된 command controller의 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 발행합니다. `~`는 controller
이름이므로 왼손 joint position controller의 입력 topic은 `/left_joint_position_controller/cmd`입니다.
controller마다 읽는 필드와 이름이 다릅니다.

| Topic | 읽는 필드 | 이름 | 단위 |
|---|---|---|---|
| `/{side}_joint_position_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_joint_impedance_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_actuator_position_controller/cmd` | `position` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | encoder count. `int32` 범위 |
| `/{side}_actuator_effort_controller/cmd` | `effort` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | 정격 전류(400 mA)의 0.1%. 부호가 방향이고 `1000`이 400 mA |

이름 16개와 배열 순서는 [1.2 관절과 액추에이터](01_specification.md#2-관절과-액추에이터)에 있습니다.
command controller는 `~/cmd` topic을 RMW 기본 QoS로 구독합니다.

command controller는 `name` 필드를 위 표의 이름과 대조하며, `name` 필드의 순서는 자유입니다.
반대쪽 손의 이름이나 passive `joint4`처럼 controller가 사용하지 않는 이름은 무시합니다. `name`을 비우면 값 16개를 배열 순서로 입력받습니다. `name`과 값의 길이가
다르거나 이름이 중복된 message는 command controller가 warning을 남기고 버립니다.

명령을 바꿀 joint나 actuator의 이름과 값만 포함해 발행할 수 있습니다. message에 없거나 값이 NaN인 joint·actuator는 현재 명령 값을
유지합니다. 다만 유지할 값이 없으면 message 전체가 적용되지 않으므로, 다음 경우에는 첫 message에 16개 이름을 모두 포함합니다.

- actuator effort controller로 전환한 직후
- `~/run` service로 제어를 재개하거나 homing을 다시 마친 직후. actuator position controller는 이때도 일부 이름만
  발행할 수 있습니다

mock hardware component로 실행하면 첫 message에 16개 이름을 모두 포함합니다
([12.4 명령 발행](12_run_without_the_robot_hand.md#4-명령-발행)).

명령은 다음 3가지 조건이 모두 맞을 때 적용됩니다.

| 상태 | 필요한 값 | 확인 위치 |
|---|---|---|
| 명령을 입력받는 command controller | `active` | `ros2 control list_controllers` |
| `lifecycle` 필드 | `2`(`Running`) | `hand_diagnostics` topic |
| `homing_state` 필드 | `1`(`Succeeded`) | `hand_diagnostics` topic |

다음 명령어로 세 상태를 확인합니다. 첫 명령어의 출력에서 command controller의 상태를, 둘째 명령어의 출력에서
`lifecycle`·`homing_state` 값을 확인합니다.

```bash
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

wrapper는 3가지 조건이 맞지 않을 때 수신한 명령을 버립니다. 조건을 확인한 뒤 발행하십시오.

mock hardware component로 실행하면 homing 없이 같은 topic으로 발행할 수 있습니다([12. Mock 하드웨어](12_run_without_the_robot_hand.md)).

조건이 맞는데도 command controller가 명령을 적용하지 않으면 `ros2 launch` 터미널에 다음 warning이 남습니다. 문구의
`JointPosition`은 controller에 따라 `JointImpedance`·`ActuatorPosition`·`ActuatorEffort`로 바뀌고, user controller
skeleton의 문구에는 `JointPosition upper command dropped`처럼 `upper`가 붙습니다.

| 문구 | 원인 | 조치 |
|---|---|---|
| `command skipped: some axes have never been commanded` | message에 없거나 NaN인 축에 유지할 직전 명령이 없는 경우 | 첫 message에 16개 이름을 모두 유한한 값으로 포함합니다 |
| `JointPosition reference ignored: it has an Inf value` | Inf 값은 NaN 값과 같이 직전 명령 값으로 대체됩니다 | 유한한 값을 발행합니다 |
| `JointPosition command dropped: name and position differ in length, or a name repeats` | `name`과 값 배열의 길이가 다르거나, 같은 이름이 두 번 있거나, `name`을 비우고 값을 16개가 아닌 개수로 발행해 message 전체를 버린 경우 | 위 표의 형식으로 발행합니다. actuator effort controller는 `position` 대신 `effort`를 읽습니다 |
| `[left_hand_control]: [E112] cannot set command: target contains NaN/Inf or a value out of range` | 값이 유한한데도 SDK가 명령을 거부한 경우. actuator position 명령이 `int32` 범위를 벗어난 경우가 해당 | 명령 값을 `int32` 범위 안에서 발행합니다. 거부가 이어지면 이 warning이 10 s에 한 번 남고 `hand_diagnostics` topic의 `rejected_command_count` 필드가 늘어납니다([16.2 E1xx 인자와 설정](16_error_messages.md#2-e1xx-인자와-설정)) |

같은 명령을 유지하려고 계속 publish할 필요는 없습니다.

> [!IMPORTANT]
> publisher가 끊겨도 로봇 핸드는 마지막 명령을 유지합니다. 정지하려면 `~/stop` service를
> 호출하십시오([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 4. Joint position

active joint 16개의 목표 각도로 자세를 지정합니다. joint 목표는 finger별
[동작 범위](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/12_workspace_limits.md) 안으로 투영됩니다.
이동 속도는 제한하지 않으므로, 속도를 제한하려면 상위 애플리케이션에서 시간에 따른 목표값을 만들어 발행합니다.

### 4.1 전환

`aidin_hand2.launch.py`로 실행하면 joint position controller가 이미 `active` 상태이므로 전환할 필요가 없습니다. 다른 controller에서 돌아올 때 전환합니다. 다음은
joint impedance controller에서 돌아오는 예입니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_impedance_controller \
  --activate left_joint_position_controller
```

### 4.2 명령 발행

다음은 grasp 자세를 발행하는 예입니다.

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

명령을 바꿀 joint의 이름과 값만 포함해 발행할 수도 있습니다([9.3 명령 message](#3-명령-message)). 다음은 index finger의 joint2만 0.90 rad로 바꾸는 예입니다.

```bash
ros2 topic pub --once \
  /left_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_index_joint2], position: [0.90]}"
```

현재 각도는 `hand_state` topic의 `joints.position_rad` 필드로 확인합니다. `joints.position_rad` 필드는 passive
`joint4`를 포함한 21개라 명령과 순서가 다릅니다([1.2.1 전체 관절](01_specification.md#21-전체-관절)).

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad
```

### 4.3 설정

명령의 filter와 deadband는 `joint_position.*` parameter로 바꿉니다. 형식과 기본값은
[7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)에 있습니다.

```bash
ros2 param set /left_hand_control joint_position.filter_enabled false
ros2 param set /left_hand_control joint_position.cutoff_freq 5.0
ros2 param set /left_hand_control joint_position.deadband 0.001
```

## 5. Joint impedance

joint 각도 목표를 부드럽게 따릅니다. finger가 외력에 밀리게 두거나 쥐는 힘을 조절할 때 사용합니다. joint 목표는
finger별 동작 범위 안으로 투영되고, actuator effort는 `max_effort` 값을 넘지 않습니다([9.1 Controller](#1-controller)).

### 5.1 전환

joint position controller에서 전환합니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

`ros2 control list_controllers`에서 `left_joint_impedance_controller`가 `active`인지 확인합니다.

### 5.2 명령 발행

다음은 [9.4.2 명령 발행](#42-명령-발행)과 같은 자세를 발행하는 예입니다.

```bash
ros2 topic pub --once \
  /left_joint_impedance_controller/cmd \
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

현재 각도는 `hand_state` topic의 `joints.position_rad` 필드로 확인합니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad
```

### 5.3 설정

stiffness와 명령의 filter는 `joint_impedance.*` parameter로 바꿉니다. 형식과 기본값은
[7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)에 있습니다.

```bash
ros2 param set /left_hand_control joint_impedance.stiffness "[0.5]"
ros2 param set /left_hand_control joint_impedance.filter_enabled false
ros2 param set /left_hand_control joint_impedance.cutoff_freq 5.0
```

다음은 모든 finger의 joint3만 `0.5`로 낮추는 예입니다. 배열은 [능동 관절 순서](01_specification.md#22-능동-관절)입니다.

```bash
ros2 param set /left_hand_control joint_impedance.stiffness \
  "[0.8, 0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5]"
```

## 6. Actuator position

actuator 위치를 encoder count로 직접 지정합니다. `0`이 hard stop 위치이고 homing을 마친 직후 값은 `1000`
근처입니다. 목표가 `int32` 범위를 벗어나면 SDK가 명령을 거부하고 `hand_diagnostics` topic의 `rejected_command_count`
필드가 증가합니다.

> [!IMPORTANT]
> actuator position 명령은 동작 범위 안으로 투영되지 않습니다. 목표는 `hand_state` topic의
> `actuators.position_count` 필드에서 읽은 현재 값 근처에서 시작하십시오.

### 6.1 전환

joint position controller에서 전환합니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_position_controller
```

`ros2 control list_controllers`에서 `left_actuator_position_controller`가 `active`인지 확인합니다.

### 6.2 명령 발행

현재 값을 읽습니다. 배열은 명령과 같은 [actuator 순서](01_specification.md#23-액추에이터)입니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.position_count
```

목표는 읽은 현재 값을 조금씩 바꿔 발행하며, 바꿀 actuator만 발행해도 됩니다. 다음은 index finger의 actuator2를
현재 값보다 `8192` count 큰 위치로 발행하는 예입니다.

```bash
ros2 topic pub --once \
  /left_actuator_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_index_actuator2], position: [9192.0]}"
```

현재 위치는 같은 `actuators.position_count` 필드로 확인합니다.

## 7. Actuator effort

actuator effort를 직접 지정합니다. 단위는 정격 전류(400 mA)의 0.1%이고 부호가 방향이며, `1000`이 400 mA입니다.
SDK는 절댓값을 actuator별 `max_effort` 값으로 제한한 뒤 전송합니다([9.1 Controller](#1-controller)).

> [!WARNING]
> actuator effort는 위치 제한 없이 토크를 계속 가할 수 있습니다. 물체와의 접촉·기구 제한을 확인하고
> 정지 수단을 준비한 상태에서 사용하십시오.

### 7.1 전환

joint position controller에서 전환합니다. 전환한 뒤 첫 명령을 받기 전까지는 joint position의 마지막 명령이
계속 적용됩니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_effort_controller
```

### 7.2 명령 발행

전환한 뒤 첫 message에는 16개 이름을 모두 포함합니다. 다음은 `300`을 발행하는 예입니다.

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

SDK가 `max_effort` 값으로 제한해 송신한 effort는 `hand_state` topic의 `commanded.setpoint` 필드에, 측정 전류는
`actuators.current_ma` 필드[mA]에 있습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.current_ma
```

> [!IMPORTANT]
> publisher를 끝내도 마지막 effort는 계속 걸려 있습니다. 멈추려면 position 계열 controller로 전환해 전환한 순간의
> 자세를 유지하거나([9.4.1 전환](#41-전환)), `~/stop` service로 토크를 끕니다([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 8. 슬라이더 명령

ROS 2 도구인 `joint_state_publisher_gui`는 joint마다 끌어서 값을 바꾸는 슬라이더가 있는 창을 띄우고, 슬라이더 값을
`sensor_msgs/JointState` message로 발행합니다. 이 message를 joint position controller나 joint impedance controller의
`~/cmd` topic으로 발행하면 슬라이더를 움직여 자세를 바꿀 수 있습니다. 자세를 찾아보거나 각 joint의 움직이는 방향을
확인할 때 사용합니다. 명령을 발행할 controller가 `active` 상태여야 합니다([9.4.1 전환](#41-전환),
[9.5.1 전환](#51-전환)).

> [!WARNING]
> 슬라이더 창은 열리자마자 모든 joint `0`의 자세를 발행하므로 로봇 핸드가 곧바로 그 자세로 이동합니다.
> 모든 joint `0`의 자세는 homing 직후의 자세와 거의 같습니다. 다른 자세로 물체를 쥐고 있다면 놓은 뒤 실행하십시오.
> 로봇 핸드는 토크가 걸린 상태입니다. 슬라이더를 크게 움직이면 finger가 그만큼 빠르게
> 움직입니다. 물체나 사람과 접촉할 수 있는 자리에서는 사용하지 마십시오.

다음은 왼손의 joint position controller로 발행하는 예입니다. joint impedance controller로 발행하려면 topic을
`/left_joint_impedance_controller/cmd`로 바꾸고, 오른손은 topic과 node 이름의 `left`를 `right`로 바꿉니다.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/left_joint_position_controller/cmd -r __node:=left_cmd_slider -p rate:=120
```

- `rate` parameter는 슬라이더 값을 발행하는 주기[Hz]입니다. 기본값 `10`보다 높여야 슬라이더를 움직일 때 로봇 핸드가
  부드럽게 따라옵니다.
- 반대쪽 손의 슬라이더와 passive `joint4` 슬라이더는 적용되지 않습니다.
- 창을 닫아도 마지막 명령은 유지됩니다. 정지는 [8.2.2 Stop](08_hand_operation.md#22-stop)의 `~/stop` service로 합니다.
