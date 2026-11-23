[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Commands

homing을 마친 로봇 핸드에 목표값을 보내는 방법을 설명합니다. 제어 방식에 맞는 controller를 고르고 전환한 뒤
목표를 보내고, 그 controller의 설정과 effort 상한을 조정합니다. launch와 homing은
[First run](04_first_run.md)이나 [Hand operation](06_hand_operation.md)으로 먼저 마치십시오.
아래 예제는 왼손과 기본 node 이름을 사용합니다. `{side}`는 `left` 또는 `right`입니다.
launch는 계속 실행하고, 명령은 ROS와 workspace 환경을 적용한 다른 터미널에서 실행합니다.

로봇 핸드는 대상 command controller가 `active` 상태이고 `hand_diagnostics`의 `lifecycle` 필드가 `Running`,
`homing_state` 필드가 `Succeeded`일 때 command를 적용합니다. 세 값을 확인하는 방법은
[1.2 When commands apply](06_hand_operation.md#12-when-commands-apply)에 있습니다.
mock에서는 homing 없이 같은 topic으로 보낼 수 있고 [8. Settings](#8-settings)의 parameter는 없습니다.
mock 실행은 [Run without the robot hand](09_run_without_the_robot_hand.md)에 있습니다.

## Contents

&nbsp;&nbsp;[**1. Choose a controller**](#1-choose-a-controller)<br>
&nbsp;&nbsp;[**2. Switch controllers**](#2-switch-controllers)<br>
&nbsp;&nbsp;[**3. Command message**](#3-command-message)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Names](#31-names)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Partial messages](#32-partial-messages)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 Limits](#33-limits)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4 Command lifetime](#34-command-lifetime)<br>
&nbsp;&nbsp;[**4. Joint position**](#4-joint-position)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Send a target](#41-send-a-target)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Send with sliders](#42-send-with-sliders)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Filter and deadband](#43-filter-and-deadband)<br>
&nbsp;&nbsp;[**5. Joint impedance**](#5-joint-impedance)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Send a target](#51-send-a-target)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 Stiffness and filter](#52-stiffness-and-filter)<br>
&nbsp;&nbsp;[**6. Actuator position**](#6-actuator-position)<br>
&nbsp;&nbsp;[**7. Actuator effort**](#7-actuator-effort)<br>
&nbsp;&nbsp;[**8. Settings**](#8-settings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[8.1 Max effort](#81-max-effort)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[8.2 Change and keep settings](#82-change-and-keep-settings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[8.3 Settings in effect](#83-settings-in-effect)

## 1. Choose a controller

command controller는 목표값을 받아 SDK에 전달합니다. 로봇 핸드마다 command controller 하나만 활성화할 수
있고, 상태를 발행하는 broadcaster는 함께 사용합니다. 기본 launch는 네 command controller를 모두 load하고
`{side}_joint_position_controller`만 활성화합니다.

| Controller | Input | Behavior |
|---|---|---|
| [`{side}_joint_position_controller`](#4-joint-position) | active joint 16개의 목표 각도 [rad] | SDK가 목표 각도로 이동하도록 actuator 위치를 제어합니다 |
| [`{side}_joint_impedance_controller`](#5-joint-impedance) | active joint 16개의 목표 각도 [rad] | SDK가 목표 각도와의 차이에 비례하는 actuator effort를 joint별 stiffness로 계산합니다 |
| [`{side}_actuator_position_controller`](#6-actuator-position) | actuator 16개의 목표 위치 [encoder count] | actuator 위치를 직접 지정합니다 |
| [`{side}_actuator_effort_controller`](#7-actuator-effort) | actuator 16개의 목표 effort [정격 전류의 0.1%] | actuator effort를 직접 지정합니다. 부호는 방향입니다 |

일반적인 joint 각도 제어에는 joint position controller를 사용합니다. finger가 외력에 밀리게 두거나 파지력을
조절할 때는 joint impedance controller를 사용합니다. joint 계열 controller는 목표를 finger별 도달 범위 안으로
보정하고, actuator 계열 controller는 보정하지 않습니다.

broadcaster가 발행하는 topic은 [1. Topics](08_state.md#1-topics)에 있습니다.

## 2. Switch controllers

제어 방식을 바꾸려면 현재 command controller를 비활성화하고 대상 controller를 활성화합니다.
로봇 핸드마다 하나만 활성화할 수 있습니다. broadcaster는 그대로 둡니다. user controller를 연결해 쓰고
있다면 user controller부터 비활성화합니다([6. Release the command controller](11_user_controllers.md#6-release-the-command-controller)).

현재 상태를 확인합니다.

```bash
ros2 control list_controllers
```

기본 launch에서는 `left_joint_position_controller`가 `active`이고 나머지 command controller 셋이 `inactive`입니다.
대상 controller가 목록에 없을 때만 `inactive` 상태로 load합니다. 다음은 actuator position을 선택하는 예입니다.
기본 launch에서는 이미 load되어 있으므로 이 명령을 건너뜁니다.

```bash
ros2 control load_controller --set-state inactive left_actuator_position_controller
```

joint position이 `active` 상태이고 actuator position이 `inactive` 상태이면 두 전환을 함께 요청합니다.
`--strict`를 사용해 요청한 전환 중 일부만 성공한 상태를 성공으로 처리하지 않도록 합니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_position_controller
```

다시 `ros2 control list_controllers`를 실행해 joint position이 `inactive`, actuator position이
`active`인지 확인합니다.

새 controller가 joint position·joint impedance·actuator position controller이면 첫 목표를 받기 전까지
전환한 순간의 자세를 유지합니다. homing 중이거나 `Running`이 아닐 때 전환했다면 `Running`이 되고 homing을
마친 뒤의 자세를 유지합니다. actuator effort controller는 자세를 유지하지 않습니다. 목표를 보내기 전까지 SDK가
마지막 command를 유지하므로, joint position에서 전환했다면 그 마지막 목표가, `Idle`에서 전환했다면 effort `0`이
계속 적용됩니다.

모든 command controller를 비활성화하면, 제어가 실행 중이고 homing을 마친 로봇 핸드는 `Idle`로 전환합니다.
`Idle`은 drive를 활성화한 채 effort `0`을 전송하므로 정지 service를 대신하지 않습니다. 비활성화와 활성화를
따로 요청하면 그 사이에도 `Idle`이 됩니다. 토크를 제거하려면
[3. Run and stop](06_hand_operation.md#3-run-and-stop)의 `~/stop` service를 호출하십시오.

## 3. Command message

활성화된 command controller의 `~/cmd` topic에 `sensor_msgs/JointState` message를 보냅니다. `~`는 controller
이름이므로 왼손 joint position controller의 입력 topic은 `/left_joint_position_controller/cmd`입니다.
controller마다 읽는 필드와 이름이 다릅니다.

| Topic | Field read | Names | Unit |
|---|---|---|---|
| `/{side}_joint_position_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_joint_impedance_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_actuator_position_controller/cmd` | `position` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | encoder count. `int32` 범위 |
| `/{side}_actuator_effort_controller/cmd` | `effort` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | 정격 전류의 0.1%. 부호가 방향이고 `1000`이 100% |

이름 16개와 배열 순서는 [4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)에 있습니다.
`~/cmd` 구독의 QoS는 [1. Topics](08_state.md#1-topics)에 있습니다.

user controller를 연결한 command controller(chained mode)는 `~/cmd` topic을 받지 않고 user controller의 입력을
사용합니다. 그 입력 topic은 user controller가 정합니다
([1. How a user controller connects](11_user_controllers.md#1-how-a-user-controller-connects)).

### 3.1 Names

`name` 필드를 위 이름과 대조하고 순서는 자유입니다. controller가 소유하지 않는 이름은 무시하므로 반대쪽 손의
이름이나 passive `joint4`가 섞여도 됩니다. `header` 필드는 읽지 않습니다. `name`을 비우면 값 16개를
[4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)의 순서로 받습니다.

다음 message는 warning과 함께 버려지고 controller는 `active` 상태로 남습니다.

- `name`이 읽는 필드와 길이가 다른 message
- 이름이 중복된 message
- `name`이 비었는데 값이 16개가 아닌 message

warning은 controller 종류로 시작합니다. joint position controller에서는 다음과 같고, actuator effort
controller에서는 `position` 자리가 `effort`입니다.

```text
JointPosition command dropped: name and position differ in length, or a name repeats
```

### 3.2 Partial messages

바꿀 이름만 담아 보낼 수 있습니다. 빠진 이름과 값이 NaN인 이름은 로봇 핸드가 적용 중인 같은 종류의 목표값을
유지합니다. joint position·joint impedance는 joint 목표를, actuator position은 actuator 위치 목표를,
actuator effort는 effort 목표를 이어받습니다.

| Input | Result |
|---|---|
| 16개 모두 유한한 값 | 새 목표를 적용합니다 |
| 일부 이름이 빠졌거나 NaN | 해당 축은 적용 중인 목표값을 유지합니다 |
| 위와 같고 해당 축에 이어받을 목표가 없음 | message 전체를 적용하지 않고 warning을 남깁니다 |
| 모두 NaN이거나 controller의 이름이 하나도 없음 | 새 목표를 적용하지 않고 마지막 command를 유지합니다 |
| Inf 포함 | warning을 남기고 해당 축을 NaN과 같이 처리합니다 |

이어받을 목표가 없을 때는 hardware node가 다음 warning을 남깁니다. Inf의 warning은
`JointPosition reference ignored: it has an Inf value`처럼 controller 종류로 시작합니다.

```text
command skipped: some axes have never been commanded
```

joint position·joint impedance·actuator position controller는 전환한 뒤 자세를 유지하므로, launch 직후와
전환 직후에는 일부 이름만 보내도 됩니다. actuator position controller는 그 뒤에도 항상 일부 이름만 보낼 수
있습니다. 다음 경우에는 첫 message에 16개 이름을 모두 담으십시오.

- actuator effort controller: 전환한 뒤, `~/run`으로 재개한 뒤, homing을 다시 마친 뒤.
  이 controller는 자세를 유지하지 않습니다.
- joint position·joint impedance controller: `~/run`으로 재개한 뒤, homing을 다시 마친 뒤.
  이때 로봇 핸드는 actuator 위치 목표로 자세를 유지합니다.

적용 중인 목표의 종류는 `hand_state`의 `command_state.controller_input_mode` 필드로 확인합니다.
joint 계열은 `1`·`2`, actuator position은 `3`, actuator effort는 `4`일 때 일부 이름만 보내도 됩니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state.controller_input_mode
```

mock은 전환한 뒤 자세를 유지하지 않으므로 launch 직후와 전환 직후의 첫 message에 16개 이름을 모두 담아야
합니다([1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)).

### 3.3 Limits

joint 목표는 finger별 도달 범위로 보정됩니다. actuator position 목표가 `int32` 범위를 벗어나면
command가 거부되고 `hand_diagnostics.nan_command_count` 필드가 증가합니다. effort 목표는 actuator별
`max_effort` 범위로 제한됩니다([8.1 Max effort](#81-max-effort)). 이 처리는 충돌 검사나 속도 제한을
제공하지 않습니다.

### 3.4 Command lifetime

새 목표를 한 번 적용하면 다음 목표를 받을 때까지 SDK가 마지막 command를 유지합니다.
같은 목표를 유지하기 위해 계속 publish할 필요는 없습니다.

> [!IMPORTANT]
> wrapper와 SDK에는 command의 수명 감시가 없습니다. publisher가 종료되거나 topic이 끊겨도
> 자동으로 정지하지 않습니다. 정지가 필요하면 `~/stop` service를 호출하십시오
> ([3. Run and stop](06_hand_operation.md#3-run-and-stop)).

정지·복구·homing 중에 보낸 command는 나중 실행을 위해 대기하지 않습니다. 제어를 재개하고 homing이
완료된 뒤 필요한 목표를 다시 보내십시오.

publish 성공만으로 command 적용 여부를 알 수 없습니다. 각 controller 절의 확인 명령으로 관측값을 보십시오.
`hand_state`의 필드와 목표 도달을 판단하는 방법은 [3. Hand state](08_state.md#3-hand-state)에 있습니다.

## 4. Joint position

joint position controller는 active joint 16개의 목표 각도를 받아, SDK가 그 각도로 이동하도록 actuator 위치를
제어합니다. 입력은 `/{side}_joint_position_controller/cmd` topic의 `position` 필드이고 단위는 rad입니다.
기본 launch가 활성화하는 controller이므로 전환 없이 보낼 수 있습니다.

### 4.1 Send a target

다음은 SDK 예제 `09_joint_position.cpp`의 grasp 자세를 왼손에 보내는 예입니다.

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

바꿀 축만 보낼 수도 있습니다. 다음은 index finger의 joint2만 0.90 rad로 바꾸는 예입니다. 16개 이름이 모두
필요한 경우는 [3.2 Partial messages](#32-partial-messages)에 있습니다.

```bash
ros2 topic pub --once \
  /left_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_index_joint2], position: [0.90]}"
```

목표 도달은 `hand_state`의 `joint_position` 필드로 확인합니다. 이 배열은 passive `joint4`를 포함한 21개라
command와 순서가 다릅니다([4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)).

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joint_position
```

도달 범위로 보정된 목표는 `command_state.controller_input` 필드에 command와 같은 순서로 있습니다.

### 4.2 Send with sliders

명령을 직접 입력하는 대신 슬라이더로 보낼 수 있습니다. 자세를 찾아보거나 각 joint의 움직이는
방향을 확인할 때 씁니다. mock과 로봇 핸드 모두 같은 방법을 사용합니다.

> [!WARNING]
> 슬라이더 창은 열리자마자 모든 joint `0`의 자세를 보내므로 로봇 핸드가 곧바로 그 자세로 이동합니다.
> homing 직후와 거의 같은 자세입니다. 다른 자세로 물체를 쥐고 있다면 놓은 뒤 실행하십시오.
> 로봇 핸드는 토크가 걸린 상태입니다. 슬라이더를 크게 움직이면 손가락이 그만큼 빠르게
> 움직입니다. 물체나 사람과 접촉할 수 있는 자리에서는 사용하지 마십시오.

launch를 실행한 terminal은 그대로 두고 새 terminal에서 실행하십시오. 왼손은 다음과 같습니다.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/left_joint_position_controller/cmd -r __node:=left_cmd_slider
```

오른손은 topic과 node 이름만 바꿉니다.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/right_joint_position_controller/cmd -r __node:=right_cmd_slider
```

창이 열리면 슬라이더를 움직입니다. 창은 실행 중인 동안 모든 슬라이더 값을 계속 보내므로, 같은 topic에 다른
목표를 보내면 곧 슬라이더 값으로 덮입니다.

양손을 함께 실행했다면 창 하나에 양손의 슬라이더가 모두 나타납니다. 슬라이더는 URDF에 있는
움직이는 joint를 전부 만들고, controller는 그중 자기 손의 이름만 적용하기 때문입니다. 반대쪽
이름은 무시되므로 두 손을 조작하려면 창을 두 개 실행하십시오. 한 손의 슬라이더만 보려면 launch에서 그 손만
실행합니다([3. Both hands](05_launch_and_configuration.md#3-both-hands)).

thumb과 각 finger의 `joint4`는 four-bar로 연결된 수동 joint입니다. controller가 받는 이름 16개에
들어 있지 않으므로 이 슬라이더를 움직여도 값이 적용되지 않습니다. 실제 각도는 SDK가 같은 finger의
`joint3`에서 계산하며, `joint3`을 움직이면 함께 변하는 것을 `joint_states`와 RViz에서 확인할 수 있습니다.

슬라이더 창을 닫아도 마지막 목표값은 유지됩니다. 정지는
[3. Run and stop](06_hand_operation.md#3-run-and-stop)의 `~/stop`으로 수행하십시오.

### 4.3 Filter and deadband

joint position 목표는 매 cycle 다음 세 단계를 거쳐 actuator position이 됩니다. 1·2단계는 hardware node
`/{side}_hand_control`의 parameter로 조정하며, 이름 앞에 `joint_position_controller.`가 붙습니다.

1. 직전에 통과한 목표에서 `deadband` 값 이내로 움직인 입력은 무시합니다.
2. 3차 low-pass filter가 적용됩니다. `cutoff_freq` 값보다 빠른 변화가 줄어듭니다.
3. inverse kinematics로 actuator position이 됩니다.

| Parameter | Type | Default | Description |
|---|---|---|---|
| `filter_enabled` | `bool` | `true` | `false`이면 1·2단계를 모두 생략합니다 |
| `cutoff_freq` | `double` | `10.0` | 차단 주파수 [Hz]. 유한하고 `0` 이상. `0`이면 2단계만 생략합니다 |
| `deadband` | `double` | `0.000873` | 무시할 변화량 [rad]. 유한하고 `0` 이상. 기본값은 0.05°이며 `0`이면 1단계만 생략합니다 |

`cutoff_freq` 값을 낮추면 목표 변화가 더 완만해지지만 응답 지연이 커집니다. 높이면 목표 변화가
더 빠르게 전달됩니다. filter는 속도 상한을 지정하는 기능이 아니므로 이동 속도를 제한하려면
상위 application에서 시간에 따른 목표값을 생성해야 합니다.

`deadband` parameter가 필요한 이유는 감속비가 크기 때문입니다. joint에서 미세한 변동이라도 actuator 축에서는
큰 반전이 되어 backlash 구간을 반복해서 통과합니다. 입력에 섞인 변동의 크기를 확인하며 조정하십시오.

다음은 차단 주파수를 20 Hz로 바꾸는 예입니다.

```bash
ros2 param set /left_hand_control joint_position_controller.cutoff_freq 20.0
```

변경한 값은 다음 제어 주기부터 적용됩니다. 값의 형식, 거부 이유, launch 때 적용할 초깃값은
[8.2 Change and keep settings](#82-change-and-keep-settings)에 있습니다.

## 5. Joint impedance

joint impedance controller는 joint 목표 각도와 현재 각도의 차이에 비례하는 actuator effort를 산출합니다.
finger가 외력에 밀리게 두거나 파지력을 조절할 때 사용합니다. 입력은 `/{side}_joint_impedance_controller/cmd`
topic의 `position` 필드이고 단위는 rad입니다. 산출한 effort는 actuator별 `max_effort`를 넘지 않습니다
([8.1 Max effort](#81-max-effort)).

### 5.1 Send a target

joint position controller에서 joint impedance controller로 전환합니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

`ros2 control list_controllers`에서 `left_joint_impedance_controller`가 `active`인지 확인합니다. 전환한 순간의
자세를 유지하다가 첫 목표를 받습니다. 다음은 [4.1 Send a target](#41-send-a-target)과 같은 자세를 보내는
예입니다.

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

현재 각도는 `hand_state`의 `joint_position` 필드로, 목표와의 차이로 산출한 effort는 `command_state` 필드로
확인합니다. `controller_output_type` 필드가 `2`이면 `controller_output` 필드가 actuator별 effort[정격 전류의
0.1%]입니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state
```

### 5.2 Stiffness and filter

joint impedance controller의 설정은 hardware node `/{side}_hand_control`의 parameter이고, 이름 앞에
`joint_impedance_controller.`가 붙습니다.

| Parameter | Type | Default | Description |
|---|---|---|---|
| `stiffness` | `double[]` | `0.8` × 16 | active joint별 stiffness. 길이 1 또는 16. 유한하고 `[0, 1]` 범위 |
| `filter_enabled` | `bool` | `true` | 목표에 low-pass filter를 적용합니다. `false`이면 filter를 생략합니다 |
| `cutoff_freq` | `double` | `10.0` | filter의 차단 주파수 [Hz]. 유한하고 `0` 이상. `0`이면 filter를 생략합니다 |

`stiffness` 값 `1`은 그 joint의 hard stiffness이고, damping은 SDK가 stiffness에 맞춰 정합니다. 길이 16인
배열은 `thumb_joint0`~`thumb_joint3`, `index_joint1`~`index_joint3`, `middle_joint1`~`middle_joint3`,
`ring_joint1`~`ring_joint3`, `baby_joint1`~`baby_joint3` 순서입니다.

다음은 index finger의 joint2만 `0.5`로 낮추는 예이고 값은 예시입니다.

```bash
ros2 param set /left_hand_control joint_impedance_controller.stiffness \
  "[0.8, 0.8, 0.8, 0.8,
    0.8, 0.5, 0.8,
    0.8, 0.8, 0.8,
    0.8, 0.8, 0.8,
    0.8, 0.8, 0.8]"
```

범위를 벗어난 값을 주면 `ros2 param set`이 다음 이유와 함께 실패합니다.

```text
joint_impedance_controller.stiffness must be finite and in [0, 1]
```

변경한 값은 다음 제어 주기부터 적용됩니다. 값의 형식과 launch 때 적용할 초깃값은
[8.2 Change and keep settings](#82-change-and-keep-settings)에 있습니다.

## 6. Actuator position

actuator position controller는 actuator 위치를 직접 지정합니다. 입력은
`/{side}_actuator_position_controller/cmd` topic의 `position` 필드이고 단위는 encoder count입니다.
`0`이 hard stop 위치이고 homing을 마친 직후 값은 `1000` 근처입니다. 이 controller에는 따로 설정이 없습니다.

> [!IMPORTANT]
> actuator position에는 도달 범위 보정이 적용되지 않습니다. 목표는 `hand_state`의 `actuator_position`
> 필드에서 읽은 현재 값 근처에서 시작하십시오.

[2. Switch controllers](#2-switch-controllers)의 예로 actuator position controller를 활성화한 뒤 현재 값을
읽습니다. 배열은 command와 같은 actuator 순서입니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuator_position
```

목표는 읽은 현재 값에 작은 차이를 더해 만듭니다. 다음 예의 `<cnt_0>`부터 `<cnt_15>`는 그렇게 만든 값입니다.
바꿀 actuator만 보내도 됩니다.

```bash
ros2 topic pub --once \
  /left_actuator_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_thumb_actuator0, left_thumb_actuator1, left_thumb_actuator2, left_thumb_actuator3,
           left_index_actuator1, left_index_actuator2, left_index_actuator3,
           left_middle_actuator1, left_middle_actuator2, left_middle_actuator3,
           left_ring_actuator1, left_ring_actuator2, left_ring_actuator3,
           left_baby_actuator1, left_baby_actuator2, left_baby_actuator3],
    position: [<cnt_0>, <cnt_1>, <cnt_2>, <cnt_3>,
               <cnt_4>, <cnt_5>, <cnt_6>,
               <cnt_7>, <cnt_8>, <cnt_9>,
               <cnt_10>, <cnt_11>, <cnt_12>,
               <cnt_13>, <cnt_14>, <cnt_15>]}"
```

목표 도달은 같은 `actuator_position` 필드로 확인합니다.

## 7. Actuator effort

actuator effort controller는 actuator effort를 직접 지정합니다. 입력은
`/{side}_actuator_effort_controller/cmd` topic의 `effort` 필드이고 단위는 정격 전류의 0.1%입니다. 부호가
방향이고 `1000`이 100%(400 mA)입니다. 값을 `position` 필드에 넣으면 `name`과 `effort`의 길이가 맞지 않아
message가 버려집니다.

> [!WARNING]
> actuator effort는 위치 제한 없이 토크를 계속 가할 수 있습니다. 물체와의 접촉·기구 제한을 확인하고
> 정지 수단을 준비한 상태에서 사용하십시오. publisher를 종료해도 마지막 effort는 유지됩니다.

joint position controller에서 actuator effort controller로 전환합니다. 전환한 뒤 첫 목표를 받기 전까지는
joint position의 마지막 목표가 계속 적용됩니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_effort_controller
```

전환한 뒤 첫 message에는 16개 이름을 모두 담으십시오. SDK가 절댓값을 actuator별 `max_effort` 값으로 제한한 뒤
전송합니다. 다음은 30%를 보내는 예입니다.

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

제한을 거쳐 전송된 effort는 `hand_state`의 `command_state.controller_output` 필드에, 측정 전류는
`actuator_current` 필드[mA]에 있습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuator_current
```

effort를 거두려면 position 계열 controller로 전환해 그 순간의 자세를 유지하거나, `~/stop`으로 토크를
제거합니다([3. Run and stop](06_hand_operation.md#3-run-and-stop)).

## 8. Settings

effort 상한과 filter·stiffness는 hardware node `/{side}_hand_control`의 ROS parameter로 바꿉니다.
로봇 핸드 연결에서 제공하며 mock에는 없습니다. 자기 로봇의 URDF에서 매크로의 `name`을 바꿨다면 node 이름도
그 값입니다([2. Add the hand to the URDF](10_add_to_your_robot.md#2-add-the-hand-to-the-urdf)).

| Parameter | Applies to | Section |
|---|---|---|
| `max_effort` | 네 command controller 모두 | [8.1 Max effort](#81-max-effort) |
| `joint_position_controller.filter_enabled`·`cutoff_freq`·`deadband` | joint position | [4.3 Filter and deadband](#43-filter-and-deadband) |
| `joint_impedance_controller.stiffness`·`filter_enabled`·`cutoff_freq` | joint impedance | [5.2 Stiffness and filter](#52-stiffness-and-filter) |

선언된 parameter와 현재 값은 다음으로 읽습니다.

```bash
ros2 param list /left_hand_control
ros2 param get /left_hand_control max_effort
```

### 8.1 Max effort

`max_effort` 값은 actuator로 전송되는 effort의 상한입니다. 네 command controller 모두에 적용되며,
position 계열 controller에서도 drive가 actuator effort를 이 값으로 제한합니다.

| Parameter | Type | Default | Valid |
|---|---|---|---|
| `max_effort` | `double[]` | `1000.0` × 16 | 길이 1 또는 16. 유한하고 `[0, 2000]` 범위 |

단위는 정격 전류의 0.1%이고 정격 전류는 모든 모터가 400 mA이므로 `1000`(100%)이 400 mA입니다. 범위를 벗어난
값을 주면 `ros2 param set`이 `max_effort must be finite and in [0, 2000]` 이유와 함께 실패합니다.

다음은 actuator 전체에 같은 값을 주는 예입니다.

```bash
ros2 param set /left_hand_control max_effort "[800.0]"
```

다음은 actuator마다 다르게 주는 예이고 값은 예시입니다. 순서는 command의 actuator 순서와 같습니다.

```bash
ros2 param set /left_hand_control max_effort \
  "[1000.0, 1000.0, 1000.0, 1000.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0]"
```

적용 중인 값은 `ros2 param get /left_hand_control max_effort`로 확인합니다. SDK에 적용된 값과 바뀐 시각은
[8.3 Settings in effect](#83-settings-in-effect)의 `controller_config` topic에 있습니다.

### 8.2 Change and keep settings

`ros2 param set`으로 변경한 값은 다음 제어 주기부터 적용됩니다. 정지 중에도 바꿀 수 있고 `~/reconnect`
뒤에도 유지됩니다.

배열 parameter는 길이 1이면 16개 항목에 같은 값을, 길이 16이면 항목마다 다른 값을 적용합니다. 항목은
`max_effort`에서 actuator, `joint_impedance_controller.stiffness`에서 active joint입니다. 다른 길이거나 값이
유효하지 않으면 `ros2 param set`이 `Setting parameter failed:` 뒤에 거부 이유를 출력하고 어느 값도 바뀌지
않습니다.

```text
max_effort must have 1 or 16 values
max_effort must be finite and in [0, 2000]
joint_impedance_controller.stiffness must have 1 or 16 values
joint_impedance_controller.stiffness must be finite and in [0, 1]
joint_position_controller.cutoff_freq must be finite and >= 0
```

`joint_position_controller.deadband`와 `joint_impedance_controller.cutoff_freq`도 마지막 줄과 같은 형식입니다.
`ros2 param set`으로 쓸 때는 값에 소수점을 붙여야 `double`로 해석됩니다. `[1000]`과 `20`은 integer라
`Wrong parameter type` 이유로 거부됩니다.

실행 중 변경한 값은 launch를 다시 실행하면 초기화됩니다. 시작할 때 적용할 값은 `ros2_control_node`에 전달하는
controller 설정 YAML에 hardware node 이름의 블록으로 저장합니다. 이름은 매크로의 `name` 값과 같아야 합니다.
다음은 `left_hand_control`의 effort 상한과 두 controller 설정을 기본값으로 지정하는 예입니다.
YAML에서 생략한 parameter는 각 절의 표에 있는 기본값을 사용합니다.

```yaml
left_hand_control:
  ros__parameters:
    max_effort: [1000.0]                # 1개면 actuator 16개에 공통
    joint_position_controller:
      filter_enabled: true
      cutoff_freq: 10.0                 # Hz
      deadband: 0.000873                # rad
    joint_impedance_controller:
      stiffness: [0.8]                  # 1개면 active joint 16개에 공통
      filter_enabled: true
      cutoff_freq: 10.0                 # Hz
```

YAML의 값도 `ros2 param set`과 같은 규칙으로 검사합니다. 형식이 다르거나(`1000.0` 대신 `1000`) 범위를 벗어난
값이 있으면 hardware node가 `cannot configure hand:`로 시작하는 오류를 남기고 로봇 핸드에 연결하지 않습니다.

기본 launch는 [aidin_hand2_bringup/config/controllers.yaml](../../aidin_hand2_bringup/config/controllers.yaml)을
읽습니다. 이 파일에는 양손의 초기 설정이 이미 있으므로 해당 블록의 값을 수정합니다.
설치된 파일에 변경이 반영되도록 [3. Build the wrapper](03_installation.md#3-build-the-wrapper)의 명령으로
package를 다시 빌드한 뒤 launch를 다시 실행하십시오. 사용자 로봇에서는 이 블록을 자신의 controller YAML에
추가합니다([3. Controller configuration](10_add_to_your_robot.md#3-controller-configuration)).

### 8.3 Settings in effect

SDK에 적용된 max effort와 controller 설정은 `ControllerConfigBroadcaster`가 발행하는
`aidin_hand2_msgs/ControllerConfig` message로 확인합니다. activate 때와 값이 바뀔 때만 발행하지만 나중에
구독을 시작해도 마지막 값을 받습니다([1. Topics](08_state.md#1-topics)).

```bash
ros2 topic echo /left_controller_config_broadcaster/controller_config --once
```

`header.stamp` 필드는 변경을 발견한 cycle의 시각입니다. 필드 이름은 hardware node의 parameter 이름과 같습니다.

| Field | Type | Description |
|---|---|---|
| `hand_side` | `string` | `left` 또는 `right` |
| `max_effort` | `float64[16]` | actuator별 effort 상한. 정격 전류의 0.1% 단위이고 actuator 순서 |
| `joint_position_controller` | [JointPositionControllerConfig](../../aidin_hand2_msgs/msg/JointPositionControllerConfig.msg) | `filter_enabled`·`cutoff_freq`[Hz]·`deadband`[rad] 필드 |
| `joint_impedance_controller` | [JointImpedanceControllerConfig](../../aidin_hand2_msgs/msg/JointImpedanceControllerConfig.msg) | active joint 순서의 `stiffness`(0~1)와 `filter_enabled`·`cutoff_freq`[Hz] 필드 |
