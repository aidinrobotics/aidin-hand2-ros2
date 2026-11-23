[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# State

로봇 핸드의 상태를 읽는 node를 작성할 때 필요한 내용을 설명합니다. 어느 topic의 어느 필드를 읽는지,
단위와 배열 순서, 보낸 목표에 도달했는지 확인하는 방법, tactile 센서와 bias service를 다룹니다.
launch는 [First run](04_first_run.md)이나 [Launch and configuration](05_launch_and_configuration.md)으로
먼저 실행하십시오. controller·broadcaster 같은 용어는 [Terms](../../README.ko.md#terms)에 있습니다.

아래 예제는 왼손과 기본 node 이름을 사용합니다. `{side}`는 `left` 또는 `right`입니다.
launch는 계속 실행하고, 명령은 ROS와 workspace 환경을 적용한 다른 터미널에서 실행합니다.

## Contents

&nbsp;&nbsp;[**1. Topics**](#1-topics)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 QoS](#11-qos)<br>
&nbsp;&nbsp;[**2. Joint states**](#2-joint-states)<br>
&nbsp;&nbsp;[**3. Hand state**](#3-hand-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Fields](#31-fields)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Command state](#32-command-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 Check the result](#33-check-the-result)<br>
&nbsp;&nbsp;[**4. Joint and actuator order**](#4-joint-and-actuator-order)<br>
&nbsp;&nbsp;[**5. Tactile sensors**](#5-tactile-sensors)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Tactile values](#51-tactile-values)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 Set and reset the bias](#52-set-and-reset-the-bias)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 Read the bias](#53-read-the-bias)

## 1. Topics

topic 이름은 controller 이름 아래에 있습니다. 표준 `joint_state_broadcaster`는 전체 로봇에 하나만 두고,
나머지 broadcaster는 로봇 핸드마다 둡니다. `~/cmd` topic은 command controller가 구독하고 user node가
발행합니다.

| Topic | Type | Publisher | Contents | Rate | QoS |
|---|---|---|---|---|---|
| `/joint_states` | `sensor_msgs/JointState` | `joint_state_broadcaster` | 로봇 전체 joint의 각도·속도·effort. [2. Joint states](#2-joint-states) | 100 Hz | system default |
| `/{side}_hand_state_broadcaster/hand_state` | `aidin_hand2_msgs/HandState` | `HandStateBroadcaster` | joint·actuator·tactile 관측값과 적용된 command. [3. Hand state](#3-hand-state) | 100 Hz | system default |
| `/{side}_diagnostics_broadcaster/hand_diagnostics` | `aidin_hand2_msgs/HandDiagnostics` | `DiagnosticsBroadcaster` | lifecycle과 `Faulted` 원인, homing, actuator fault, 제어·통신 루프 통계. [6.1 Read the diagnostics](06_hand_operation.md#61-read-the-diagnostics) | 20 Hz | system default |
| `/{side}_controller_config_broadcaster/controller_config` | `aidin_hand2_msgs/ControllerConfig` | `ControllerConfigBroadcaster` | SDK에 적용된 max effort와 controller 설정. [8.3 Settings in effect](07_commands.md#83-settings-in-effect) | activate 때와 값이 바뀔 때 | reliable · transient_local · depth 1 |
| `/{side}_joint_position_controller/cmd` | `sensor_msgs/JointState` | user node | joint position 목표. [4. Joint position](07_commands.md#4-joint-position) | — | system default |
| `/{side}_joint_impedance_controller/cmd` | `sensor_msgs/JointState` | user node | joint impedance 목표. [5. Joint impedance](07_commands.md#5-joint-impedance) | — | system default |
| `/{side}_actuator_position_controller/cmd` | `sensor_msgs/JointState` | user node | actuator position 목표. [6. Actuator position](07_commands.md#6-actuator-position) | — | system default |
| `/{side}_actuator_effort_controller/cmd` | `sensor_msgs/JointState` | user node | actuator effort 목표. [7. Actuator effort](07_commands.md#7-actuator-effort) | — | system default |

발행 주기는 `aidin_hand2_bringup` package의 `controllers.yaml`이 broadcaster마다 지정한 `update_rate` 값이고,
자기 `controllers.yaml`에서 바꿀 수 있습니다. 파일 구성은
[4. Controller configuration](05_launch_and_configuration.md#4-controller-configuration)에 있습니다.
`controller_config` topic은 broadcaster가 activate될 때 한 번 발행하고, 그 뒤에는 값이 바뀔 때만 발행합니다.

서로 다른 상태 topic은 같은 시점의 측정이라고 가정하지 마십시오. `/joint_states`의 `header.stamp`는
controller_manager의 update 시각이고, `hand_state`의 `header.stamp`는 SDK가 state를 관측한 시각입니다.

mock에서는 이 표의 topic 중 `/joint_states`와 `~/cmd`만 있습니다. mock이 제공하지 않는 기능은
[1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)에 있습니다.

### 1.1 QoS

command controller 4종의 `~/cmd` 구독과 `HandStateBroadcaster`·`DiagnosticsBroadcaster`의 발행은
`rclcpp::SystemDefaultsQoS()`를 사용합니다.
[user controller skeleton](11_user_controllers.md#2-provided-skeletons)의 `~/cmd` 구독도 같습니다. 이 설정은 history·depth·reliability 등을 RMW 기본값에 맡기므로 실행 환경에서
실제 값을 확인합니다. `/joint_states` topic은 별도로 설치된 `joint_state_broadcaster`가 발행하며, Humble의
`joint_state_broadcaster`도 `rclcpp::SystemDefaultsQoS()`를 사용합니다.

```bash
ros2 topic info /left_joint_position_controller/cmd --verbose
ros2 topic info /left_hand_state_broadcaster/hand_state --verbose
```

publisher와 subscriber의 QoS가 호환되어야 message가 전달됩니다. 예를 들어 `best_effort` publisher는
`reliable` subscriber와 연결되지 않습니다. 정책과 호환 조건은
[ROS 2 Humble QoS 문서](https://github.com/ros2/ros2_documentation/blob/humble/source/Concepts/Intermediate/About-Quality-of-Service-Settings.rst)에 있습니다.

`controller_config` topic은 reliable·transient_local·depth 1로 발행하므로 publisher가 마지막 값을 보관합니다.
자기 node에서 구독을 시작할 때 그 값을 받으려면 `rclcpp::QoS(1).reliable().transient_local()`처럼 구독 QoS의
durability를 `transient_local`로 지정하십시오. `volatile`로 구독하면 연결은 되지만 구독한 뒤에 바뀐 값만
받습니다. `ros2 topic echo`는 publisher의 durability에 맞춰 구독하므로 바로 마지막 값을 출력합니다.

QoS는 전달 정책이며, 제어 주기의 실행 시간과 jitter를 보장하지 않습니다.
실시간 실행의 조건은 [ROS 2 real-time programming](https://github.com/ros2/ros2_documentation/blob/humble/source/Tutorials/Demos/Real-Time-Programming.rst)을 참고하십시오.
현재 wrapper에는 command timeout에 따른 자동 정지가 없습니다. QoS의 deadline·lifespan을 설정하더라도
이미 적용한 마지막 목표를 자동으로 해제하지 않습니다. command의 수명은
[3. Command message](07_commands.md#3-command-message)에 있습니다.

## 2. Joint states

`/joint_states` topic은 표준 `joint_state_broadcaster`가 발행하는 `sensor_msgs/JointState` message입니다. `name`
필드에 로봇의 모든 joint가 있고, 로봇 핸드의 joint는 손마다 passive `joint4`를 포함해 21개입니다. 이름은
`left_thumb_joint0`처럼 [4. Joint and actuator order](#4-joint-and-actuator-order)의 joint 이름 앞에 `{side}_`가
붙습니다. `position` 필드는 각도[rad], `velocity` 필드는 각속도[rad/s], `effort` 필드는 joint 토크[N·m]입니다.

배열 위치는 `name`으로 확인하십시오. 다른 로봇의 joint가 함께 포함될 수 있고, 순서는 `joint_state_broadcaster`가
정하므로 [4. Joint and actuator order](#4-joint-and-actuator-order)의 순서와 같다고 보장되지 않습니다. `name`과
`position`·`velocity`·`effort`의 같은 index를 대응시켜 읽습니다.

고정된 순서의 배열이 필요하면 `hand_state` topic을 읽으십시오. `hand_state`는 로봇 핸드 하나의 값만 담고,
joint 필드가 [4. Joint and actuator order](#4-joint-and-actuator-order)의 순서를 따릅니다. 로봇 핸드에서만
발행합니다.

effort는 모터 전류로 추정한 값입니다. 전달 손실과 마찰을 반영하지 않으므로 실제 joint 토크와 다를 수
있습니다. 각 finger의 `joint4`는 effort가 없어 `effort` 필드의 해당 위치가 NaN입니다. mock은 velocity를
각도 변화로 계산하고 active joint의 effort를 `0`으로 발행하며, `joint4`의 effort는 mock에서도 NaN입니다.

발행되는 message를 한 번 읽습니다.

```bash
ros2 topic echo /joint_states --once
```

기본 `controllers.yaml`은 `joint_state_broadcaster`의 `publish_dynamic_joint_states`를 `false`로 두므로
`/dynamic_joint_states` topic은 발행하지 않습니다.

## 3. Hand state

`hand_state` topic의 `aidin_hand2_msgs/HandState` message는 로봇 핸드 하나의 관측을 한 message에 모은 것이며
`HandStateBroadcaster`가 발행합니다. joint 값은 고정 순서로 담고, actuator 값, tactile 값, 같은 cycle에
적용된 command도 담습니다. 로봇 핸드에서만 발행합니다.

joint·actuator·tactile 관측을 한 번 읽습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once
```

### 3.1 Fields

정의 파일은 [HandState.msg](../../aidin_hand2_msgs/msg/HandState.msg)입니다.

| Field | Type | Unit | Description |
|---|---|---|---|
| `header.stamp` | `builtin_interfaces/Time` | — | SDK가 state를 관측한 시각(`CLOCK_REALTIME`). 발행 시각이 아닙니다 |
| `hand_side` | `string` | — | `left` 또는 `right` |
| `joint_position` | `float64[21]` | rad | forward kinematics 결과. passive `joint4` 포함 |
| `joint_velocity` | `float64[21]` | rad/s | joint 각속도. passive `joint4` 포함 |
| `joint_effort` | `float64[21]` | N·m | 모터 전류로 추정한 joint 토크. 전달 손실과 마찰을 반영하지 않습니다. passive `joint4`는 NaN |
| `actuator_position` | `int32[16]` | encoder count | drive가 보고한 위치 |
| `actuator_velocity` | `int32[16]` | rpm | drive가 보고한 속도 |
| `actuator_current` | `int16[16]` | mA | drive가 보고한 전류 |
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[17]` | raw value | finger별 taxel. [5.1 Tactile values](#51-tactile-values) |
| `tactile_palm1_upper` · `tactile_palm1_lower` | `int32[20]` | raw value | palm1 taxel |
| `tactile_palm2` | `int32[18]` | raw value | palm2 taxel |
| `command_state` | `CommandState` | — | 같은 cycle에 적용된 command. [3.2 Command state](#32-command-state) |

joint 필드의 21개 순서와 actuator 필드의 16개 순서는
[4. Joint and actuator order](#4-joint-and-actuator-order)에 있습니다.

`header.stamp` 필드는 SDK가 아직 state를 채우지 않아 `0`일 때만 broadcaster의 update 시각으로
대체됩니다. `lifecycle` 값이 `Faulted`이면 `header.stamp`가 멈추고, broadcaster는 마지막 관측값을 같은 주기로
반복할 수 있습니다. lifecycle·homing 상태와 fault는 `hand_diagnostics` topic에 있고, 상태가 갱신되는지
판단하는 방법은 [6.1 Read the diagnostics](06_hand_operation.md#61-read-the-diagnostics)에 있습니다.

### 3.2 Command state

`CommandState` message는 한 cycle의 command 처리 과정을 담은 `HandState` message의 `command_state` 필드입니다.
`controller_input` 필드의 뜻은 `controller_input_mode` 필드가, `controller_output` 필드의 뜻은
`controller_output_type` 필드가 정합니다. 정의 파일은
[CommandState.msg](../../aidin_hand2_msgs/msg/CommandState.msg)입니다.

| Field | Type | Description |
|---|---|---|
| `controller_input_mode` | `uint8` | 적용 중인 command의 종류. `0` idle, `1` joint position, `2` joint impedance, `3` actuator position, `4` actuator effort |
| `controller_input` | `float64[16]` | controller가 받은 목표. `1`·`2`이면 도달 범위 투영 후의 active joint 목표[rad], `3`이면 actuator 목표 위치[encoder count], `4`이면 actuator 목표 effort[정격 전류의 0.1%]. `0`이면 모두 NaN |
| `controller_output_type` | `uint8` | SDK 변환 결과의 종류. `0` none, `1` actuator position, `2` actuator effort |
| `controller_output` | `float64[16]` | drive로 보낸 actuator별 setpoint. `1`이면 위치[encoder count], `2`이면 effort[정격 전류의 0.1%]. `0`이면 모두 NaN |
| `selected_source` | `uint8` | 이번 cycle에 전송 대상으로 선택된 출처. `0` none, `1` controller, `2` quick stop, `3` homing |

`selected_source` 필드가 `1`이면 SDK가 controller 출력을 선택한 상태입니다. 마지막 command를 유지하는
동안에도 같은 값이므로 새 message의 수신 확인으로 사용하지 않습니다. `controller_output` 필드는 drive로
보낸 값이며, drive가 그 값을 적용했다는 뜻은 아닙니다. joint 목표의 echo는 SDK가 도달 범위로 보정한 뒤의
값입니다.

> [!IMPORTANT]
> NaN을 `0`으로 바꾸어 기록하면 "해당 없음"과 실제 목표 `0`을 구분할 수 없습니다. 기록할 때는 세 enum
> 필드를 validity mask로 함께 남기십시오.

### 3.3 Check the result

목표 도달 여부는 `joint_position` 또는 `actuator_position` 관측값으로 확인합니다. `command_state` 필드는
새 message 수신 확인 응답이 아니며, 마지막 command를 유지하는 동안에도 같은 값일 수 있습니다.

command는 `lifecycle`이 `Running`이고 `homing_state`가 `Succeeded`이며 대상 controller가 `active`일 때만
적용됩니다. 이 조건을 확인하는 방법은 [1.2 When commands apply](06_hand_operation.md#12-when-commands-apply)에
있습니다.

적용 중인 command를 읽습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state
```

`selected_source`가 `1`이고 `controller_input_mode`가 보낸 controller의 종류인지 확인합니다. joint position
controller로 보냈다면 `controller_input_mode`는 `1`입니다. `selected_source`가 `0`이면 제어 중이 아니고
(`Connected`·`Faulted`), `2`이면 `Stopped` 상태의 quick stop, `3`이면 homing이므로 controller의 command가
전송되지 않습니다. `controller_input`은 SDK가 받은 목표이고, joint 목표는 도달 범위로 보정되어 보낸 값과
다를 수 있습니다. 관측값은 이 값과 비교하십시오.

관측값을 읽습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joint_position
```

joint 계열 controller는 `joint_position`, actuator position controller는 `actuator_position`을 봅니다.
`controller_input`은 active joint 16개 순서이고 `joint_position`은 21개 순서이므로
[4. Joint and actuator order](#4-joint-and-actuator-order)의 표로 index를 맞춥니다. controller별로 볼 필드는
[4. Joint position](07_commands.md#4-joint-position)부터 [7. Actuator effort](07_commands.md#7-actuator-effort)까지
각 절에 있습니다.

## 4. Joint and actuator order

command와 actuator 관측 배열의 길이는 16입니다. thumb 4개 뒤에 index, middle, ring, baby가
3개씩 이어집니다. 다음 표의 index는 배열 위치입니다. topic의 `name` 필드에서는 이름 앞에 `{side}_`가 붙습니다.

| Array index | Active joint | Actuator |
|---|---|---|
| 0~3 | `thumb_joint0`~`thumb_joint3` | `thumb_actuator0`~`thumb_actuator3` |
| 4~6 | `index_joint1`~`index_joint3` | `index_actuator1`~`index_actuator3` |
| 7~9 | `middle_joint1`~`middle_joint3` | `middle_actuator1`~`middle_actuator3` |
| 10~12 | `ring_joint1`~`ring_joint3` | `ring_actuator1`~`ring_actuator3` |
| 13~15 | `baby_joint1`~`baby_joint3` | `baby_actuator1`~`baby_actuator3` |

같은 index의 joint와 actuator가 물리적으로 일대일 대응하는 것은 아닙니다.
SDK가 kinematics로 두 공간 사이의 값을 변환합니다.

길이 16인 배열은 다음 필드입니다.

- active joint 순서: `CommandState`의 `controller_input`(`controller_input_mode`가 `1`·`2`일 때),
  `ControllerConfig`의 `joint_impedance_controller.stiffness`,
  joint 계열 controller에 `name`을 비워 보낸 `~/cmd` message
- actuator 순서: `HandState`의 `actuator_position`·`actuator_velocity`·`actuator_current`,
  `CommandState`의 `controller_input`(`3`·`4`일 때)·`controller_output`,
  `HandDiagnostics`의 `actuator_enabled`·`actuator_fault_name`, `ControllerConfig`의 `max_effort`,
  actuator 계열 controller에 `name`을 비워 보낸 `~/cmd` message

`HandState`의 `joint_position`·`joint_velocity`·`joint_effort` 필드는 passive `joint4`를 포함하므로 길이가 21입니다.
순서는 다음과 같습니다. passive joint는 command 배열에 넣지 않습니다. `Active joint index` 열은 같은 joint의
길이 16 배열 위치이며, `controller_input`과 `joint_position`을 비교할 때 씁니다.

| Array index | Joint | Active joint index |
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

`/joint_states` topic에는 이 고정 순서를 적용하지 않습니다. 읽는 방법은 [2. Joint states](#2-joint-states)에
있습니다.

## 5. Tactile sensors

로봇 핸드에서만 사용합니다. tactile 값은 `hand_state` topic으로 읽고, bias는 hardware node의 service 세 개로
다룹니다. 기본 launch의 service 경로는 `/{side}_hand_control/set_tactile_bias`처럼 구성됩니다. 통합할 때
매크로의 `name`을 바꾸면 `/<name>/set_tactile_bias`처럼 경로도 바뀝니다. mock은 tactile 값과 이 service를
제공하지 않습니다.

| Service | Type | Lifecycle | Success message |
|---|---|---|---|
| `~/set_tactile_bias` | `std_srvs/srv/Trigger` | `Connected` · `Running` · `Stopped` | `tactile bias set, current tactile values read as zero` |
| `~/reset_tactile_bias` | `std_srvs/srv/Trigger` | `Connected` · `Running` · `Stopped` | `tactile bias reset, tactile values are raw again` |
| `~/get_tactile_bias` | `aidin_hand2_msgs/srv/GetTactileBias` | 모든 state | `tactile bias read` |

세 service는 요청 인자가 없고, lifecycle을 바꾸지 않으며 토크가 필요하지 않습니다. `Lifecycle` 열은
`hand_diagnostics.lifecycle` 값입니다. 표에 없는 state에서 호출하면 `success` 필드가 `false`이고 `message` 필드에
SDK 예외 문구가 들어갑니다. `~/set_tactile_bias`는 `lifecycle` 값이 맞아도 로봇 핸드에서 state를 받지 못하는
동안에는 실패하고 bias를 바꾸지 않습니다. 이때 문구는
`[left] [E402] cannot set tactile bias: CAN communication failed`입니다. 번호별 원인과 조치는 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md)에 있습니다.

### 5.1 Tactile values

tactile 값은 `hand_state` topic의 다음 필드에 있습니다.

| Field | Type | Taxels |
|---|---|---|
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[17]` | finger마다 17개 |
| `tactile_palm1_upper` · `tactile_palm1_lower` | `int32[20]` | palm1의 위·아래 영역마다 20개 |
| `tactile_palm2` | `int32[18]` | palm2 18개 |

tactile 값은 센서가 전송한 raw value라 단위도 정규화도 없습니다. 접촉 판정 임계값은 SDK가
기준을 제시하지 않으므로, 접촉이 없는 상태의 값과의 차이를 보십시오. `~/set_tactile_bias` service로 bias를
설정하면 tactile 필드가 bias와의 차이를 담으며 음수일 수 있습니다.

finger 하나의 값을 읽습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

### 5.2 Set and reset the bias

아무것도 로봇 핸드에 닿지 않은 상태에서 `~/set_tactile_bias` service를 호출하면 그 시점의 값을 bias로 잡고,
이후 tactile 필드는 bias와의 차이를 담습니다.

```bash
ros2 service call /left_hand_control/set_tactile_bias std_srvs/srv/Trigger
```

응답의 `success` 필드가 `True`이면 SDK가 요청을 받아들인 것이며, 바로 다음 cycle부터 적용됩니다. 이후
tactile 필드는 접촉이 없으면 `0` 근처에 머물고, 차이는 음수일 수 있습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

raw value로 되돌리려면 `~/reset_tactile_bias` service를 호출합니다.

```bash
ros2 service call /left_hand_control/reset_tactile_bias std_srvs/srv/Trigger
```

bias는 `~/reset_tactile_bias`를 호출할 때까지 유지되며 `~/stop`과 `~/reconnect` 뒤에도 남습니다.
launch를 다시 시작하면 bias가 없는 상태로 시작합니다.

### 5.3 Read the bias

지금 적용된 bias 값은 `~/get_tactile_bias` service로 읽습니다. `lifecycle` 값과 관계없이 호출할 수 있습니다.

```bash
ros2 service call /left_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias
```

응답의 tactile 배열은 `~/set_tactile_bias`가 `0`으로 잡은 값이고, bias가 설정되지 않았거나
`~/reset_tactile_bias`를 호출한 뒤에는 모두 `0`입니다. 정의 파일은
[GetTactileBias.srv](../../aidin_hand2_msgs/srv/GetTactileBias.srv)입니다.

| Field | Type | Description |
|---|---|---|
| `success` | `bool` | 읽기 성공 여부 |
| `message` | `string` | 성공하면 `tactile bias read`, 실패하면 SDK 예외 문구 |
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[17]` | finger별 taxel의 bias |
| `tactile_palm1_upper` · `tactile_palm1_lower` | `int32[20]` | palm1 taxel의 bias |
| `tactile_palm2` | `int32[18]` | palm2 taxel의 bias |

tactile 배열의 길이와 순서는 [5.1 Tactile values](#51-tactile-values)의 `hand_state` 필드와 같습니다.
기록한 bag을 나중에 해석해야 하면 bias를 설정한 시각과 이 응답을 application에서 함께 남기십시오.
