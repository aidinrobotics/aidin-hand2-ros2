[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/16_error_messages.md) | 한국어

# 오류 메시지와 조치

service 응답과 log에 붙는 error code(`E401` 등)로 원인과 조치를 찾는 문서입니다. error code가 없는 빌드·실행·controller
문제는 [17. 문제 해결](17_troubleshooting.md)에 있습니다. 상태별로 허용되는 호출과 복구 순서는
[8. 동작 상태 제어](08_hand_operation.md)를 보십시오.

예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. 메시지 읽는 법**](#1-메시지-읽는-법)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 메시지 형식](#11-메시지-형식)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Error code 범위](#12-error-code-범위)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Faulted에서 거부된 호출](#13-faulted에서-거부된-호출)<br>
&nbsp;&nbsp;[**2. E1xx 인자와 설정**](#2-e1xx-인자와-설정)<br>
&nbsp;&nbsp;[**3. E2xx 호출 순서**](#3-e2xx-호출-순서)<br>
&nbsp;&nbsp;[**4. E3xx CAN 설정**](#4-e3xx-can-설정)<br>
&nbsp;&nbsp;[**5. E4xx 통신**](#5-e4xx-통신)<br>
&nbsp;&nbsp;[**6. E5xx Actuator**](#6-e5xx-actuator)<br>
&nbsp;&nbsp;[**7. E6xx 제어·통신 루프**](#7-e6xx-제어통신-루프)<br>
&nbsp;&nbsp;[**8. E9xx 예상하지 못한 오류**](#8-e9xx-예상하지-못한-오류)<br>
&nbsp;&nbsp;[**9. Actuator error code와 issue**](#9-actuator-error-code와-issue)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[9.1 Actuator error code](#91-actuator-error-code)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[9.2 Actuator issue](#92-actuator-issue)

## 1. 메시지 읽는 법

### 1.1 메시지 형식

error code가 붙은 메시지는 다음 두 모양입니다.

```text
[<side>] [E<code>] cannot <action>: <reason> (<detail>)    service 응답, ~/home 결과, configure·activate 실패 log
[E<code>] <event> (<detail>)                               SDK가 log에 남기는 줄
```

| 나타나는 곳 | 내용 |
|---|---|
| `~/run`·`~/stop`·`~/clear_fault`·`~/get_tactile_bias` service 응답 | `success` 값이 `False`이고 `message` 값이 첫째 모양 |
| `~/home` action의 result | `success` 값이 `false`이고 `message` 값이 첫째 모양, `error_code` 값이 error code의 숫자 |
| `~/set_tactile_bias`·`~/reset_tactile_bias` service 응답 | `success` 값이 `False`. 원인은 log에 둘째 모양으로 기록 |
| `ros2 launch` 터미널과 `/rosout` topic | hardware component의 configure(연결)·activate(제어 시작) 실패는 첫째 모양, SDK가 남기는 줄은 둘째 모양 |
| `hand_diagnostics` topic의 `error_code` 필드 | `Faulted` 상태로 만든 원인의 error code. `Faulted`가 아니면 `0` |

log의 logger 이름은 hardware component의 이름(`left_hand_control`·`right_hand_control`)이므로, SDK가 남기는 줄도 logger
이름으로 어느 로봇 핸드인지 구분합니다.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E305] cannot connect hand: CAN interface 'can0' is down
[ros2_control_node-1] [FATAL] [<time>] [left_hand_control]: [E403] communication lost (no <frames>)
```

- 아래 error code별 메시지는 `[<side>]`를 빼고 error code부터 적습니다.
- error code마다 원인·상태·조치를 적고, 호출마다 다르면 "`~/stop` service가 실패한 경우"처럼 나눠 적습니다.
- SDK가 같은 거부를 반복하면 같은 error code의 줄은 10 s에 한 번만 남고, 그 사이에 남지 않은 횟수가
  `(<n> more since the last line)`으로 붙습니다.

### 1.2 Error code 범위

백의 자리가 원인을 확인할 곳을 나타냅니다.

| error code | 확인할 곳 |
|---|---|
| E1xx | launch 인자나 명령 값의 오류 |
| E2xx | 호출 순서. 현재 lifecycle에서 허용되지 않는 호출 |
| E3xx | PC의 CAN 설정. CAN interface 열기 실패 |
| E4xx | 통신. 로봇 핸드 데이터의 수신 중단이나 송신 실패 |
| E5xx | Actuator. 무응답, 오류 보고, 요청한 상태에 도달 실패 |
| E6xx | SDK의 제어·통신 루프 |
| E9xx | 예상하지 못한 오류. SDK 내부 오류 |

error code별 조치로 해결되지 않거나 같은 오류가 반복되면 [17.1 로그](17_troubleshooting.md#1-로그)를 첨부해
문의해 주십시오. SDK 내부 오류라고 적힌 error code와 이 문서에 없는 error code는 바로 문의해 주십시오.

### 1.3 Faulted에서 거부된 호출

`lifecycle` 필드가 `3`(`Faulted`)이면 hardware node의 호출 중에서는 `~/clear_fault` service만 허용됩니다. `~/run`·`~/stop`
service와 `~/home` action은 로봇 핸드를 `Faulted` 상태로 만든 사건의 error code로 거부됩니다. `~/set_tactile_bias`·
`~/reset_tactile_bias` service도 거부되며, 같은 메시지가 log에 남습니다. `~/get_tactile_bias` service는 `Faulted`
상태에서도 응답합니다.

```text
[E<code>] cannot <action>: hand faulted (<event>)
```

- 원인: error code와 괄호 안은 `Faulted` 상태로 만든 사건입니다. 같은 error code가 `hand_diagnostics` topic의 `error_code` 필드에 있습니다
- 상태: `Faulted`로 남습니다
- 조치: `E<code>` error code의 조치를 따른 뒤 [8.5 Faulted와 복구](08_hand_operation.md#5-faulted와-복구)대로 `~/clear_fault` service를 호출합니다

| `<event>` | error code |
|---|---|
| `another master commanding this hand` | [E307](#4-e3xx-can-설정) |
| `stop not confirmed` | [E402](#5-e4xx-통신) |
| `communication lost` | [E403](#5-e4xx-통신) |
| `CAN TX failed` | [E404](#5-e4xx-통신) |
| `stop timed out` | [E505](#6-e5xx-actuator) |
| `actuator errors not cleared: <list>` | [E506](#6-e5xx-actuator) |
| `actuator error limit reached: <list>` | [E507](#6-e5xx-actuator) |
| `control loop terminated` | [E602](#7-e6xx-제어통신-루프) |
| `fault clear failed` | 실패한 `~/clear_fault` service의 error code(E3xx·E401·E501 등) |

`<list>`는 `2 OverCurrentError`처럼 actuator 인덱스와 오류 이름을 쉼표로 이은 값입니다. 원인이 기록되지
않은 `Faulted` 상태에서는 E902와 괄호 없는 `hand faulted`로 거부됩니다. E902는 SDK 내부 오류입니다.

> [!WARNING]
> `Faulted` 상태에서는 `~/stop` service도 거부됩니다. 로봇 핸드가 움직이고 있으면 전원을 차단하십시오.

## 2. E1xx 인자와 설정

E1xx로 실패한 호출은 상태를 변경하지 않습니다. launch 인자나 명령 값을 고쳐 다시 실행하거나 호출하십시오.

---

```text
[E104] cannot run hand: connection mode is tactile only
[E104] cannot home hand: connection mode is tactile only
```

- 원인: `connection_mode` launch 인자가 `tactile_only`인 로봇 핸드에서 `~/run` service나 `~/home` action을 호출함
- 조치: actuator를 제어하려면 `connection_mode` launch 인자를 `tactile_included`나 `tactile_excluded`로 주고 `ros2 launch`를 다시 실행합니다([7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록))

```text
[E111] cannot connect hand: hand_model is <configured>, the hand reports <reported>
```

- 원인: 로봇 핸드가 알려 준 모델이 `{side}_hand_model` launch 인자와 다름
- 상태: hardware component의 configure가 실패하고 연결이 끊깁니다
- 조치: `{side}_hand_model` launch 인자를 로봇 핸드의 모델(`gen2`·`gen2b`)로 주고 `ros2 launch`를 다시 실행합니다

```text
[E112] cannot set command: target contains NaN/Inf or a value out of range
```

- 원인: `{side}_actuator_position_controller`에 `int32` 범위 밖의 명령 값을 발행함
- 상태: 그 명령은 적용되지 않고 직전 명령이 계속 송신됩니다. `hand_diagnostics` topic의 `rejected_command_count` 필드가 1 증가하고, log에는 warn level로 남습니다
- 조치: 명령 값을 `int32` 범위 안에서 발행합니다([9.3 명령 message](09_commands.md#3-명령-message))

## 3. E2xx 호출 순서

현재 상태에서 할 수 없는 호출입니다. E2xx로 실패한 호출은 상태를 변경하지 않습니다. 현재 lifecycle은
`hand_diagnostics` topic의 `lifecycle` 필드로 확인하고, 상태별로 허용되는 호출은
[8.2 Service와 action](08_hand_operation.md#2-service와-action)의 표를 보십시오.

---

```text
[E206] cannot clear fault: running
```

- 원인: `Running` 상태에서 `~/clear_fault` service를 호출함
- 조치: `~/stop` service로 `Connected` 상태가 된 뒤 호출합니다

## 4. E3xx CAN 설정

E3xx는 hardware component의 configure나 `Faulted` 상태에서 호출한 `~/clear_fault` service가 CAN interface를 열지
못했을 때 나옵니다. E307은 `~/run` service와 `~/home` action, 명령을 송신하는 중에도 나오며, 해당 항목에 따로
적었습니다.

- configure가 실패한 경우: `ros2 launch` 터미널에 ERROR로 남고 hardware component가 `active` 상태가 되지 않습니다. 원인을
  해결한 뒤 `ros2 launch`를 다시 실행합니다([17.3.2 Hardware component가 active 상태가 되지 않음](17_troubleshooting.md#32-hardware-component가-active-상태가-되지-않음)).
- `~/clear_fault` service가 실패한 경우: 이 error code를 원인으로 한 `Faulted` 상태로 남고, 메시지는 `cannot clear fault`로
  시작합니다. 원인을 해결한 뒤 `~/clear_fault` service를 다시 호출합니다. `~/clear_fault` service는 실행할 때 준
  interface 이름으로 다시 연결합니다.

---

```text
[E301] cannot connect hand: CAN interface '<name>' not found
```

- 원인: `<name>` 이름의 네트워크 interface가 없음. 이름이 틀렸거나 USB to CAN FD adapter가 연결되어 있지 않은 경우입니다
- 조치: `ip link`로 이름을 확인하고 그 이름을 `{side}_hand_interface` launch 인자로 주어 `ros2 launch`를 다시 실행합니다. adapter를 다시 꽂아 이름이 바뀐 경우도 같습니다([17.3.2 Hardware component가 active 상태가 되지 않음](17_troubleshooting.md#32-hardware-component가-active-상태가-되지-않음))

```text
[E302] cannot connect hand: permission denied opening CAN socket on '<name>'
```

- 원인: OS가 CAN socket을 열지 못하게 막음. CAN socket을 여는 데에는 root 권한이 필요하지 않으므로, process를 실행하는 환경(container, AppArmor·SELinux 같은 보안 정책)이 막는 경우입니다
- 조치: 실행 환경이 CAN socket을 허용하는지 확인합니다

```text
[E303] cannot connect hand: CAN not supported by the kernel
```

- 원인: kernel의 CAN 모듈(`can`, `can_raw`)을 load하지 못함
- 조치: `sudo modprobe can can_raw`를 실행합니다. 직접 빌드한 kernel이면 [3.2.5 커널 빌드 옵션 설정](03_real_time_kernel_setup.md#25-커널-빌드-옵션-설정)의 `CONFIG_CAN`·`CONFIG_CAN_RAW`를 확인합니다

```text
[E304] cannot connect hand: kernel or interface '<name>' is not configured for CAN-FD (CAN_RAW_FD_FRAMES)
```

- 원인: kernel이 CAN socket의 CAN FD 옵션(`CAN_RAW_FD_FRAMES`)을 허용하지 않음
- 조치: [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)의 명령어로 interface가 CAN FD(`<FD>`)로 설정되어 있는지 확인합니다

```text
[E305] cannot connect hand: CAN interface '<name>' is down
```

- 원인: interface가 DOWN 상태
- 조치: [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 절차로 interface를 `up` 상태로 전환합니다

```text
[E306] cannot connect hand: CAN interface '<name>' could not be opened (<reason>)
```

- 원인: E301~E305가 아닌 이유로 interface를 열지 못함. `<reason>`은 OS가 반환한 오류 설명입니다
- 조치: [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 절차로 interface를 다시 `up` 상태로 전환합니다

```text
[E307] cannot connect hand: another master is commanding this hand on <name>
[E307] cannot run hand: another master is commanding this hand on <name>
[E307] cannot home hand: another master is commanding this hand on <name>
```

- 원인: 다른 프로그램이 이 로봇 핸드에 명령을 송신하고 있음. 같은 컴퓨터의 프로그램일 수도 있고, 같은 CAN bus에 연결된 다른 컴퓨터일 수도 있습니다. `~/run` service와 `~/home` action은 직전 150 ms 안에 다른 프로그램의 명령이 들어왔으면 거부됩니다
- 상태: `lifecycle` 값은 호출 전 상태로 남습니다
- 조치: 다른 프로그램을 끝내고 `ros2 launch`를 다시 실행하거나 실패한 호출을 다시 합니다

```text
[E307] hand faulted (another master commanding this hand)
```

- 원인: SDK가 이 로봇 핸드에 명령을 송신하는 동안(`Running` 상태, homing, stop, fault 해제 중) 다른 프로그램의 명령이 들어옴. 이 줄은 SDK가 그 순간에 log에 FATAL로 남기는 줄입니다
- 상태: `Faulted`가 되고 `error_code` 필드 값은 `307`입니다. 그때 결과를 기다리던 `~/home`·`~/stop`·`~/clear_fault`는 `cannot home hand: hand faulted (another master commanding this hand)`처럼 자기 동작 이름으로 시작하는 메시지를 반환합니다
- 조치: 다른 프로그램을 끝내고 `~/clear_fault` service를 호출합니다

## 5. E4xx 통신

E4xx는 PC와 로봇 핸드 사이의 통신이 끊겼다는 뜻입니다. 먼저 다음을 확인하십시오.

1. 로봇 핸드 전원이 켜져 있는지
2. CAN cable이 연결되어 있는지
3. [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)의 명령어로 interface가 CAN FD(`<FD>`)로 설정되어 있는지. 아니면 [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)대로 다시 `up` 상태로 전환
4. `{side}_hand_interface` launch 인자로 지정한 interface에 그 쪽 로봇 핸드가 연결되어 있는지. SDK는 hardware component의 `hand_side` 필드로 지정한 쪽의 데이터만 수신합니다([17.3.2 Hardware component가 active 상태가 되지 않음](17_troubleshooting.md#32-hardware-component가-active-상태가-되지-않음))

통신을 복구한 뒤 error code별로 적힌 호출을 다시 하십시오. 확인하는 절차는
[17.3.2 Hardware component가 active 상태가 되지 않음](17_troubleshooting.md#32-hardware-component가-active-상태가-되지-않음)에 있습니다.

> [!WARNING]
> 통신이 끊긴 동안에는 SDK가 stop을 송신할 수 없으므로, 로봇 핸드 전원이 켜져 있으면 actuator가
> 마지막으로 수신한 명령을 유지합니다.

---

```text
[E401] cannot connect hand: no data received from <name> within 10 s
[E401] cannot connect hand: no <frames> frames from <name> within 10 s
```

- 원인: hardware component의 configure가 10 s 안에 필요한 데이터를 수신하지 못함. 첫 줄은 이 로봇 핸드의 데이터를 하나도 수신하지 못한 경우, 둘째 줄은 일부만 수신한 경우이고 `<frames>`는 오지 않은 데이터의 종류 이름과 CAN ID입니다. 필요한 데이터는 `connection_mode`·`tactile_safety_policy` launch 인자 값에 따라 다릅니다
- configure가 실패한 경우: 원인을 해결한 뒤 `ros2 launch`를 다시 실행합니다
- `~/clear_fault` service가 실패한 경우: 메시지는 `cannot clear fault`로 시작하고, `lifecycle` 값은 이 error code를 원인으로 한 `Faulted`로 남습니다. `~/clear_fault` service를 다시 호출합니다
- tactile 센서가 없거나 끈 로봇 핸드: `connection_mode:=tactile_excluded`로 실행하거나 `tactile_safety_policy`를 기본값 `loose_safe`로 둡니다([8.4 안전 정책](08_hand_operation.md#4-안전-정책))

```text
[E402] cannot stop hand: stop not confirmed (CAN communication failed)
[E402] hand faulted (stop not confirmed)
```

- 원인: SDK가 stop을 보냈지만 통신이 실패해 1000 ms 안에 확인하지 못함. 둘째 줄은 SDK가 같은 순간에 log에 FATAL로 남기는 줄입니다
- 상태: `Faulted`가 되고 `error_code` 필드 값은 `402`입니다. 확인하지 못한 actuator의 `issue`는 `4`(`ISSUE_STOP_UNCONFIRMED`)입니다
- `~/stop` service가 실패한 경우: 응답의 `message` 값이 위 메시지입니다. 통신을 복구한 뒤 `~/clear_fault` service를 호출하고, 바로 복구할 수 없으면 로봇 핸드 전원을 내립니다
- `ros2 launch`를 종료할 때 실패한 경우: log에 `cannot stop hand`나 `cannot disconnect hand`로 시작하는 같은 메시지가 남습니다. 로봇 핸드 전원을 내립니다
- `~/run` service와 `~/home` action이 실패해 SDK가 송신한 stop을 확인하지 못한 경우: 원래 실패 메시지 뒤에 `, then stop not confirmed (CAN communication failed)`가 붙고 error code는 E402입니다

```text
[E403] communication lost (no <frames>)
```

- 원인: 제어·통신 루프가 actuator 데이터 한 종류를 100 ms 동안 수신하지 못해 `lifecycle` 값을 `Faulted`로 바꿈. `Connected`와 `Running` 모두에서 일어납니다. `<frames>`는 수신이 끊긴 데이터의 종류 이름과 CAN ID입니다. `tactile_safety_policy` launch 인자가 `strict_safe`이면 `Running`에서 tactile 데이터 수신이 끊겨도 SDK가 같은 줄을 남깁니다
- 상태: `Faulted`이고 `error_code` 필드 값은 `403`입니다
- 조치: 통신을 복구한 뒤 `~/clear_fault` service를 호출합니다

log 줄의 `no <frames>` 뒤에 `, last RX error: conflicting command`가 붙으면, 연결한 뒤 다른 프로그램이 같은
로봇 핸드에 명령을 송신한 적이 있다는 뜻입니다. 그 프로그램을 끝낸 뒤 `~/clear_fault` service를 호출하십시오.

```text
[E403] cannot <action>: tactile frames lost (<frames>)
```

- 원인: `connection_mode` launch 인자가 `tactile_included`이고 `tactile_safety_policy` launch 인자가 `safe`나 `strict_safe`일 때 `~/run` service나 `~/home` action을 호출했는데 tactile 데이터 수신이 끊겨 있음
- 상태: 호출은 상태를 변경하지 않고 lifecycle은 `Connected`로 남습니다
- 조치: tactile 센서 연결을 확인한 뒤 다시 호출합니다. tactile 데이터 없이 운전하려면 `tactile_safety_policy`를 기본값 `loose_safe`로 둡니다

```text
[E404] CAN TX failed (errno <number>: <text>)
```

- 원인: 송신이 실패해 제어·통신 루프가 `lifecycle` 값을 `Faulted`로 바꿈. `(errno …)`는 OS가 반환한 오류이고 없을 수도 있습니다
- 상태: `Faulted`이고 `error_code` 필드 값은 `404`입니다. SDK는 이 뒤로 로봇 핸드에 아무것도 송신하지 않습니다
- 조치: 통신을 복구한 뒤 `~/clear_fault` service를 호출합니다

## 6. E5xx Actuator

E5xx는 통신은 정상이지만 actuator가 응답하지 않거나, 오류를 보고하거나, 요청을 끝내지 못했을 때 나옵니다.
`hand_diagnostics` topic의 `actuator_health` 필드에서 actuator마다의 `issue`와 `actuator_error_code`를
확인하고([16.9 Actuator error code와 issue](#9-actuator-error-code와-issue)), error code별로 적힌 호출을 다시 하십시오.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field actuator_health
```

실행 직후 hardware component의 activate가 E5xx로 실패하면 hardware component가 `active` 상태가 되지 않습니다. 원인을
해결한 뒤 `ros2 launch`를 다시 실행합니다.

---

```text
[E501] cannot <action>: actuators not responding (<list>)
```

- 원인: `~/run`·`~/clear_fault` service나 `~/home` action을 호출했는데, 연결 뒤 1 s가 지나도 데이터를 한 번도 송신하지 않은 actuator가 있음. `<list>`는 그 actuator 인덱스이고, 그 actuator의 `issue`는 `1`(`ISSUE_NO_RESPONSE`)입니다
- 상태: 호출은 상태를 변경하지 않습니다. `~/clear_fault` service가 `Faulted`에서 실패하면 이 error code를 원인으로 한 `Faulted`로 남습니다
- 조치: 로봇 핸드 전원을 켠 직후라면 잠시 뒤 다시 호출합니다. 고장 난 actuator를 빼고 사용하려면 그 actuator 인덱스를 `{side}_hand_disabled_actuators` launch 인자로 주고 `ros2 launch`를 다시 실행합니다

```text
[E502] cannot <action>: actuator errors (<list>)
```

- 원인: `~/run` service나 `~/home` action을 호출했는데, `actuator_safety_policy` launch 인자가 허용하지 않는 오류를 보고한 actuator가 있음([8.4 안전 정책](08_hand_operation.md#4-안전-정책)). `<list>`는 actuator 인덱스와 오류 이름입니다
- 상태: 호출은 상태를 변경하지 않고 lifecycle은 `Connected`로 남습니다
- 조치: 원인을 해결한 뒤 `~/clear_fault` service로 오류를 해제하고 다시 호출합니다

```text
[E503] cannot run hand: actuators did not reach operation enabled within 4000 ms
```

- 원인: 오류가 없는 actuator가 4000 ms 안에 모두 enable되지 않음. enable되지 않은 actuator의 `issue`는 `2`(`ISSUE_ENABLE_TIMEOUT`)입니다
- 상태: SDK가 stop을 확인한 뒤 `Connected`가 됩니다
- 조치: `~/run` service를 다시 호출합니다

```text
[E504] homing failed at (<k>/6) <step>: <reason> (actuators <list>)
[E504] cannot home hand: homing failed at (<k>/6) <step> (actuators <list>)
```

- 원인: homing이 한 단계를 끝내지 못함. 첫 줄은 warn level log 줄, 둘째 줄은 `~/home` action의 result와 `~/run` service 응답에 담기는 메시지입니다. `<list>`는 실패한 actuator 인덱스이고, 그 actuator의 `issue`에 실패한 단계가 남습니다(아래 표)
- 상태: `homing_state` 값이 `3`(`Failed`)이 되고, SDK가 stop을 확인한 뒤 `Connected`가 됩니다
- 조치: 원인을 해결한 뒤 `~/home` action을 다시 호출합니다. 응답하지 않는 actuator는 `{side}_hand_disabled_actuators` launch 인자로 주고 `ros2 launch`를 다시 실행합니다

| `<step>` | `<reason>` | `issue` |
|---|---|---|
| `(1/6) Enable` | `actuators did not reach operation enabled` | `5`(`ISSUE_HOMING_ENABLE_TIMEOUT`) |
| `(2/6) Disable` | `actuators did not leave operation enabled` | `6`(`ISSUE_HOMING_DISABLE_TIMEOUT`) |
| `(3/6) ReEnable` | `actuators did not re-enable with the homing flag cleared` | `7`(`ISSUE_HOMING_RE_ENABLE_TIMEOUT`) |
| `(6/6) SetHome` | `actuators reported a homing error` | `8`(`ISSUE_HOMING_SET_HOME_ERROR`) |
| `(6/6) SetHome` | `actuators did not finish setting home` | `9`(`ISSUE_HOMING_SET_HOME_TIMEOUT`) |

```text
[E505] cannot stop hand: actuators did not stop within 1000 ms
[E505] hand faulted (stop timed out)
```

- 원인: 통신은 정상이지만 actuator가 1000 ms 안에 stop 상태가 되지 않음. 둘째 줄은 SDK가 같은 순간에 log에 FATAL로 남기는 줄입니다
- 상태: `Faulted`가 되고 `error_code` 필드 값은 `505`입니다. 확인하지 못한 actuator의 `issue`는 `4`(`ISSUE_STOP_UNCONFIRMED`)입니다
- `~/stop` service가 실패한 경우: 응답의 `message` 값이 위 메시지입니다. `~/clear_fault` service를 호출하거나 로봇 핸드 전원을 내립니다
- `ros2 launch`를 종료할 때 실패한 경우: log에 `cannot stop hand`나 `cannot disconnect hand`로 시작하는 같은 메시지가 남습니다. 로봇 핸드 전원을 내립니다
- `~/run` service와 `~/home` action이 실패해 SDK가 stop을 송신했지만 actuator가 1000 ms 안에 stop 상태가 되지 않은 경우: 원래 실패 메시지 뒤에 `, then actuators did not stop within 1000 ms`가 붙고 error code는 E505입니다

> [!WARNING]
> stop을 확인하지 못한 채 끝나면 로봇 핸드가 마지막 명령을 그대로 유지할 수 있습니다.

```text
[E506] actuator errors not cleared in time, <n> actuator(s):
actuator <index> <error> for <ms> ms
```

- 원인: `Running` 상태에서 actuator가 오류를 보고하거나 오류 없이 enable이 풀린 뒤, 제한 시간 안에 오류가 해제되고 다시 enable되지 않음. 제한 시간은 100 ms이고, `actuator_safety_policy` launch 인자가 `safe`일 때의 `UnderVoltageError`만 1000 ms입니다. FATAL 줄 아래에 오류가 해제되지 않은 actuator가 한 줄씩 붙습니다
- 상태: `Faulted`이고 `error_code` 필드 값은 `506`입니다. 그 actuator의 `issue`는 `10`(`ISSUE_ERROR_CLEAR_FAILED`)입니다
- 조치: 원인을 해결한 뒤 `~/clear_fault` service를 호출합니다

```text
[E506] cannot clear fault: actuator errors not cleared (<list>)
```

- 원인: `~/clear_fault` service가 1 s 안에 actuator 오류를 해제하지 못함. `actuator_safety_policy` launch 인자가 허용하는 오류만 남았으면 warn 줄을 남기고 성공합니다
- 상태: `Connected`에서 호출했으면 `Connected`로, `Faulted`에서 호출했으면 이 error code를 원인으로 한 `Faulted`로 남습니다. 남은 actuator의 `issue`는 `10`(`ISSUE_ERROR_CLEAR_FAILED`)입니다
- 조치: 오류 원인을 해결한 뒤 `~/clear_fault` service를 다시 호출합니다

```text
[E507] actuator error limit reached (3 of 3), <n> actuator(s) in error:
actuator <index> <error>
```

- 원인: `Running` 상태에서 센 actuator 오류가 이번 운전에서 3번째가 됨. 새로 보고된 오류와, 오류 없이 enable이 풀린 것(`EnableLost`)을 각각 1번으로 셉니다. `actuator_safety_policy` launch 인자가 `safe`이면 `UnderVoltageError`는 세지 않습니다
- 상태: `Faulted`이고 `error_code` 필드 값은 `507`입니다. 3번째 오류가 생긴 순간 오류 상태인 actuator의 `issue`는 `3`(`ISSUE_ERROR_LIMIT_REACHED`)입니다
- 조치: 원인을 해결한 뒤 `~/clear_fault` service를 호출합니다. 횟수는 `~/run` service나 `~/home` action으로 운전을 시작할 때마다 0부터 셉니다

## 7. E6xx 제어·통신 루프

```text
[E601] cannot connect hand: failed to start SDK threads (<reason>)
```

- 원인: SDK의 스레드를 만들지 못함. `<reason>`은 OS가 반환한 오류입니다
- configure가 실패한 경우: process의 스레드·메모리 한도를 확인한 뒤 `ros2 launch`를 다시 실행합니다
- `~/clear_fault` service가 실패한 경우: 메시지는 `cannot clear fault`로 시작하고, `lifecycle` 값은 이 error code를 원인으로 한 `Faulted`로 남습니다. process의 스레드·메모리 한도를 확인한 뒤 `~/clear_fault` service를 다시 호출합니다

```text
[E602] control loop terminated, stop sent without confirmation (<reason>)
```

- 원인: 제어·통신 루프가 예외로 끝남. SDK 내부 오류입니다
- 상태: `Faulted`이고 `error_code` 필드 값은 `602`입니다. SDK는 stop을 송신하지만 확인하지는 못합니다
- 조치: `~/clear_fault` service를 호출합니다

## 8. E9xx 예상하지 못한 오류

```text
[E901] cannot <action>: unexpected failure (<detail>)
```

- 원인: 분류되지 않은 예외. SDK 내부 오류입니다. `<action>`은 실패한 호출이고, `<detail>`은 예외의 내용입니다. 내용을 알 수 없으면 `unknown exception`으로 적힙니다
- 상태: `~/set_tactile_bias`·`~/reset_tactile_bias` service는 `success` 값이 `False`이고 이 메시지를 warn level log로 남깁니다

```text
[E902] cannot <action>: <reason>
```

- 원인: SDK 내부 상태가 예상과 다름. SDK 내부 오류입니다. 원인이 기록되지 않은 `Faulted` 상태에서는 `<reason>`이 괄호 없는 `hand faulted`입니다

## 9. Actuator error code와 issue

`hand_diagnostics` topic의 `actuator_health` 필드는 actuator마다 `issue`·`actuator_error_code` 필드를 갖습니다.
배열 순서는 [1.2.3 액추에이터](01_specification.md#23-액추에이터)의 actuator 인덱스와 같습니다.

### 9.1 Actuator error code

`actuator_error_code` 필드는 actuator가 지금 보고하는 오류의 코드이고, `0`이면 그 actuator에 오류가 없습니다. 오류가
생기면 SDK가 `actuator <index> <name> (0x<code>)` warn 줄을 남깁니다. `ros2 topic echo`는 이 값을 10진수로 출력합니다.

| 이름 | 코드 | `ros2 topic echo` 출력 |
|---|---|---|
| `OverCurrentError` | `0x2310` | `8976` |
| `OverVoltageError` | `0x3210` | `12816` |
| `UnderVoltageError` | `0x3220` | `12832` |
| `OverTemperatureError` | `0x4210` | `16912` |
| `CurrentDetectionError` | `0x5210` | `21008` |
| `SpeedError` | `0x7310` | `29456` |
| `CommunicationError` | `0x7500` | `29952` |
| `FollowingError` | `0x8611` | `34321` |
| `HallSensorError` | `0xFF01` | `65281` |
| `OverLoadError` | `0xFF02` | `65282` |
| `PositiveLimitSwitchError` | `0xFF03` | `65283` |
| `NegativeLimitSwitchError` | `0xFF04` | `65284` |
| `EmergencySwitchError` | `0xFF05` | `65285` |
| `Sto1Error` | `0xFF06` | `65286` |
| `Sto2Error` | `0xFF07` | `65287` |
| `SerialEncoderChannelAError` | `0xFF24` | `65316` |
| `SerialEncoderChannelADisconnectedError` | `0xFF25` | `65317` |
| `SerialEncoderChannelBError` | `0xFF26` | `65318` |
| `SerialEncoderChannelBDisconnectedError` | `0xFF27` | `65319` |

표에 없는 값은 actuator가 송신한 코드 그대로이고, log 줄에는 `Unknown (0x<code>)`로 기록됩니다.

### 9.2 Actuator issue

`issue` 필드는 SDK가 그 actuator에 대해 기록한 문제이고, 값은
[`aidin_hand2_msgs/ActuatorHealth`](../../aidin_hand2_msgs/msg/ActuatorHealth.msg) message의 `ISSUE_*` 상수입니다.
`0`(`ISSUE_NONE`)이면 기록된 문제가 없습니다.

| 값 | 기록되는 때 | error code |
|---|---|---|
| `1`(`ISSUE_NO_RESPONSE`) | 연결 뒤 1 s가 지나도 데이터를 한 번도 송신하지 않은 경우 | [E501](#6-e5xx-actuator) |
| `2`(`ISSUE_ENABLE_TIMEOUT`) | `~/run`이 4 s 안에 enable시키지 못한 경우 | [E503](#6-e5xx-actuator) |
| `3`(`ISSUE_ERROR_LIMIT_REACHED`) | 운전 중 오류 횟수가 한도에 닿은 순간 오류 상태였던 경우 | [E507](#6-e5xx-actuator) |
| `4`(`ISSUE_STOP_UNCONFIRMED`) | stop을 확인해 주지 않은 경우 | [E402](#5-e4xx-통신)·[E505](#6-e5xx-actuator) |
| `5`·`6`·`7`(`ISSUE_HOMING_ENABLE_TIMEOUT`·`ISSUE_HOMING_DISABLE_TIMEOUT`·`ISSUE_HOMING_RE_ENABLE_TIMEOUT`) | homing 1~3단계가 제한 시간 안에 끝나지 않은 경우 | [E504](#6-e5xx-actuator) |
| `8`·`9`(`ISSUE_HOMING_SET_HOME_ERROR`·`ISSUE_HOMING_SET_HOME_TIMEOUT`) | homing 6단계에서 오류를 보고했거나 제한 시간 안에 끝나지 않은 경우 | [E504](#6-e5xx-actuator) |
| `10`(`ISSUE_ERROR_CLEAR_FAILED`) | 운전 중 제한 시간 안에, 또는 `~/clear_fault`가 오류를 해제하지 못한 경우 | [E506](#6-e5xx-actuator) |
