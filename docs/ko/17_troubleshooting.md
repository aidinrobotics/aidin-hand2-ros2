[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/17_troubleshooting.md) | 한국어

# 문제 해결

빌드·실행·제어 중 나타나는 메시지로 원인을 찾아 조치합니다. `[E401]`처럼 error code가 붙은 메시지는
[16. 오류 메시지와 조치](16_error_messages.md)에서 찾습니다. 목차에서 겪고 있는 증상을 선택하십시오.

명령을 발행해도 움직이지 않는 것처럼 메시지 없이 나타나는 증상은 원인이 여러 가지입니다. 명령이 적용되는 조건 3가지
([9.3 명령 message](09_commands.md#3-명령-message))와 `hand_diagnostics` topic의 값([8.3 Diagnostics](08_hand_operation.md#3-diagnostics))으로
확인합니다.

예시는 왼손과 `can0`를 기준으로 합니다. 실행 상태를 조회하는 명령어는 `ros2 launch`를 실행한 터미널이 아닌 다른 터미널에서,
ROS 2와 워크스페이스 환경을 적용한 뒤 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

## 목차

&nbsp;&nbsp;[**1. 로그**](#1-로그)<br>
&nbsp;&nbsp;[**2. 빌드와 설치**](#2-빌드와-설치)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 aidin_hand2를 찾지 못함](#21-aidin_hand2를-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 sdk/install.sh가 중단됨](#22-sdkinstallsh가-중단됨)<br>
&nbsp;&nbsp;[**3. 실행**](#3-실행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 libaidin_hand2.so를 찾지 못함](#31-libaidin_hand2so를-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Hardware component가 active 상태가 되지 않음](#32-hardware-component가-active-상태가-되지-않음)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 robot_description deprecation 경고](#33-robot_description-deprecation-경고)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4 Topic은 계속 발행되지만 로봇 핸드가 멈춤](#34-topic은-계속-발행되지만-로봇-핸드가-멈춤)

## 1. 로그

`ros2 launch`는 실행할 때마다 `~/.ros/log` 폴더 아래에 시각이 이름인 폴더를 만들고, 터미널에 나온 출력을 그 안의
`launch.log` 파일에 남깁니다. SDK도 `~/.aidin_hand/log` 폴더에 실행마다 log 파일을 남기며, 파일 이름은
`ros2_control_node_`로 시작합니다. `Faulted` 상태가 된 순간의 Diagnostics 표도 이 파일에 기록됩니다.

문의할 때는 문제가 난 시각의 `launch.log` 파일과 SDK log 파일을 그대로 첨부해 주십시오. 더 자세한 log가 필요하면 `log_level`
launch 인자를 `debug`로 주고 다시 실행합니다([7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)).

## 2. 빌드와 설치

### 2.1 aidin_hand2를 찾지 못함

```text
Could not find a package configuration file provided by "aidin_hand2"
```

```text
Could not find a configuration file for package "aidin_hand2" that is
compatible with requested version "1.0".
```

첫 문구는 `/usr/local`에 SDK가 없는 경우이고, 둘째 문구는 설치된 SDK가 1.x가 아닌 경우입니다.
설치된 SDK의 버전을 확인합니다.

```bash
grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake
```

| 결과 | 조치 |
|---|---|
| `No such file or directory` | [5.2 SDK 설치](05_installation.md#2-sdk-설치)대로 `sudo ./sdk/install.sh`를 실행합니다 |
| `1.`로 시작하지 않는 버전 | wrapper 저장소 root에서 `sudo ./sdk/install.sh --force`로 저장소에 포함된 SDK를 설치합니다 |

설치한 뒤 `colcon build`를 다시 실행합니다.

### 2.2 sdk/install.sh가 중단됨

`sudo ./sdk/install.sh`가 설치하지 않고 끝나면 마지막 줄로 원인을 확인합니다.

| 문구 | 조치 |
|---|---|
| `Run with sudo: sudo ./sdk/install.sh` | `sudo`를 붙여 다시 실행합니다 |
| `SDK <installed> in /usr/local is newer than <bundled>. Run with --force to replace it.` | 설치된 SDK가 1.x이면 그대로 사용합니다. 2.0 이상이면 `--force`를 붙여 다시 실행합니다 |
| `No SDK for <arch> in <dir>, only for x86_64 and aarch64` | 저장소에는 x86_64·aarch64용 SDK만 있습니다. [5.5 직접 빌드한 SDK 사용](05_installation.md#5-직접-빌드한-sdk-사용)대로 SDK를 빌드해 설치합니다 |
| `Usage: sudo ./sdk/install.sh [--force]` | `sdk/install.sh`는 `--force` 인자 하나만 입력받습니다 |

## 3. 실행

### 3.1 libaidin_hand2.so를 찾지 못함

```text
libaidin_hand2.so.1: cannot open shared object file: No such file or directory
```

빌드는 통과했는데 실행할 때 SDK 라이브러리를 찾지 못하는 경우입니다. 라이브러리 등록을 확인합니다.

```bash
ldconfig -p | grep aidin_hand2          # libaidin_hand2.so.1로 시작하는 줄이 나와야 합니다
```

줄이 없으면 [5.2 SDK 설치](05_installation.md#2-sdk-설치)대로 `sudo ./sdk/install.sh`를 다시
실행합니다. `sdk/install.sh`가 라이브러리 등록까지 합니다.

wrapper가 적재하는 파일은 `ldd`로 확인합니다.

```bash
ldd ~/your_ws/install/aidin_hand2_hardware/lib/libaidin_hand2_hardware.so | grep aidin_hand2
```

`/usr/local/lib/libaidin_hand2.so.1`이 아닌 경로가 나오면 `LD_LIBRARY_PATH`에 옛 SDK 경로가 남아 있는
것입니다. [5.2 SDK 설치](05_installation.md#2-sdk-설치)의 안내대로 옛 SDK와 `LD_LIBRARY_PATH` 설정을 지웁니다.

### 3.2 Hardware component가 active 상태가 되지 않음

실행 직후 hardware component가 `active` 상태가 되지 않고 `ros2 launch` 터미널에 error code가 붙은 줄이 ERROR로
남는 경우입니다. hardware component는 configure될 때 로봇 핸드에 연결하고, activate될 때 제어를 시작합니다.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E305] cannot connect hand: CAN interface 'can0' is down
```

```bash
ros2 control list_hardware_components
```

error code의 백의 자리로 점검 대상을 나눕니다.

| error code | 의미 | 조치 |
|---|---|---|
| E3xx | CAN interface를 열지 못한 경우 | 아래 CAN 연결 확인의 `can0` 상태를 점검합니다 |
| E4xx | 로봇 핸드와 통신하지 못한 경우 | 로봇 핸드 전원을 확인하고 아래 CAN 연결 확인의 데이터 수신을 점검합니다 |
| 그 밖의 error code | error code마다 다름 | [16. 오류 메시지와 조치](16_error_messages.md)에서 찾습니다 |

CAN 연결은 [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)의 절차로 확인합니다. `candump`는 프레임
5개를 수신하면 끝나고, 프레임이 오지 않으면 `Ctrl-C`로 종료합니다.

```bash
ip -details -statistics link show can0
candump -n 5 can0
```

`state`가 `ERROR-ACTIVE`이고 `berr-counter`가 오르지 않으며, 로봇 핸드 전원이 켜져 있을 때 `0x2xx`(왼손)
또는 `0x1xx`(오른손) 프레임이 들어오면 정상입니다. 아니면 다음 표로 조치합니다.

| 증상 | 원인 | 조치 |
|---|---|---|
| `can0`가 없거나, `DOWN` 상태이고 `<FD>`가 없는 상태 | USB to CAN FD adapter를 뺐다가 다시 꽂아 bitrate와 CAN FD 설정이 사라진 경우 | [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 다시 실행하고, [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)으로 interface 이름과 왼손·오른손 대응을 다시 확인합니다 |
| `state`가 `BUS-OFF` | bus 오류가 쌓여 CAN controller가 송수신을 멈춤 | CAN cable 연결과 termination을 점검한 뒤 [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 다시 실행합니다 |
| `state`가 `ERROR-PASSIVE`이거나 `berr-counter`가 계속 오름 | CAN cable 연결·termination·bitrate 문제 | CAN cable 연결, termination, bitrate를 점검합니다 |
| 프레임이 들어오지 않는 경우 | 로봇 핸드 전원이 꺼졌거나 CAN cable이 빠진 경우 | 전원과 CAN cable 연결을 점검합니다 |
| 다른 쪽의 ID가 들어옴(`can0`의 왼손 설정에 `0x1xx`) | interface와 로봇 핸드의 대응이 바뀜 | 아래 예시대로 확인한 대응을 launch 인자로 줍니다 |

`left_hand_interface` launch 인자로 준 interface에는 왼손이, `right_hand_interface` launch 인자로 준 interface에는 오른손이
연결되어 있어야 합니다. 기본값은 `left_hand_interface` 인자가 `can0`, `right_hand_interface` 인자가 `can1`입니다. 두 로봇 핸드가
반대로 연결되어 있거나, adapter를 다시 꽂거나 재부팅해 interface 이름이 바뀌면 configure가 다음 문구로 실패합니다.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E401] cannot connect hand: no data received from can0 within 10 s
```

`can0`와 `can1`에 `candump -n 5`를 실행해 ID를 확인하고, 확인한 대응을 launch 인자로 줍니다. 다음은 왼손이 `can1`,
오른손이 `can0`에 연결된 경우입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can1 right_hand_interface:=can0 auto_home:=false
```

원인을 해결한 뒤, configure에서 실패했으면 `ros2 launch`를 다시 실행하고, `lifecycle` 필드가 `3`(`Faulted`)이면
`~/clear_fault` service를 호출합니다. `~/clear_fault` service는 실행할 때 준 interface 이름으로 다시 연결합니다. adapter를
다시 꽂아 interface 이름이나 왼손·오른손 대응이 바뀌었으면 `ros2 launch`를 종료하고 바뀐 이름을
`{side}_hand_interface` launch 인자로 주어 다시 실행합니다. 프레임마다 500 Hz로 들어오는지는
[4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)의 명령어로 확인합니다.

### 3.3 robot_description deprecation 경고

```text
[Deprecated] Passing the robot description parameter directly to the control_manager node is deprecated. Use '~/robot_description' topic from 'robot_state_publisher' instead.
```

deprecation 경고 뒤에 hardware component와 controller가 configure·activate되면 deprecation 경고는 실패 원인이
아니므로 무시합니다.

### 3.4 Topic은 계속 발행되지만 로봇 핸드가 멈춤

broadcaster는 마지막 관측값을 같은 주기로 반복 발행하므로 topic이 계속 와도 SDK가 정지한 상태일 수
있습니다. `lifecycle` 필드와 `loop_health` 필드의 `cycles` 값으로 판단합니다. `ros2 topic echo` 명령어는 `Ctrl-C`로 종료합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics
```

`lifecycle` 값이 `3`(`Faulted`)이면 통신 오류나 제어·통신 루프 예외로 정지한 것입니다. `error_code` 필드로 원인을
확인하고 [8.5 Faulted와 복구](08_hand_operation.md#5-faulted와-복구)대로 복구합니다. `cycles` 값이 늘지 않으면
SDK의 제어·통신 루프가 멈춘 것이므로 `ros2 launch` 터미널의 log를 확인하고 문의하십시오.
