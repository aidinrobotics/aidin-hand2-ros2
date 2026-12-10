[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/08_hand_operation.md) | 한국어

# 동작 상태 제어

실행 중인 로봇 핸드의 상태를 확인하고, 제어를 시작·정지하고, homing과 fault 복구를 하는 방법을 설명합니다.
먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

이 문서는 [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)·[`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.ko.md)
package를 다룹니다. 예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. Lifecycle**](#1-lifecycle)<br>
&nbsp;&nbsp;[**2. Service와 action**](#2-service와-action)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Run](#21-run)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Stop](#22-stop)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Home](#23-home)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 Clear fault](#24-clear-fault)<br>
&nbsp;&nbsp;[**3. Diagnostics**](#3-diagnostics)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Actuator 상태](#31-actuator-상태)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 통신 상태](#32-통신-상태)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 제어·통신 루프](#33-제어통신-루프)<br>
&nbsp;&nbsp;[**4. 안전 정책**](#4-안전-정책)<br>
&nbsp;&nbsp;[**5. Faulted와 복구**](#5-faulted와-복구)

> [!IMPORTANT]
> 이 문서의 예제는 왼손을 다음 명령어로 실행해 둔 상태를 기준으로 합니다. `ros2 launch`는 이 터미널에서 계속 실행하고,
> 나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Lifecycle

`hand_diagnostics` topic의 `lifecycle` 필드는 로봇 핸드가 지금 어떤 상태인지 SDK가 나타내는 값입니다. 값은
[`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) message의 `LIFECYCLE_*` 상수입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/lifecycle/lifecycle_dark.svg">
  <img src="../assets/lifecycle/lifecycle.svg" alt="AIDIN Hand Gen2 ROS 2 lifecycle">
</picture>

