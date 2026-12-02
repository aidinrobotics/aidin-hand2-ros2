[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 상태 정보

로봇 핸드의 상태를 읽는 node를 작성할 때 필요한 내용을 설명합니다. 어느 topic의 어느 필드를 읽는지와 단위,
SDK에 적용된 설정을 다룹니다. tactile 값과 bias는 [11. Tactile 센서](11_tactile_sensors.md)에, `lifecycle` 필드와 fault는
[8. 동작 상태 제어](08_hand_operation.md)에 있습니다.
먼저 [6. 첫 실행](06_first_run.md)을 마치십시오. controller·broadcaster 같은 용어는 [용어](../../README.ko.md#용어)에 있습니다.

이 문서는 [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)·[`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.ko.md)·[`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)
package를 다룹니다. 예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. Topic**](#1-topic)<br>
&nbsp;&nbsp;[**2. Joint state**](#2-joint-state)<br>
&nbsp;&nbsp;[**3. Hand state**](#3-hand-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Command state](#31-command-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1.1 제어 주체](#311-제어-주체selected_source)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1.2 명령 입력과 controller 출력](#312-명령-입력과-controller-출력controller_inputcontroller_output)<br>
&nbsp;&nbsp;[**4. 적용된 설정**](#4-적용된-설정)

> [!IMPORTANT]
> 이 문서의 예제는 왼손을 다음 명령어로 실행해 둔 상태를 기준으로 합니다. `ros2 launch`는 이 터미널에서 계속 실행하고,
> 나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Topic

topic 이름은 발행하는 broadcaster의 이름 아래에 있습니다. 표준 `joint_state_broadcaster`는 전체 로봇에 하나만 두고,
나머지 broadcaster는 로봇 핸드마다 둡니다.

| Topic | 타입 | Publisher | 내용 | 주기 |
|---|---|---|---|---|
| `/joint_states` | [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) | `joint_state_broadcaster` | 로봇 전체 joint의 각도·속도·effort. [10.2 Joint state](#2-joint-state) | 100 Hz |
| `/{side}_hand_state_broadcaster/hand_state` | [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) | `aidin_hand2_controllers/HandStateBroadcaster` | joint·actuator·tactile 관측값과 SDK가 받은 명령. [10.3 Hand state](#3-hand-state) | 100 Hz |
| `/{side}_diagnostics_broadcaster/hand_diagnostics` | [`aidin_hand2_msgs/HandDiagnostics`](../../aidin_hand2_msgs/msg/HandDiagnostics.msg) | `aidin_hand2_controllers/DiagnosticsBroadcaster` | 로봇 핸드의 `lifecycle`·homing·fault. 필드와 읽는 법은 [8.3 Diagnostics](08_hand_operation.md#3-diagnostics) | 20 Hz |
| `/{side}_controller_config_broadcaster/controller_config` | [`aidin_hand2_msgs/ControllerConfig`](../../aidin_hand2_msgs/msg/ControllerConfig.msg) | `aidin_hand2_controllers/ControllerConfigBroadcaster` | SDK에 적용된 effort 상한과 controller 설정. [10.4 적용된 설정](#4-적용된-설정) | 1 Hz, 값이 바뀌면 바로 |

- `controller_config` 외 topic의 발행 주기는 controller 설정 파일의 `update_rate` 값입니다([7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)).

## 2. Joint state

`/joint_states` topic은 표준 `joint_state_broadcaster`가 발행하는 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message입니다.

```bash
ros2 topic echo /joint_states --once
```

| 필드 | 타입 | 값 |
|---|---|---|
| `name` | `string[]` | joint 이름. 로봇 핸드는 손마다 passive `joint4`를 포함해 21개이고, `left_thumb_joint0`처럼 앞에 `{side}_`가 붙습니다 |
| `position` | `float64[]` | 각도 [rad] |
| `velocity` | `float64[]` | 각속도 [rad/s] |
| `effort` | `float64[]` | joint 토크 [N·m] |

- 배열 순서는 `joint_state_broadcaster`가 정하고, 다른 로봇의 joint도 함께 들어 있을 수 있습니다. 값은 `name`과
  같은 인덱스에서 읽습니다.

> [!IMPORTANT]
> `effort` 필드는 actuator 전류에서 모터 토크 상수를 고려하여 추정한 값입니다. 구동부의 손실과 마찰은 반영하지
> 않으며, `joint4`는 NaN입니다.

## 3. Hand state

`hand_state` topic의 [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) message는
로봇 핸드 하나의 관측을 한 message에 모은 것이며 `HandStateBroadcaster`가 발행합니다. joint 값은 고정 순서로
담고, actuator 값, tactile 값, SDK가 받은 명령도 담습니다.

joint·actuator·tactile 관측을 한 번 읽습니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once
```

| 필드 | 타입 | 단위 | 설명 |
|---|---|---|---|
| `header.stamp` | [`builtin_interfaces/Time`](https://docs.ros.org/en/humble/p/builtin_interfaces/msg/Time.html) | s, ns | SDK가 state를 관측한 시각 |
| `hand_side` | `string` | 없음 | `left` 또는 `right` |
| `joint_position` | `float64[21]` | rad | joint 각도 |
| `joint_velocity` | `float64[21]` | rad/s | joint 각속도 |
| `joint_effort` | `float64[21]` | N·m | joint 토크 |
| `actuator_position` | `int32[16]` | encoder count | actuator 위치 |
| `actuator_velocity` | `int32[16]` | rpm | actuator 속도 |
| `actuator_current` | `int16[16]` | mA | actuator 전류 |
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[17]` | raw 값 | finger별 taxel |
| `tactile_palm1_upper` · `tactile_palm1_lower` | `int32[20]` | raw 값 | palm1 taxel |
| `tactile_palm2` | `int32[18]` | raw 값 | palm2 taxel |
| `command_state` | [`aidin_hand2_msgs/CommandState`](../../aidin_hand2_msgs/msg/CommandState.msg) | 없음 | SDK가 받은 명령과 그 적용 여부([10.3.1 Command state](#31-command-state)) |

- joint 필드 21개는 passive `joint4`를 포함하고, actuator 필드는 16개입니다. 순서는
  [1.2 Joint와 actuator](01_specification.md#2-joint와-actuator)에 있습니다.
- `lifecycle` 값이 `Faulted`이면 새 관측이 없으므로 `header.stamp` 필드와 값이 마지막 관측에 머뭅니다. 로봇 핸드의
  상태는 [8.3 Diagnostics](08_hand_operation.md#3-diagnostics)의 `lifecycle` 필드로 확인합니다.

> [!IMPORTANT]
> `joint_effort` 필드는 actuator 전류에서 모터 토크 상수를 고려하여 추정한 값입니다. 구동부의 손실과 마찰은 반영하지
> 않으며, `joint4`는 NaN입니다.

### 3.1 Command state

`command_state` 필드는 SDK가 받은 명령과 그 cycle의 제어 주체를 담습니다.

| 필드 | 타입 | 설명 |
|---|---|---|
| `selected_source` | `uint8` | 제어 주체 |
| `controller_input_mode` | `uint8` | 명령을 보낸 command controller([9.1 Controller](09_commands.md#1-controller)) |
| `controller_input` | `float64[16]` | 마지막으로 받은 명령 |
| `controller_output_type` | `uint8` | `controller_output` 값의 종류 |
| `controller_output` | `float64[16]` | 명령을 변환해 로봇 핸드로 보내는 최종 값(actuator 위치나 effort) |

#### 3.1.1 제어 주체(`selected_source`)

`selected_source` 필드는 그 cycle에 로봇 핸드를 무엇이 제어했는지 나타냅니다.

| `selected_source` | 제어 주체 | 상황 |
|---|---|---|
| `1` command | 명령 | `lifecycle` 값이 `Running`이고 homing을 마친 뒤 명령을 받음 |
| `2` internal | SDK | `lifecycle` 값이 `Stopped`, homing 진행 중, homing 전, homing이나 `~/run` 뒤 명령을 받기 전 |
| `0` none | 없음 | `lifecycle` 값이 `Connected`·`Faulted` |

`selected_source` 값이 `1`이 아닌 cycle에는 `controller_input_mode`·`controller_output_type` 값이 `0`이고,
`controller_input`·`controller_output` 필드는 모두 NaN입니다.

#### 3.1.2 명령 입력과 controller 출력(`controller_input`·`controller_output`)

`selected_source` 값이 `1`인 cycle에는 명령을 보낸 command controller에 따라 다음 값이 담깁니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/command/command_flow_dark.svg">
  <img src="../assets/command/command_flow.svg" alt="command controller별 controller_input과 controller_output의 종류" width="900">
</picture>

| Command controller | `controller_input_mode` | `controller_input` | `controller_output_type` | `controller_output` |
|---|---|---|---|---|
| joint position | `1` | 동작 범위 안으로 투영한 active joint 각도[rad] | `1` actuator position | actuator 위치[encoder count] |
| joint impedance | `2` | 동작 범위 안으로 투영한 active joint 각도[rad] | `2` actuator effort | actuator effort[정격 전류의 0.1%] |
| actuator position | `3` | actuator 위치[encoder count] | `1` actuator position | actuator 위치[encoder count] |
| actuator effort | `4` | actuator effort[정격 전류의 0.1%] | `2` actuator effort | actuator effort[정격 전류의 0.1%] |
| idle | `0` | 모두 NaN | `2` actuator effort | 모두 `0` |

- `controller_input` 배열은 joint 명령이면 active joint 순서, 그 밖에는 actuator 순서입니다. `controller_output`
  배열은 actuator 순서입니다.
- joint 명령은 finger별
  [동작 범위](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/12_workspace_limits.md) 안으로
  투영됩니다.
- 정격 전류는 400 mA이고, effort `1000`이 100%입니다.

## 4. 적용된 설정

SDK에 적용된 effort 상한과 controller 설정은 `ControllerConfigBroadcaster`가 발행하는
[`aidin_hand2_msgs/ControllerConfig`](../../aidin_hand2_msgs/msg/ControllerConfig.msg) message로 확인합니다.

```bash
ros2 topic echo /left_controller_config_broadcaster/controller_config --once
```

- 1 Hz로 발행하고, 값이 바뀌면 바로 발행합니다.
- `header.stamp` 필드는 발행한 cycle의 시각입니다.
- 값을 바꾸는 방법은 [7.3 Controller 설정](07_launch_and_configuration.md#3-controller-설정)에, 배열 순서는
  [1.2 Joint와 actuator](01_specification.md#2-joint와-actuator)에 있습니다.

| 필드 | 타입 | 설명 |
|---|---|---|
| `hand_side` | `string` | `left` 또는 `right` |
| `max_effort` | `float64[16]` | actuator별 effort 상한. 정격 전류(400 mA)의 0.1% 단위이고 actuator 순서 |
| `joint_position_controller` | [`aidin_hand2_msgs/JointPositionControllerConfig`](../../aidin_hand2_msgs/msg/JointPositionControllerConfig.msg) | `filter_enabled`·`cutoff_freq`[Hz]·`deadband`[rad] 필드 |
| `joint_impedance_controller` | [`aidin_hand2_msgs/JointImpedanceControllerConfig`](../../aidin_hand2_msgs/msg/JointImpedanceControllerConfig.msg) | active joint 순서의 `stiffness`(0~1)와 `filter_enabled`·`cutoff_freq`[Hz] 필드 |
