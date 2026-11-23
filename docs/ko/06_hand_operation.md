[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Hand operation

launch한 로봇 핸드가 command를 받을 준비가 되었는지 확인하고, 제어 시작·정지, homing, 종료, fault 복구를
하는 방법을 설명합니다. 먼저 [First run](04_first_run.md)으로 로봇 핸드를 launch하십시오. 이 문서의 상태와
service는 로봇 핸드에서만 제공되며 mock에는 없습니다. mock은
[Run without the robot hand](09_run_without_the_robot_hand.md)를 따릅니다.

아래 예제는 왼손과 기본 node 이름을 사용합니다. `{side}`는 `left` 또는 `right`입니다.
launch는 계속 실행하고, 명령은 다른 터미널에서 ROS 2와 workspace 환경을 적용한 뒤 실행합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. Hand state**](#1-hand-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Lifecycle](#11-lifecycle)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 When commands apply](#12-when-commands-apply)<br>
&nbsp;&nbsp;[**2. Services**](#2-services)<br>
&nbsp;&nbsp;[**3. Run and stop**](#3-run-and-stop)<br>
&nbsp;&nbsp;[**4. Homing**](#4-homing)<br>
&nbsp;&nbsp;[**5. Shutdown**](#5-shutdown)<br>
&nbsp;&nbsp;[**6. Faults and recovery**](#6-faults-and-recovery)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 Read the diagnostics](#61-read-the-diagnostics)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 Manual recovery](#62-manual-recovery)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.3 Automatic recovery](#63-automatic-recovery)

## 1. Hand state

### 1.1 Lifecycle

lifecycle은 로봇 핸드가 연결되어 있는지, 제어 중인지, 정지했는지 나타내는 상태입니다.
`hand_diagnostics` topic의 `lifecycle` 필드가 SDK가 보고하는 값이고, 상태와 전이는 다음과 같습니다.

![AIDIN Hand Gen2 ROS 2 lifecycle](../assets/aidin_hand2_ros2_lifecycle.webp)

`~/run`·`~/stop`·`~/reconnect`는 hardware node가 제공하는 service입니다. `configure`·`activate`·
`deactivate`·`cleanup`은 ros2_control이 hardware component를 올리고 내릴 때 수행하는 전이이며
launch와 종료가 실행합니다. 두 경로가 같은 전이를 일으키므로 상자 안에는 ros2_control 전이로 그 상태가
되었을 때의 hardware component 상태를 함께 적었습니다. service로 전이하거나 `Faulted`가 되어도
hardware component 상태는 바뀌지 않습니다. 통신이 끊기면 `Connected`·`Running`·`Stopped` 어느
상태에서든 `Faulted`가 됩니다.

| State | Meaning | Next action |
|---|---|---|
| `Disconnected` | 연결되지 않은 상태 | launch의 연결 결과를 확인합니다([3. Launch](12_troubleshooting.md#3-launch)) |
| `Connected` | 상태를 수신하지만 제어는 시작하지 않은 상태 | `~/run`을 호출합니다([3. Run and stop](#3-run-and-stop)) |
| `Running` | actuator가 enable되어 제어 중인 상태 | homing 완료 후 command를 보냅니다([1.2 When commands apply](#12-when-commands-apply)) |
| `Stopped` | quick stop이 확인된 무토크 상태 | 제어를 재개하려면 `~/run`을 호출합니다 |
| `Faulted` | 통신 오류나 제어·통신 루프 예외로 제어가 종료된 상태 | `fault_code` 필드로 원인을 확인하고 [6. Faults and recovery](#6-faults-and-recovery)로 복구합니다 |

기본 launch는 `configure`와 `activate`를 함께 수행하므로 정상 실행 후에는 `Running` 상태입니다.
`activate`는 `~/run`과 같은 동작이므로 `auto_home=true`(기본값)이면 launch 직후 homing이 시작됩니다
([4. Homing](#4-homing)).

`active` 상태는 명령 출력에서 두 곳에 나타나고 뜻이 다릅니다. SDK가 보고하는 lifecycle과도 다릅니다.

| Value | Meaning | Check with |
|---|---|---|
| controller의 `active` | 그 controller의 update가 매 cycle 실행되고 interface를 점유합니다 | `ros2 control list_controllers` |
| hardware component의 `active` | 활성화될 때 `~/run`과 같은 동작으로 제어를 시작합니다. 그 뒤 `~/stop`이나 `Faulted`로 제어가 멈춰도 `active`로 남습니다 | `ros2 control list_hardware_components` |
| `lifecycle` | 로봇 핸드가 실제로 제어 중인지 SDK가 보고합니다 | `hand_diagnostics` topic의 `lifecycle` 필드 |

ros2_control 용어는 [Terms](../../README.ko.md#terms)에 있습니다.

### 1.2 When commands apply

command는 다음 세 조건이 모두 맞을 때 적용됩니다.

| Condition | Check with | Required value |
|---|---|---|
| 대상 command controller | `ros2 control list_controllers` | `active` |
| `lifecycle` 필드 | `hand_diagnostics` topic | `Running` |
| `homing_state` 필드 | `hand_diagnostics` topic | `Succeeded` |

controller와 로봇 핸드의 현재 상태를 확인합니다.

```bash
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

기본 launch에서는 `left_joint_position_controller`가 `active` 상태이고, homing이 끝나면 `lifecycle` 필드는
`Running`, `homing_state` 필드는 `Succeeded`입니다. 다른 controller를 쓰려면
[2. Switch controllers](07_commands.md#2-switch-controllers)로 전환합니다. `Faulted` 상태이면
[6. Faults and recovery](#6-faults-and-recovery)로 진행하십시오.

`homing_state` 필드는 `NotRun` → `InProgress` → `Succeeded` 순서로 진행하며 실패하면 `Failed`입니다.
`lifecycle`과는 별개 축입니다. hardware component 상태만으로는 판단할 수 없습니다. 통신 오류로 `Faulted`
상태가 되어도 hardware component는 `active`로 남습니다.

> [!IMPORTANT]
> `~/stop`이나 `~/reconnect`를 호출한 뒤에는 `~/run`이 성공해야 wrapper가 command를 다시 전송합니다.
> `Connected`·`Stopped`에서 `~/home`을 호출해 `lifecycle`이 `Running`이 된 경우도 같습니다.

조건이 맞지 않는 동안 보낸 command는 적용되지 않고 버려지며, 조건이 갖춰진 뒤에 적용되지도 않습니다.
조건을 확인한 뒤 보내십시오. topic으로 직접 보낼 때는 대상 controller에 user controller가 연결되어 있지 않아야
합니다. user controller가 연결된 command controller는 자기 `~/cmd` topic을 읽지 않습니다
([User controllers](11_user_controllers.md)).

`hand_diagnostics` topic의 다른 필드는 [6.1 Read the diagnostics](#61-read-the-diagnostics)에 있습니다.

## 2. Services

hardware node는 로봇 핸드의 lifecycle을 바꾸는 service 넷을 제공합니다. 모두 `std_srvs/srv/Trigger` 타입이고
요청 인자가 없습니다. 기본 launch의 service 경로는 `/{side}_hand_control/run`처럼 구성됩니다. `~`는
service를 제공하는 node 이름입니다. 자기 로봇에 통합할 때 매크로의 `name`을 바꾸면 `/<name>/run`처럼
경로도 바뀝니다([2. Add the hand to the URDF](10_add_to_your_robot.md#2-add-the-hand-to-the-urdf)).

`~/run`·`~/stop`·`~/reconnect` service는 전이 결과를 확인한 뒤 응답합니다.
`~/home` service는 시작만 확인하고 즉시 응답하므로 완료 상태를 별도로 읽어야 합니다.
표의 호출 조건과 결과는 `lifecycle` 값입니다.

| Service | Precondition | Postcondition | Waits for | Timeout | Success message |
|---|---|---|---|---|---|
| `~/run` | `Connected` · `Running` · `Stopped` | `Running` | actuator enable | 4000 ms | `running` |
| `~/stop` | `Running` · `Stopped` | `Stopped` | actuator quick stop | 500 ms | `stopped` |
| `~/home` | `Connected` · `Running` · `Stopped` | `Running` | 없음. 시작만 확인 | 없음 | `homing started, watch homing_state in diagnostics` |
| `~/reconnect` | `Faulted` | `Connected` | 첫 state 수신 | 300 ms | `reconnected, call ~/run to resume control` |

`~/home`을 `Connected`·`Stopped`에서 호출하면 SDK가 제어를 시작해 `Running`이 되지만, wrapper는 `~/run`이
성공할 때까지 command를 전송하지 않습니다([4. Homing](#4-homing)).

hardware node는 tactile bias를 다루는 `~/set_tactile_bias`·`~/reset_tactile_bias`·`~/get_tactile_bias`
service도 제공합니다. 이 셋은 lifecycle을 바꾸지 않으며 호출 조건과 사용법은
[5. Tactile sensors](08_state.md#5-tactile-sensors)에 있습니다.

표에 없는 state에서 호출하거나 제한 시간 안에 확인되지 않으면 `success` 필드가 `false`이고 `message`
필드에 SDK 예외 문구가 그대로 들어갑니다. 문구는 `Running` 상태에서 `~/reconnect`를 호출했을 때의
`[left] [E206] cannot reconnect hand: not faulted`처럼 로봇 핸드 구분과 오류 번호로 시작합니다. `Faulted`
상태에서는 `~/reconnect`를 뺀 호출이 `[left] [E601] cannot run hand: hand faulted (E404 communication lost)`처럼
거부되고, 괄호 안이 `Faulted`로 만든 원인입니다. 이미 postcondition을 만족하는 state에서 호출하면
(`Running` 상태에서 `~/run`, `Stopped` 상태에서 `~/stop`) 아무 동작 없이 성공을 반환합니다. 번호별 원인과
조치는 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md)에
있습니다.

호출은 인자 없이 합니다.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

응답은 다음 형태입니다.

```text
response:
std_srvs.srv.Trigger_Response(success=True, message='running')
```

## 3. Run and stop

`~/run` service는 actuator를 enable해 `Running` 상태로, `~/stop` service는 quick stop으로 `Stopped` 상태로
전이합니다. launch를 유지한 채 제어를 시작하거나 정지할 때 사용합니다.

로봇 핸드의 토크를 제거하려면 `~/stop` service를 호출합니다. topic publisher를 종료하거나 controller만
비활성화하는 것으로 무토크 상태를 보장하지 않습니다. `SIGKILL`, 터미널 닫기, 네트워크 단절로는 quick stop이
확인되지 않으므로 정지 수단으로 쓰지 마십시오.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field lifecycle
```

응답의 `success=True`, `message='stopped'`와 `lifecycle=Stopped`를 확인합니다. 양손을 실행했다면
`/right_hand_control/stop`도 호출합니다.

> [!WARNING]
> `~/stop` service가 500 ms 안에 quick stop을 확인하지 못하면 실패를 반환하고 `lifecycle` 값은
> `Running` 상태로 남습니다. actuator가 마지막 command를 유지하고 있을 수 있으므로, 다시 호출하기보다 로봇
> 핸드의 전원을 차단하십시오.

`~/stop` service 뒤에는 wrapper가 command 전송을 멈추고, `~/run` service가 성공하면 다시 시작합니다.

> [!WARNING]
> `auto_home=true`이고 `homing_state` 값이 `Succeeded`가 아니면 `~/run` service 뒤 homing이 다시
> 시작되어 finger가 hard stop까지 움직입니다. homing 중 `~/stop` service로 멈춘 뒤 `~/run` service를
> 호출하는 경우가 그렇습니다. 제어를 재개하기 전에 주변을 확인하십시오.

제어를 재개합니다.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

응답의 `success=True`, `message='running'`을 확인합니다. 실패하면 응답의 `message` 필드를 확인합니다.
`Stopped` 상태에서 재개하면 SDK는 재개 시점의 자세를 목표로 제어를 시작합니다. 원하는 목표는 다시
전송하십시오. 이때 보내는 첫 message에는 16개 이름을 모두 담습니다
([3. Command message](07_commands.md#3-command-message)).

## 4. Homing

homing은 각 finger를 hard stop까지 밀어 그 위치를 원점(encoder count `0`)으로 정하는 절차입니다.
`homing_state` 값이 `Succeeded`가 되기 전에는 wrapper가 command를 전송하지 않습니다.

> [!WARNING]
> homing은 finger를 hard stop까지 움직입니다. finger가 완전히 펴지지 못하게 막혀 있으면 막힌 지점이
> hard stop으로 인식되어 원점이 어긋난 채 성공으로 보고됩니다. homing 전에 주변을 비우고 완료까지
> 접촉하지 마십시오.

`auto_home` launch 인자는 제어 시작 뒤 자동으로 homing을 시작하는 설정이고 기본값은 `true`입니다.
launch의 `activate`와 `~/run` service가 성공한 뒤 첫 cycle에서 `homing_state` 값이 `Succeeded`가 아니면
homing이 한 번 시작됩니다. 따라서 기본 launch는 실행 직후 로봇 핸드를 움직입니다. `~/home` service와
마찬가지로 시작만 하므로 controller_manager 루프는 멈추지 않습니다. 자동 homing을 끄려면 launch에
`auto_home:=false`를 줍니다([2.1 Argument list](05_launch_and_configuration.md#21-argument-list)).

`auto_home=false`이거나 `homing_state` 값이 `Failed`이면 `~/home` service로 직접 시작합니다.
이미 `InProgress`이면 다시 호출하지 말고 완료를 기다립니다.

```bash
ros2 service call /left_hand_control/home std_srvs/srv/Trigger
```

`success=True`는 homing 시작을 뜻합니다. `Connected`·`Stopped` 상태에서도 호출할 수 있고, 이때는 SDK가
actuator를 enable해 homing을 진행하므로 `lifecycle` 값이 `Running`이 됩니다. 그래도 wrapper는 `~/run`이
성공할 때까지 command를 전송하지 않으므로 homing 뒤 `~/run` service를 호출하십시오.

완료는 `homing_state` 값으로 확인합니다. 값을 계속 읽습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

`Succeeded`가 출력되면 완료입니다. 제한 시간은 homing 단계마다 있고, 한 단계라도 제한 시간 안에
끝나지 않으면 `Failed`가 됩니다. 이 echo 명령을 실행한 터미널에서 `Ctrl-C`로 관측을 끝냅니다.

- 성공하면 SDK가 hard stop에서 1000 count 떨어진 자세를 유지하는 command를 적용합니다. 이 자세의
  active joint 각도는 모두 1° 미만이지만 전부 `0`은 아닙니다. 이어서 필요한 command를 전송하십시오.
- `Failed`이면 command를 보내지 말고 `actuator_fault_name` 필드에서 실패한 actuator를 확인합니다. 원인을
  제거한 뒤 `~/home` service를 다시 호출합니다. 자동 homing은 `~/run` 한 번에 한 번만 시작하므로 저절로
  다시 시작되지 않습니다.
- homing 중에는 `hand_state` topic의 `command_state.selected_source` 값이 `3`(homing)입니다
  ([3. Hand state](08_state.md#3-hand-state)).
- `~/reconnect` service와 `auto_reconnect_home=false`인 자동 복구는 `homing_state` 값을 `NotRun`으로
  되돌리므로 homing을 다시 해야 합니다.

## 5. Shutdown

정상 종료는 `~/stop` → 정지 확인 → launch 종료 순서입니다.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field lifecycle
```

`~/stop` service가 `stopped`를 반환했고 이후 `lifecycle` 값이 `Stopped`이면 actuator는 무토크입니다.
양손이면 오른손에 대해 반복합니다. 정지에 실패하면 [3. Run and stop](#3-run-and-stop)의 경고대로 전원을
차단합니다.

그다음 launch 터미널에서 `Ctrl-C`를 누르면 controller_manager가 hardware component를 내리면서 CAN 연결을
닫습니다. `~/stop` 없이 `Ctrl-C`를 눌러도 종료 과정에서 SDK가 quick stop을 요청하지만, 실패하면 log에만
남고 응답으로 확인할 수 없습니다. 그래서 `~/stop`으로 정지를 먼저 확인합니다.

## 6. Faults and recovery

`Faulted`는 통신 오류나 제어·통신 루프 예외로 SDK가 제어를 끝낸 상태입니다. 이 상태에서는 `~/run`·
`~/stop`·`~/home`이 거부되고 `~/reconnect`로만 복구합니다. 복구 중에도 controller와 broadcaster가 `active` 상태로 표시될 수
있으므로 `hand_diagnostics`의 상태를 확인합니다. 원인을 읽은 뒤([6.1](#61-read-the-diagnostics)) 직접
복구하거나([6.2](#62-manual-recovery)) `auto_reconnect`로 SDK에 맡깁니다([6.3](#63-automatic-recovery)).

> [!WARNING]
> 통신이 끊기거나 CAN 송신이 실패해 `Faulted`가 되면 SDK는 그 뒤로 로봇 핸드에 quick stop을 포함한
> 어떤 frame도 전송하지 않습니다. drive가 마지막 command를 유지할 수 있습니다.

### 6.1 Read the diagnostics

`hand_diagnostics` topic은 SDK와 제어·통신 루프의 상태를 담은 `aidin_hand2_msgs/HandDiagnostics`
message이며 `DiagnosticsBroadcaster`가 기본 20 Hz로 발행합니다. 한 번 읽습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

`header.stamp` 필드는 발행 시각입니다. `Running` 열은 homing 완료 후 제어 중일 때의 참고값이며, 시간 값은
SDK 제어·통신 루프의 500 Hz 기준입니다.

| Field | Type | Running | Description |
|---|---|---|---|
| `hand_side` | `string` | — | `left` 또는 `right` |
| `lifecycle` | `string` | `Running` | `Disconnected` `Connected` `Running` `Stopped` `Faulted` 중 하나. 뜻은 [1.1 Lifecycle](#11-lifecycle) |
| `fault_code` | `uint16` | `0` | `Faulted`로 만든 SDK 오류 번호. `Faulted`가 아니면 `0`. 값은 아래 표 |
| `homing_state` | `string` | `Succeeded` | `NotRun` `InProgress` `Succeeded` `Failed` 중 하나. [4. Homing](#4-homing) |
| `nan_command_count` | `uint64` | 늘지 않음 | 값이 유효하지 않아 SDK가 거부한 command의 누적 개수 |
| `control_cycles` | `uint64` | 계속 증가 | 제어·통신 루프의 누적 cycle |
| `deadline_misses` | `uint64` | 늘지 않음 | 계산 시간이 목표 주기를 넘긴 cycle의 누적 개수 |
| `last_period_ms` | `float64` | 2.0 근처 | cycle 시작 사이의 간격 |
| `last_compute_ms` | `float64` | — | 마지막 cycle의 계산 시간 |
| `actuator_enabled` | `bool[16]` | 모두 `true` | actuator enable 여부. launch 인자 `{side}_hand_disabled_actuators`에 지정한 것은 `false` |
| `actuator_fault_name` | `string[16]` | 모두 빈 문자열 | SDK `ActuatorFault` 이름. 비어 있으면 정상 |

actuator 배열의 순서는 [4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)에 있습니다.

`fault_code` 값은 다음 셋 중 하나입니다.

| `fault_code` | Cause | After the fault |
|---|---|---|
| `404` | 통신 끊김. 약 100 ms 동안 이 로봇 핸드의 frame을 받지 못함 | SDK가 로봇 핸드에 아무것도 전송하지 않습니다 |
| `405` | `Running`에서 CAN 송신 실패 | SDK가 로봇 핸드에 아무것도 전송하지 않습니다 |
| `702` | 제어·통신 루프가 예외로 종료됨. SDK 내부 오류 | SDK가 quick stop을 전송하지만 확인하지는 못합니다 |

`~/reconnect` service나 자동 재연결이 성공하면 `0`으로 돌아갑니다. 번호별 원인과 조치는 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md)에
있습니다.

`actuator_fault_name` 값별 점검 항목은 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md#10-actuator-fault-values)에
있습니다. fault가 있는 actuator는 SDK가 command에서 mask하고 fault reset을 반복 시도하며, wrapper는 스스로
정지하지 않습니다. 이때 `lifecycle` 값은 바뀌지 않으므로 이 필드를 따로 확인합니다.

topic이 계속 발행되어도 로봇 핸드의 상태가 갱신되고 있다는 뜻은 아닙니다.
SDK가 `Faulted` 상태로 정지하면 broadcaster가 마지막 관측값을 같은 주기로 반복할 수 있습니다.
갱신 여부는 다음 두 값이 늘어나는지로 확인합니다.

| Signal | Meaning |
|---|---|
| `hand_diagnostics`의 `control_cycles` 증가 | 제어·통신 루프가 진행 중입니다 |
| `hand_state`의 `header.stamp` 증가 | SDK가 관측 시각을 갱신하고 있습니다([3. Hand state](08_state.md#3-hand-state)) |

두 필드는 `Faulted` 상태가 아닌 동안 frame 수신 여부와 무관하게 매 cycle 갱신되므로 통신이 정상이라는
근거는 아닙니다. 통신이 끊기면 약 100 ms 뒤 `lifecycle` 값이 `Faulted`로 바뀌고 전이 시점부터 둘이 함께
멈춥니다. 자동 재연결이 재시도하는 동안에도 멈춰 있습니다.

> [!IMPORTANT]
> `HandDiagnostics`에는 종합 판정 필드가 없습니다. 준비 여부는 구독자가 `lifecycle`·`homing_state`·
> `actuator_fault_name`·`control_cycles` 필드의 증가를 합쳐 판단해야 합니다. 마지막 예외 문구와
> 재연결 시도 횟수도 message에 없습니다.

### 6.2 Manual recovery

`fault_code` 필드로 `Faulted`가 된 이유를 확인하고, 전원·배선·SocketCAN 오류와 drive fault의 원인을
제거한 뒤 `lifecycle` 필드가 `Faulted`인지 확인합니다.
먼저 통신을 복구합니다.

```bash
ros2 service call /left_hand_control/reconnect std_srvs/srv/Trigger
```

`success=True`이고 응답이 `reconnected, call ~/run to resume control`이면 `Connected` 상태로 돌아간
것입니다. 실패하면 다음 명령으로 진행하지 말고 응답의 원인을 확인하십시오. 재연결에 실패하면 `lifecycle`
값은 `Faulted`로 남으므로 원인을 제거한 뒤 다시 호출합니다. 300 ms 안에 로봇 핸드의 state를 받지 못한
경우가 그렇습니다([5. Hardware component](12_troubleshooting.md#5-hardware-component)).

재연결은 `homing_state` 값을 `NotRun`으로 되돌립니다. `auto_home=true`이면 다음 `~/run` service 뒤
homing이 시작되어 finger가 hard stop까지 움직이므로 주변을 확인한 뒤 제어를 시작합니다.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

`running` 응답을 확인합니다. `auto_home=false`일 때만 homing을 직접 시작합니다.

```bash
ros2 service call /left_hand_control/home std_srvs/srv/Trigger
```

[4. Homing](#4-homing)의 방법으로 `homing_state` 필드가 `Succeeded`인지 확인합니다.
대상 command controller가 `active`인지 확인한 뒤 필요한 목표를 다시 보냅니다. SDK는 fault 전의 command를
적용하지 않습니다. 다시 보내는 첫 message에는 16개 이름을 모두 담습니다
([3. Command message](07_commands.md#3-command-message)).

`~/reconnect` service는 `Faulted` 상태에서만 사용합니다. 단순히 제어를 멈췄다 재개하려면 `~/stop`과 `~/run`
service를 사용하십시오. 연결을 완전히 닫고 다시 시작해야 한다면 [5. Shutdown](#5-shutdown)으로 종료한 뒤
launch를 다시 실행합니다.

### 6.3 Automatic recovery

`auto_reconnect=true`이면 SDK의 제어·통신 루프가 스스로 재연결을 반복하고, 연결이 복구되면 `~/run`
service 없이 `Running` 상태로 복귀합니다. `auto_reconnect_home=true`이면 재개 전에 homing도 수행합니다.
두 launch 인자의 기본값은 `false`이고, `auto_reconnect_timeout_ms`와 함께 양손에 적용됩니다. 인자의 기본값과
설정 파일에 저장하는 방법은 [2. Arguments](05_launch_and_configuration.md#2-arguments)에 있습니다.

다음은 왼손을 자동 재연결로 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_reconnect:=true
```

> [!WARNING]
> `auto_reconnect_home=true`이면 통신이 복구되는 즉시 homing이 시작되어 finger가 hard stop까지 움직입니다.

- 자동 복구는 통신 오류(`fault_code` 값 `404`·`405`)에만 동작합니다. 제어·통신 루프 예외로 `Faulted`
  상태가 되면(`fault_code` 값 `702`) [6.2 Manual recovery](#62-manual-recovery)대로 `~/reconnect` service를
  직접 호출해야 합니다.
- `auto_reconnect_timeout_ms` 값이 `0`이면 제한 없이 재시도합니다. 오래 복구 중인 상태를 정상으로
  오해하지 않도록 `lifecycle` 값과 `control_cycles` 값을 함께 감시하십시오. 시한을 넘기면 SDK가
  `[E406] auto-reconnect timed out`을 log에 남기고 재시도를 멈춥니다. `Faulted`로 남으므로
  `~/reconnect` service를 직접 호출해야 합니다.
- 복구 뒤 SDK는 끊기기 전의 command를 적용하지 않습니다. homing을 마친 뒤 목표를 다시 보내십시오.
- `auto_reconnect_home=false`이면 복구 뒤 `homing_state` 값이 `NotRun`이므로 `~/home` service를 호출해야
  command가 전송됩니다. 다만 `auto_home=true`이고 마지막으로 성공한 `~/run`을 homing이 끝난 상태에서
  호출했다면, wrapper가 복구 직후 homing을 시작합니다. `~/home`을 호출하기 전에 `homing_state` 값이
  `InProgress`인지 확인하십시오.
- 복구 중에는 broadcaster가 마지막 state를 같은 주기로 반복 발행합니다. 판단 기준은
  [6.1 Read the diagnostics](#61-read-the-diagnostics)에 있습니다.