| 값 | 상태 | 의미 | 다음 조치 |
|---|---|---|---|
| `0` | `Disconnected` | 연결되지 않은 상태 | `ros2 launch` 터미널의 연결 결과를 확인합니다([17.3 실행](17_troubleshooting.md#3-실행)) |
| `1` | `Connected` | 로봇 핸드의 데이터를 수신만 하고 송신하지 않으며 actuator 토크가 없는 상태 | `~/run` service를 호출합니다([8.2.1 Run](#21-run)) |
| `2` | `Running` | actuator enable을 확인하고 명령을 송신하는 상태 | homing을 마친 뒤 명령을 발행합니다 |
| `3` | `Faulted` | SDK가 오류로 통신과 제어를 멈춘 상태 | [8.5 Faulted와 복구](#5-faulted와-복구)대로 복구합니다 |

`aidin_hand2.launch.py`를 실행하면 hardware component가 configure될 때 로봇 핸드에 연결해 `Connected` 상태가 되고,
activate될 때 제어를 시작해 `Running` 상태가 됩니다. `auto_home` launch 인자가 `true`이면 이어서 homing이
시작됩니다([8.2.3 Home](#23-home)). `ros2 control` 명령어가 보여 주는 `active` 상태와 `lifecycle` 값은 다른
것입니다. hardware component는 `active`가 될 때 제어를 시작하고, 그 뒤 `~/stop`이나 fault로 제어가 멈춰도 `active`로
남으므로 로봇 핸드가 제어 중인지는 `lifecycle` 값으로 확인합니다. 명령을 발행할 수 있는 조건은 [9.3 명령 message](09_commands.md#3-명령-message)에
있습니다.

## 2. Service와 action

| 이름 | 종류 | 호출 가능 상태 | 성공 후 상태 | 절 |
|---|---|---|---|---|
| `/{side}_hand_control/run` | service | `Connected` | `Running` | [8.2.1 Run](#21-run) |
| `/{side}_hand_control/stop` | service | `Running` | `Connected` | [8.2.2 Stop](#22-stop) |
| `/{side}_hand_control/home` | action | `Connected`·`Running` | `Running` | [8.2.3 Home](#23-home) |
| `/{side}_hand_control/clear_fault` | service | `Connected`·`Faulted` | `Connected` | [8.2.4 Clear fault](#24-clear-fault) |

service는 모두 [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) 형식이고, 요청한
동작이 확인될 때까지 기다린 뒤 응답합니다. 응답의 `success` 값이 `True`이면 성공한 것이고, 실패하면
`message` 값에 `[left] [E206] cannot clear fault: running`처럼 error code가 붙은 이유가 나옵니다. error code별
조치는 [16. 오류 메시지와 조치](16_error_messages.md)에 있습니다.

`lifecycle` 값이 `Faulted`이면 `~/clear_fault` service만 허용됩니다. `~/run`·`~/stop` service와 `~/home` action은
`Faulted` 상태로 만든 원인의 error code로 거부됩니다([16.1.3 Faulted에서 거부된 호출](16_error_messages.md#13-faulted에서-거부된-호출)).

### 2.1 Run

제어를 시작합니다. 성공하면 `lifecycle` 값이 `Running`이 됩니다. `lifecycle` 값이 이미 `Running`이면 상태 전이 없이
즉시 성공합니다.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

`auto_home` launch 인자가 `true`이고 `homing_state` 값이 `Succeeded`가 아니면, `~/run` service가 homing까지 하고
homing이 끝난 뒤 응답합니다.

### 2.2 Stop

제어를 멈추고 actuator의 토크를 끕니다. 성공하면 `lifecycle` 값이 `Connected`가 됩니다. `lifecycle` 값이 이미
`Connected`이면 상태 전이 없이 즉시 성공합니다. homing 중에 호출하면 homing을 멈춥니다.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

`~/run` service, `~/home` action, `~/clear_fault` service가 기다리는 동안 `~/stop` service를 호출하면, 기다리던
호출은 실패로 끝납니다. service는 `success` 값이 `False`이고 action은 `ABORTED`이며, `message` 필드는
`[left] cannot home hand: interrupted by a stop request`처럼 시작합니다. error code는 붙지 않습니다. `~/run` service와 `~/home` action이
끊기면 `lifecycle` 값이 `Connected`가 되고, `~/clear_fault`가 끊기면 호출한 상태(`Connected` 또는 `Faulted`)로
남습니다. 필요하면 `~/stop` service가 끝난 뒤 같은 호출을 다시 합니다.

다음 동작으로는 로봇 핸드가 정지하지 않습니다. 멈출 때는 `~/stop` service를 호출합니다.

| 동작 | 결과 |
|---|---|
| 명령을 발행하던 publisher 종료 | 로봇 핸드가 마지막 명령을 유지합니다 |
| command controller를 모두 비활성화 | actuator가 enable 상태로 effort `0`을 입력받습니다 |
| `ros2 launch`를 `Ctrl-C`로 종료 | SDK가 stop을 요청하지만, 실패해도 log에만 남습니다 |
| `SIGKILL`, 터미널 닫기, 네트워크 단절 | stop이 확인되지 않습니다 |

> [!WARNING]
> `~/stop` service가 stop을 확인하지 못하면 응답의 `message` 값에 E402나 E505가 담기고 `lifecycle` 값이 `Faulted`가
> 됩니다. 로봇 핸드가 마지막 명령을 유지할 수 있으므로 이때는 로봇 핸드의 전원을 차단하십시오
> ([16.5 E4xx 통신](16_error_messages.md#5-e4xx-통신)).

### 2.3 Home

homing을 시작하고 끝날 때까지 기다립니다. homing은 각 finger를 hard stop까지 밀어 그 위치를 원점으로 설정하는
절차입니다. `homing_state` 값이 `Succeeded`가 되기 전에는 명령이 적용되지 않습니다. `Connected` 상태에서 호출하면
homing이 actuator를 enable하고 `Running` 상태가 되며, homing이 성공하면 `~/run` service를 호출하지 않아도 명령이
적용됩니다.

> [!WARNING]
> finger가 완전히 펴지지 못하게 막혀 있으면 SDK가 막힌 지점을 hard stop으로 인식해, 원점이 어긋난 채
> `homing_state` 값이 `Succeeded`가 됩니다. homing 전에 주변을 비우고 완료까지 접촉하지 마십시오.

`~/home` action은 [`aidin_hand2_msgs/action/Home`](../../aidin_hand2_msgs/action/Home.action) 형식입니다. 다음은
homing을 시작하고 진행 상태를 함께 출력하는 명령어입니다.

```bash
ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
```

homing 중에는 feedback의 `homing_state` 값 `2`(`HOMING_IN_PROGRESS`)가 출력되고, 끝나면 result와 함께 다음 줄이
출력됩니다.

| 마지막 줄 | Result | 다음 조치 |
|---|---|---|
| `Goal finished with status: SUCCEEDED` | `success: true` | 명령을 발행합니다 |
| `Goal finished with status: ABORTED` | `success: false`, `message`와 `error_code`에 실패 이유 | [16.6 E5xx Actuator](16_error_messages.md#6-e5xx-actuator)의 E504 조치를 따른 뒤 다시 호출합니다 |

다른 `~/home` goal이 진행 중일 때 요청한 goal은 거부됩니다. action의 cancel 요청도 거부되므로, homing을 멈추려면 `~/stop`
service를 호출합니다([8.2.2 Stop](#22-stop)). 멈춘 homing의 goal은 `ABORTED`로 끝납니다.

`auto_home` launch 인자가 `true`(기본값)이면, homing을 마치지 않은 상태에서 실행하거나 `~/run` service를 호출할 때
homing이 자동으로 시작됩니다. 이때 진행 상태는 `homing_state` 필드로 확인합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

| 값 | 상태 | 다음 조치 |
|---|---|---|
| `0` | `NotRun` | `~/home` action을 호출합니다 |
| `1` | `Succeeded` | 명령을 발행합니다 |
| `2` | `InProgress` | 기다립니다 |
| `3` | `Failed` | `ros2 launch` 터미널의 `[E504]` 줄에서 실패한 단계를 확인하고, [16.6 E5xx Actuator](16_error_messages.md#6-e5xx-actuator)의 조치를 따른 뒤 다시 homing합니다 |

### 2.4 Clear fault

`Faulted` 상태에서 호출하면 통신을 다시 연결하고 actuator 오류를 해제합니다. 성공하면 `lifecycle` 값이
`Connected` 상태가 되고 `homing_state` 값이 `NotRun`이 되므로, 다시 제어하려면 `~/run` service를 호출하고 homing을 다시
합니다([8.5 Faulted와 복구](#5-faulted와-복구)).

```bash
ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger
```

`Connected` 상태에서 호출하면 연결을 유지한 채 actuator 오류만 해제하고, `homing_state` 값은 바꾸지 않습니다.
`~/run` service가 `E502`로 거부되었을 때 이렇게 actuator 오류를 해제합니다.

## 3. Diagnostics

`hand_diagnostics` topic의 [`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) message로
로봇 핸드의 상태와 fault 원인을 읽습니다. `left_diagnostics_broadcaster`가 20 Hz로 발행합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

제어가 정상적으로 동작하는 동안 각 필드는 기대 값 열의 값을 가집니다. 값이 다르면 오른쪽 열의 절을 보십시오.

| 필드 | 타입 | 의미 | 기대 값 | 다를 때 볼 곳 |
|---|---|---|---|---|
| `alert` | `uint8` | 아래 필드를 SDK가 요약한 값. `0`(`ALERT_NONE`)·`1`(`ALERT_WARN`)·`2`(`ALERT_ERROR`) | `0` | 아래 행 |
| `lifecycle` | `uint8` | 로봇 핸드의 상태 | `2`(`Running`) | [8.1 Lifecycle](#1-lifecycle) |
| `homing_state` | `uint8` | homing 진행 상태 | `1`(`Succeeded`) | [8.2.3 Home](#23-home) |
| `error_code` | `uint16` | `Faulted` 상태로 만든 원인의 error code. `Faulted`가 아니면 `0` | `0` | [8.5 Faulted와 복구](#5-faulted와-복구) |
| `actuator_health` | `ActuatorHealth[]` | actuator마다의 상태 | `issue`·`actuator_error_code` 모두 `0` | [8.3.1 Actuator 상태](#31-actuator-상태) |
| `comms_health` | `CommsHealth` | 프레임마다의 수신·송신 상태 | 모두 `1`(`COMMS_OK`) | [8.3.2 통신 상태](#32-통신-상태) |
| `loop_health` | `LoopHealth` | 제어·통신 루프의 상태 | `period_ms` 2 ms 근처 | [8.3.3 제어·통신 루프](#33-제어통신-루프) |
| `rejected_command_count` | `uint64` | target에 NaN·Inf나 범위 밖의 값이 있어 거부된 명령 수 | 증가하지 않는 상태 | [16.2 E1xx 인자와 설정](16_error_messages.md#2-e1xx-인자와-설정) |

`alert` 값은 다음 경우에 `0`이 아닙니다.

- `1`(`ALERT_WARN`): `issue` 없이 actuator가 오류를 보고하는 경우, tactile 프레임이 끊긴 경우, 제어·통신 루프가
  제어 주기를 지키지 못한 경우
- `2`(`ALERT_ERROR`): `lifecycle` 값이 `Faulted`인 경우, actuator에 `issue`가 있는 경우, actuator 프레임이나 송신이
  끊긴 경우, `Running` 상태에서 enable되지 않은 actuator가 있는 경우

### 3.1 Actuator 상태

`actuator_health` 필드는 actuator마다 [`aidin_hand2_msgs/ActuatorHealth`](../../aidin_hand2_msgs/msg/ActuatorHealth.msg)를
포함하고, 순서는 [1.2.3 액추에이터](01_specification.md#23-액추에이터)의 actuator 배열과 같습니다.

| 필드 | 타입 | 의미 |
|---|---|---|
| `enabled` | `bool` | actuator가 enable된 상태인지. `Running`이 아니면 `false`가 정상 |
| `issue` | `uint8` | SDK가 그 actuator에 대해 기록한 문제. 값은 `ISSUE_*` 상수([16.9.2 Actuator issue](16_error_messages.md#92-actuator-issue)) |
| `actuator_error_code` | `uint16` | actuator가 지금 보고하는 오류의 코드. 오류가 없으면 `0`([16.9.1 Actuator error code](16_error_messages.md#91-actuator-error-code)) |

오류를 보고하거나 enable되지 않은 actuator는 명령 적용 대상에서 제외됩니다. SDK는 그 actuator에 위치는 측정 위치를,
effort는 `0`을 송신합니다. 언제 `Faulted` 상태가 되는지는 `actuator_safety_policy` launch 인자에 따라
다릅니다([8.4 안전 정책](#4-안전-정책)).

### 3.2 통신 상태

`comms_health` 필드([`aidin_hand2_msgs/CommsHealth`](../../aidin_hand2_msgs/msg/CommsHealth.msg))는 로봇 핸드에서
수신하는 프레임과 로봇 핸드로 송신하는 프레임마다 상태와 간격을 포함합니다. 배열은 다음 프레임 순서입니다.

| 배열 | 인덱스 | 프레임 |
|---|---|---|
| `receive_*` | 0~3 | actuator의 `position`, `velocity`, `current`, `status` |
| `receive_*` | 4~8 | finger tactile의 `thumb`, `index`, `middle`, `ring`, `baby` |
| `receive_*` | 9~11 | palm tactile의 `palm1_upper`, `palm1_lower`, `palm2` |
| `transmit_*` | 0 | actuator 명령 `command` |

| 필드 | 타입 | 의미 |
|---|---|---|
| `receive_status` | `uint8[]` | 수신 프레임마다의 상태 |
| `receive_interval_ms` | `float32[]` | 마지막 두 수신 사이의 간격 [ms]. 상태가 `1`(`COMMS_OK`)이 아니면 NaN |
| `transmit_status` | `uint8[]` | 송신 프레임마다의 상태 |
| `transmit_interval_ms` | `float32[]` | 마지막 두 송신 사이의 간격 [ms]. 상태가 `1`(`COMMS_OK`)이 아니면 NaN |

| 값 | 상태 | 의미 |
|---|---|---|
| `0` | `COMMS_INACTIVE` | 연결 뒤 아직 수신하지 않은 프레임, 또는 `Running`이 아니어서 송신하지 않는 프레임 |
| `1` | `COMMS_OK` | 정상 |
| `2` | `COMMS_LOST` | 수신 프레임이 100 ms 넘게 오지 않은 상태 |
| `3` | `COMMS_FAILED` | 송신이 실패해 `Faulted`가 된 상태(E404) |

정상이면 actuator 프레임의 간격은 2 ms, tactile 프레임의 간격은 10 ms 근처입니다. actuator 프레임이 100 ms 동안
오지 않으면 `lifecycle` 값이 `Faulted`가 됩니다. tactile 프레임이 끊기면 SDK가 warning log를 남기고,
`tactile_safety_policy` launch 인자가 `strict_safe`이고 `Running` 상태이면 `Faulted`가 됩니다.

### 3.3 제어·통신 루프

`loop_health` 필드([`aidin_hand2_msgs/LoopHealth`](../../aidin_hand2_msgs/msg/LoopHealth.msg))는 SDK의 제어·통신 루프의
상태입니다.

| 필드 | 타입 | 의미 |
|---|---|---|
| `cycles` | `uint64` | 제어·통신 루프가 실행한 cycle 수 |
| `deadline_misses` | `uint64` | 계산 시간이 제어 주기(2 ms)를 넘긴 cycle 수 |
| `period_ms` | `float64` | 최근 1 s 동안 cycle 시작 사이의 평균 간격 [ms] |
| `compute_ms` | `float64` | 마지막 cycle의 계산 시간 [ms] |

`deadline_misses` 값이 계속 늘면 [3. 실시간 설정](03_real_time_kernel_setup.md)과 `rt_cpu_affinity` launch
인자([7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록))를 확인하십시오.

## 4. 안전 정책

`actuator_safety_policy` launch 인자는 actuator 오류에, `tactile_safety_policy` launch 인자는 tactile 프레임 끊김에
적용할 안전 정책을 지정합니다. 두 인자 모두 양손에 적용됩니다. 기본값은 `actuator_safety_policy`가 `safe`,
`tactile_safety_policy`가 `loose_safe`이며, 값별 결과는 다음과 같습니다.

| 값 | `actuator_safety_policy` | `tactile_safety_policy` |
|---|---|---|
| `safe` | actuator 오류가 있으면 `~/run`·`~/home`을 거부하고, `Running` 중 actuator 오류가 3번째로 발생하거나 100 ms 안에 해제되지 않으면 `Faulted` 상태로 전환. `UnderVoltageError`는 횟수에서 제외 | tactile 프레임이 끊겨 있으면 `~/run`·`~/home`을 거부 |
| `strict_safe` | `safe`와 같고 `UnderVoltageError`도 셈 | `safe`와 같고, `Running` 중 tactile 프레임이 끊기면 `Faulted` |
| `loose_safe` | actuator 오류가 있어도 계속 운전 | tactile 프레임을 기다리지 않는 동작 |

> [!WARNING]
> `actuator_safety_policy`가 `loose_safe`이면 actuator 오류가 반복되어도 로봇 핸드가 멈추지 않습니다. 개발과 하드웨어
> 점검에만 사용하십시오. 연결할 때 SDK가 warning log를 남깁니다.

다음은 tactile 프레임이 끊기면 `~/run`·`~/home`을 거부하도록 왼손을 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  tactile_safety_policy:=safe
```

tactile 값을 쓰지 않을 때는 `connection_mode:=tactile_excluded`로 실행해도 됩니다([7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)).

## 5. Faulted와 복구

SDK가 통신 끊김, stop 실패, 반복되는 actuator 오류를 감지하면 `lifecycle` 값이 `Faulted`가 되고 제어를 멈춥니다.
SDK는 `Faulted` 상태를 스스로 해제하지 않습니다.

> [!WARNING]
> 통신 오류로 `Faulted` 상태가 되면 SDK가 stop을 송신할 수 없으므로, 로봇 핸드가 마지막 명령을 유지할 수 있습니다.

다음 순서로 복구합니다.

1. 원인의 error code를 확인합니다. `error_code` 필드를 읽습니다.

   ```bash
   ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field error_code
   ```

   `403`이면 E403입니다. `ros2 launch` 터미널에도 다음 형식으로 error code가 붙은 줄이 남습니다.

   ```text
   [ros2_control_node-1] [FATAL] [<time>] [left_hand_control]: [E403] communication lost (no <frames>)
   ```

   확인한 error code의 조치를 [16. 오류 메시지와 조치](16_error_messages.md)에서 따릅니다.

2. fault를 해제합니다([8.2.4 Clear fault](#24-clear-fault)).

   ```bash
   ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger
   ```

3. 제어를 시작합니다. `auto_home` launch 인자가 `true`이면 이어서 homing이 시작되므로 주변을 확인한 뒤 호출합니다.

   ```bash
   ros2 service call /left_hand_control/run std_srvs/srv/Trigger
   ```

4. `auto_home` launch 인자가 `false`이면 `~/home` action으로 homing합니다([8.2.3 Home](#23-home)).

   ```bash
   ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
   ```

`~/clear_fault` service가 실패하면 실패한 error code가 새 `error_code` 값이 되고 `Faulted` 상태로 남습니다. 원인을
해결한 뒤 다시 호출하십시오. `max_effort`와 controller 설정, tactile bias는 복구 뒤에도 유지됩니다.
