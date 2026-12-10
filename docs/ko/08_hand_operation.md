[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 동작 상태 제어

실행 중인 로봇 핸드의 상태를 확인하고, 제어를 시작·정지하고, homing과 fault 복구를 하는 방법을 설명합니다.
먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

이 문서는 [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)·[`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.ko.md)
package를 다룹니다. 예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. Lifecycle**](#1-lifecycle)<br>
&nbsp;&nbsp;[**2. Service와 topic**](#2-service와-topic)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Run](#21-run)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Stop](#22-stop)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Home](#23-home)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 Reconnect](#24-reconnect)<br>
&nbsp;&nbsp;[**3. Diagnostics**](#3-diagnostics)<br>
&nbsp;&nbsp;[**4. Fault와 복구**](#4-fault와-복구)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 수동 복구](#41-수동-복구)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 자동 복구](#42-자동-복구)

> [!IMPORTANT]
> 이 문서의 예제는 왼손을 다음 명령어로 실행해 둔 상태를 기준으로 합니다. `ros2 launch`는 이 터미널에서 계속 실행하고,
> 나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Lifecycle

`hand_diagnostics` topic의 `lifecycle` 필드는 로봇 핸드가 지금 어떤 상태인지 SDK가 나타내는 값입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/lifecycle/lifecycle_dark.svg">
  <img src="../assets/lifecycle/lifecycle.svg" alt="AIDIN Hand Gen2 ROS 2 lifecycle">
</picture>

| 상태 | 의미 | 다음 조치 |
|---|---|---|
| `Disconnected` | 연결되지 않음 | `ros2 launch` 터미널의 연결 결과를 확인합니다([16.3.2.1 Hardware component configure 실패](16_troubleshooting.md#321-hardware-component-configure-실패)) |
| `Connected` | 연결됨. 제어는 시작하지 않음 | `~/run`을 호출합니다([8.2.1 Run](#21-run)) |
| `Running` | 제어 중 | homing을 마친 뒤 명령을 보냅니다 |
| `Stopped` | 정지함. actuator 토크 꺼짐 | 다시 제어하려면 `~/run`을 호출합니다([8.2.1 Run](#21-run)) |
| `Faulted` | 통신 오류나 SDK 내부 오류로 제어가 끝남 | [8.4 Fault와 복구](#4-fault와-복구)로 복구합니다 |

`aidin_hand2.launch.py`를 실행하면 `lifecycle` 값이 곧바로 `Running`이 됩니다. `auto_home=true`이면 이어서 homing이 시작됩니다([8.2.3 Home](#23-home)).
`ros2 control` 명령어가 보여 주는 `active` 상태와 `lifecycle` 값은 다른 것입니다([용어](../../README.ko.md#용어)).
명령을 보낼 수 있는 조건은 [9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

## 2. Service와 topic

| 이름 | 종류 | 용도 | 절 |
|---|---|---|---|
| `/{side}_hand_control/run` | service | 제어를 시작합니다 | [8.2.1 Run](#21-run) |
| `/{side}_hand_control/stop` | service | 제어를 멈춥니다 | [8.2.2 Stop](#22-stop) |
| `/{side}_hand_control/home` | service | homing을 시작합니다 | [8.2.3 Home](#23-home) |
| `/{side}_hand_control/reconnect` | service | `Faulted` 상태에서 통신을 다시 연결합니다 | [8.2.4 Reconnect](#24-reconnect) |
| `/{side}_diagnostics_broadcaster/hand_diagnostics` | topic | 로봇 핸드의 상태, homing, fault를 발행합니다 | [8.3 Diagnostics](#3-diagnostics) |

service는 모두 [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) 형식입니다.
응답의 `success` 값이 `True`이면 성공한 것이고, 실패하면 `message` 값에 이유가 나옵니다. 실패할 때의 조치는 [16. 문제 해결](16_troubleshooting.md)에 있습니다.

### 2.1 Run

멈춘 제어를 다시 시작합니다. 성공하면 `lifecycle` 값이 `Running`이 됩니다.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

### 2.2 Stop

제어를 멈추고 actuator의 토크를 끕니다. 성공하면 `lifecycle` 값이 `Stopped`가 됩니다.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

> [!WARNING]
> `~/stop` service가 실패하면 다시 호출하고, 그래도 실패하면 로봇 핸드의 전원을 차단하십시오.

### 2.3 Home

homing을 시작합니다. homing은 각 finger를 hard stop까지 밀어 그 위치를 원점으로 정하는 절차입니다. `homing_state`
값이 `Succeeded`가 되기 전에는 명령이 적용되지 않습니다.

> [!WARNING]
> finger가 완전히 펴지지 못하게 막혀 있으면 SDK가 막힌 지점을 hard stop으로 인식해, 원점이 어긋난 채
> `homing_state` 값이 `Succeeded`가 됩니다. homing 전에 주변을 비우고 완료까지 접촉하지 마십시오.

```bash
ros2 service call /left_hand_control/home std_srvs/srv/Trigger
```

`auto_home` launch 인자가 `true`(기본값)이면, homing을 마치지 않은 상태에서 실행하거나 `~/run` service를 호출할 때
homing이 자동으로 시작됩니다.
진행 상태는 `homing_state` 필드로 확인합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

| `homing_state` | 의미 | 다음 조치 |
|---|---|---|
| `InProgress` | 진행 중 | 기다립니다. `~/home` service를 다시 호출하지 않습니다 |
| `Succeeded` | 완료 | 명령을 보냅니다 |
| `Failed` | 실패 | `actuator_fault_name` 필드에 fault가 있으면 [8.4 Fault와 복구](#4-fault와-복구)를 따르고, 없으면 `~/home` service를 다시 호출합니다. 반복되면 문의하십시오 |

### 2.4 Reconnect

`Faulted` 상태에서 통신을 다시 연결합니다. 성공하면 `lifecycle` 값이 `Connected`가 되며, 이어서 `~/run` service로
제어를 시작하고 homing을 다시 합니다([8.4.1 수동 복구](#41-수동-복구)).

```bash
ros2 service call /left_hand_control/reconnect std_srvs/srv/Trigger
```

## 3. Diagnostics

`hand_diagnostics` topic의 [`aidin_hand2_msgs/HandDiagnostics`](../../aidin_hand2_msgs/msg/HandDiagnostics.msg) message로
로봇 핸드의 상태와 fault 원인을 읽습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

| 필드 | 타입 | 의미 | `Running` 상태 |
|---|---|---|---|
| `lifecycle` | `string` | 로봇 핸드의 상태([8.1 Lifecycle](#1-lifecycle)) | `Running` |
| `fault_code` | `uint16` | 로봇 핸드 전체의 fault 원인. `404`(통신 끊김)·`405`(CAN 송신 실패)·`702`(SDK 내부 오류) 중 하나이며, 이때 `lifecycle` 값은 `Faulted`입니다. [8.4.1 수동 복구](#41-수동-복구)대로 복구합니다 | `0` |
| `homing_state` | `string` | homing 진행 상태([8.2.3 Home](#23-home)) | `Succeeded` |
| `nan_command_count` | `uint64` | 값이 유효하지 않아 거부된 명령 수 | 늘지 않음 |
| `control_cycles` | `uint64` | 제어·통신 루프가 실행한 cycle 수 | 계속 증가 |
| `deadline_misses` | `uint64` | 계산이 제어 주기를 넘긴 cycle 수 | 늘지 않음 |
| `last_period_ms` | `float64` | cycle 간격 [ms] | `2.0` |
| `last_compute_ms` | `float64` | 마지막 cycle의 계산 시간 [ms] | 정해진 값 없음 |
| `actuator_enabled` | `bool[16]` | actuator별 enable 여부 | 모두 `true` |
| `actuator_fault_name` | `string[16]` | actuator별 fault 이름([8.4 Fault와 복구](#4-fault와-복구)) | 모두 빈 문자열 |

actuator 배열의 순서는 [1.2.3 Actuator](01_specification.md#23-actuator)에 있습니다.

## 4. Fault와 복구

fault는 로봇 핸드 전체의 fault와 actuator fault 2가지입니다. 두 fault는 [8.3 Diagnostics](#3-diagnostics)의 필드로 읽습니다.

| Fault | 필드 | 결과 | 조치 |
|---|---|---|---|
| 로봇 핸드 전체 | `lifecycle` 값 `Faulted`, `fault_code` 값 | 제어가 끝나고 `~/run`·`~/stop`·`~/home` service가 거부됩니다 | [8.4.1 수동 복구](#41-수동-복구)대로 복구합니다 |
| actuator | `actuator_fault_name` 필드 | fault가 난 actuator만 제어에서 제외되고 나머지 actuator는 제어를 계속합니다. `lifecycle` 값은 바뀌지 않습니다. SDK가 fault reset을 반복 시도하며, fault가 풀리면 그 actuator를 다시 제어합니다 | `UnderVoltageError`이면 로봇 핸드의 전원 공급을 확인합니다. 다른 값이면 문의하십시오 |

> [!WARNING]
> 통신 오류로 `Faulted` 상태가 되면 로봇 핸드가 마지막 명령을 유지할 수 있습니다.

### 4.1 수동 복구

1. 원인의 오류 번호를 확인합니다. `ros2 launch` 터미널의 log에서 다음과 같이 오류 번호가 붙은 줄을 찾습니다.

   ```text
   [ros2_control_node-1] [FATAL] [1763901234.567890123] [left_hand_control]: [left] [E404] communication lost (no RX)
   ```

   또는 `fault_code` 필드를 읽습니다. 값은 오류 번호와 같습니다(`404`이면 E404).

   ```bash
   ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field fault_code
   ```

   확인한 번호의 조치를 [16.3.1 오류 번호 목록](16_troubleshooting.md#31-오류-번호-목록)에서 따릅니다.

2. 통신을 다시 연결합니다([8.2.4 Reconnect](#24-reconnect)).

   ```bash
   ros2 service call /left_hand_control/reconnect std_srvs/srv/Trigger
   ```

3. 제어를 시작합니다. `auto_home=true`이면 이어서 homing이 시작되므로 주변을 확인한 뒤 호출합니다.

   ```bash
   ros2 service call /left_hand_control/run std_srvs/srv/Trigger
   ```

4. `auto_home=false`이면 `~/home` service로 homing을 시작합니다([8.2.3 Home](#23-home)).

   ```bash
   ros2 service call /left_hand_control/home std_srvs/srv/Trigger
   ```

### 4.2 자동 복구

`auto_reconnect` launch 인자를 `true`로 주면 통신 오류(`fault_code` 값 `404`·`405`)에서 SDK가 스스로 다시
연결하고 `Running` 상태로 돌아갑니다. 기본값은 `false`입니다.

복구 뒤의 homing은 `auto_reconnect_home` launch 인자로 정합니다.

- `true`: 복구 직후 homing이 자동으로 시작되어 finger가 hard stop까지 움직입니다.
- `false`(기본값): `~/home` service로 homing을 시작합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  auto_reconnect:=true auto_reconnect_home:=true
```

관련 인자는 [7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)에 있습니다. 자동 복구가 동작하지 않을
때는 [16.3.4.3 자동 복구](16_troubleshooting.md#343-자동-복구)를
확인하십시오.
