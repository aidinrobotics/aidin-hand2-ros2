[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Troubleshooting

빌드·실행·제어 중 나타나는 증상과 오류 메시지로 원인을 찾아 조치합니다.
목차에서 해당 증상을 선택하십시오. 실행 중 문제의 상태를 수집하는 방법은
[1. Collect the basics](#1-collect-the-basics)에 있습니다.

예시는 왼손과 `can0`를 기준으로 합니다. 실행 상태를 조회하는 명령은 launch를 실행한 terminal이 아닌
다른 terminal에서, ROS 2 환경과 workspace overlay를 source한 뒤 실행합니다.

## Contents

&nbsp;&nbsp;[**1. Collect the basics**](#1-collect-the-basics)<br>
&nbsp;&nbsp;[**2. Build**](#2-build)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 ament_cmake not found](#21-ament_cmake-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 aidin_hand2 not found](#22-aidin_hand2-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 rosdep fails](#23-rosdep-fails)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 sdk/install.sh stops](#24-sdkinstallsh-stops)<br>
&nbsp;&nbsp;[**3. Launch**](#3-launch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 libaidin_hand2.so not found](#31-libaidin_hand2so-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Package or launch file not found](#32-package-or-launch-file-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 robot_description deprecation warning](#33-robot_description-deprecation-warning)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4 Hardware component fails to configure](#34-hardware-component-fails-to-configure)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.5 The hands are swapped between interfaces](#35-the-hands-are-swapped-between-interfaces)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.6 The robot hand moves right after launch](#36-the-robot-hand-moves-right-after-launch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.7 GUI cannot connect to rosbridge](#37-gui-cannot-connect-to-rosbridge)<br>
&nbsp;&nbsp;[**4. Controllers**](#4-controllers)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Mode switch is rejected](#41-mode-switch-is-rejected)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 A command is published but nothing moves](#42-a-command-is-published-but-nothing-moves)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Part of a command is ignored](#43-part-of-a-command-is-ignored)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.4 A controller fails to configure](#44-a-controller-fails-to-configure)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.5 Joints move too fast](#45-joints-move-too-fast)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.6 Broadcasters missing on mock](#46-broadcasters-missing-on-mock)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.7 A command message is dropped](#47-a-command-message-is-dropped)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.8 A subscriber receives nothing](#48-a-subscriber-receives-nothing)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.9 A user controller fails to activate on mock](#49-a-user-controller-fails-to-activate-on-mock)<br>
&nbsp;&nbsp;[**5. Hardware component**](#5-hardware-component)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Service does not exist](#51-service-does-not-exist)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 home succeeds but homing_state is not Succeeded](#52-home-succeeds-but-homing_state-is-not-succeeded)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 Topics keep publishing but the robot hand has stopped](#53-topics-keep-publishing-but-the-robot-hand-has-stopped)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.4 reconnect fails](#54-reconnect-fails)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.5 stop fails](#55-stop-fails)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.6 Real-time warning](#56-real-time-warning)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.7 A setting is rejected](#57-a-setting-is-rejected)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.8 Automatic recovery does not happen](#58-automatic-recovery-does-not-happen)<br>
&nbsp;&nbsp;[**6. Communication**](#6-communication)<br>
&nbsp;&nbsp;[**7. Support bundle**](#7-support-bundle)

## 1. Collect the basics

launch가 실행 중일 때 다음 명령 중 문제와 관련된 정보를 수집합니다.
빌드에 실패했거나 해당 node가 실행되지 않았다면 실행 상태 조회 명령은 건너뜁니다.
문제가 난 시각과 실행한 launch 명령도 함께 남깁니다.

> [!WARNING]
> AIDIN Hand Gen2가 의도하지 않게 움직이면 log 수집보다 전원 차단을 먼저 하십시오. `Ctrl-C`와 네트워크
> 단절은 정지를 보장하지 않습니다.

수집 명령은 다음과 같습니다.

```bash
printenv ROS_DISTRO
ros2 doctor --report
ros2 pkg prefix aidin_hand2_bringup
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
ip -details -statistics link show can0
```

log는 launch를 실행한 terminal과 `/rosout` topic에 나옵니다. 로봇 핸드마다 hardware component의 이름
(`left_hand_control`·`right_hand_control`)이 logger 이름이며, SDK가 남기는 줄도 앞의 `[left]`·`[right]`에 따라
그 손의 logger로 나옵니다.

```bash
ros2 topic echo /rosout
```

더 자세한 log가 필요하면 `log_level` 인자를 `debug`로 주고 launch합니다. 한 손만 바꾸려면 값 앞에 logger
이름을 붙입니다. `hand_bringup.yaml`의 `log_level` 키로도 지정할 수 있습니다. 인자의 형식은
[2.1 Argument list](05_launch_and_configuration.md#21-argument-list)에 있습니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py log_level:=debug
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py log_level:=left_hand_control:=debug
```

SDK의 오류 줄과 예외 문구는 다음 형태입니다. 앞의 `[left]`·`[right]`는 어느 로봇 핸드인지를 나타내고,
`E` 뒤의 번호가 오류 번호입니다.

```text
[<side>] [E<code>] cannot <action>: <reason> (<detail>)
[<side>] [E<code>] <event> (<detail>)
```

첫 줄은 SDK 함수가 던진 예외 문구입니다. configure·activate·deactivate가 실패하면 hardware component가 이
문구를 자기 이름의 logger(`left_hand_control` 등)에 ERROR로 남기고, service가 실패하면 응답의 `message`
필드에 같은 문구를 담습니다. 둘째 줄은 통신 끊김처럼 호출과 상관없이 생긴 사건을 SDK가 남긴 것이며,
같은 손의 logger로 나옵니다. 번호별 원인과 조치는 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md)에
있습니다.

## 2. Build

build 층의 증상은 colcon이 CMake에 넘기는 환경과 설치된 SDK에서 나옵니다.

### 2.1 ament_cmake not found

```text
Could not find a package configuration file provided by "ament_cmake"
```

ROS 2 환경을 source하지 않은 shell에서 `colcon build`를 실행한 경우입니다. `AMENT_PREFIX_PATH`가 비어
있어 colcon이 CMake에 넘길 경로가 없습니다. 같은 shell에서 source한 뒤 다시 build합니다. 새 terminal마다
필요합니다.

```bash
source /opt/ros/humble/setup.bash
cd ~/your_ws
colcon build --base-paths src/aidin-hand2-ros2 --symlink-install \
  --cmake-args -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

### 2.2 aidin_hand2 not found

```text
Could not find a package configuration file provided by "aidin_hand2"

Could not find a configuration file for package "aidin_hand2" that is
compatible with requested version "0.9".
```

첫 줄은 `/usr/local`에 SDK가 없는 경우이고, 둘째 줄은 설치된 SDK의 minor가 0.9가 아닌 경우입니다.
설치된 SDK의 버전을 확인합니다.

```bash
grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake
```

- 파일이 없으면 [2. Install the SDK](03_installation.md#2-install-the-sdk)대로 `sudo ./sdk/install.sh`를
  실행합니다.
- `0.9.`로 시작하지 않는 버전이면 wrapper 저장소 root에서 `sudo ./sdk/install.sh --force`로 저장소에 담긴
  SDK를 설치합니다.

설치한 뒤 같은 명령으로 다시 빌드합니다.

### 2.3 rosdep fails

```text
ERROR: your rosdep installation has not been initialized yet. Please run: sudo rosdep init
```

rosdep이 초기화되지 않은 경우입니다. 초기화한 뒤 다시 실행합니다.

```bash
sudo rosdep init
rosdep update
```

### 2.4 sdk/install.sh stops

`sudo ./sdk/install.sh`가 설치하지 않고 멈추면 마지막 줄로 원인을 확인합니다.

| Message | Action |
|---|---|
| `Run with sudo: sudo ./sdk/install.sh` | `sudo`를 붙여 다시 실행합니다 |
| `SDK 0.9.5 in /usr/local is newer than 0.9.1. Run with --force to replace it.` | 설치된 SDK가 0.9.x이면 그대로 사용합니다. 0.10 이상이면 `--force`를 붙여 다시 실행합니다 |
| `No SDK for <arch> in <dir>, only for x86_64 and aarch64` | 이 CPU용 SDK가 저장소에 없습니다. [5. Use an SDK you built](03_installation.md#5-use-an-sdk-you-built)대로 SDK를 빌드해 설치합니다 |
| `Usage: sudo ./sdk/install.sh [--force]` | 인자는 `--force` 하나만 받습니다 |

## 3. Launch

launch 층의 증상은 overlay, plugin load, hardware component configure에서 나옵니다.

### 3.1 libaidin_hand2.so not found

```text
libaidin_hand2.so.0.9: cannot open shared object file: No such file or directory
```

빌드는 통과했는데 실행할 때 SDK 라이브러리를 찾지 못하는 경우입니다. 라이브러리 등록을 확인합니다.

```bash
ldconfig -p | grep aidin_hand2          # libaidin_hand2.so.0.9로 시작하는 줄이 나와야 합니다
```

줄이 없으면 [2. Install the SDK](03_installation.md#2-install-the-sdk)대로 `sudo ./sdk/install.sh`를 다시
실행합니다. 스크립트가 라이브러리 등록까지 합니다.

wrapper가 실제로 어느 파일을 적재하는지는 `ldd`로 확인합니다.

```bash
ldd ~/your_ws/install/aidin_hand2_hardware/lib/libaidin_hand2_hardware.so | grep aidin_hand2
```

`/usr/local/lib/libaidin_hand2.so.0.9`가 아닌 경로가 나오면 `LD_LIBRARY_PATH`에 옛 SDK 경로가 남아 있는
것입니다. [2. Install the SDK](03_installation.md#2-install-the-sdk)의 안내대로 그 SDK와 설정을 지웁니다.

### 3.2 Package or launch file not found

```text
Package 'aidin_hand2_bringup' not found
```

overlay를 source하지 않은 shell입니다. 새 terminal에서 두 setup 파일을 source합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
ros2 pkg prefix aidin_hand2_bringup
```

다른 workspace의 overlay가 같은 package 이름을 가리는 경우도 있습니다. `AMENT_PREFIX_PATH`의 순서를
확인합니다.

```bash
printf '%s\n' "$AMENT_PREFIX_PATH" | tr ':' '\n'
```

### 3.3 robot_description deprecation warning

```text
[Deprecated] Passing the robot description parameter directly to the control_manager node is deprecated. Use '~/robot_description' topic from 'robot_state_publisher' instead.
```

launch가 `robot_description`을 `ros2_control_node`의 parameter로 직접 전달하기 때문에 Humble이 내는
warning입니다. hardware component와 controller가 이어서 configure·activate되면 실패 원인이 아니므로
무시합니다.

### 3.4 Hardware component fails to configure

hardware component가 `unconfigured` 상태에 머물고 hardware component의 logger에 SDK 예외 문구가 ERROR로
남는 경우입니다. activate가 실패할 때도 같은 형태로 남습니다.

```text
[left_hand_control]: [left] [E301] cannot connect hand: CAN interface 'aidin_no_if' not found
```

오류 번호의 백의 자리가 오류 종류입니다. 종류로 점검 대상을 나눕니다.

| Code | Meaning | Check |
|---|---|---|
| E3xx | CAN interface를 열지 못함 | CAN interface 이름, `ip link`의 `UP` 여부(`DOWN`이면 E305 `CAN interface '<name>' is down`), 권한, 다른 프로그램의 점유 |
| E4xx | 로봇 핸드와 통신하지 못함 | configure의 E401은 300 ms 안에 그 손의 frame을 받지 못한 경우, activate의 E402는 enable을 기다리는 동안 통신이 끊긴 경우. 전원, 배선, `candump` |
| E5xx | drive가 요청한 상태에 도달하지 못함 | activate의 E501은 4000 ms 안에 enable되지 않은 경우. `actuator_fault_name` 필드 |

E305가 나오면 [1.3 Bring up that interface](02_can_fd_setup.md#13-bring-up-that-interface)대로
interface를 올린 뒤 다시 launch하십시오. E401이 나오면
[3.5 The hands are swapped between interfaces](#35-the-hands-are-swapped-between-interfaces)도 확인합니다.

parameter 자체가 잘못되면 SDK보다 먼저 `on_init`이 실패하고 다음 중 하나가 FATAL로 남습니다.

```text
missing hardware parameter: can_interface
hand_side must be 'left' or 'right', got '<value>'
hand_model must be 'gen2' or 'gen2b', got '<value>'
auto_home must be True/False, got '<value>'
invalid numeric hardware parameter: <text>
```

`controllers.yaml`에 적은 `max_effort` 등 설정의 초깃값이 잘못되면 연결하기 전에 configure가 실패하고
다음 문구가 ERROR로 남습니다. `<reason>`별 조치는 [5.7 A setting is rejected](#57-a-setting-is-rejected)에
있습니다.

```text
cannot configure hand: <reason>
```

CAN 층은 [6. Communication](#6-communication)으로 확인하고, 문구별 조치는 SDK 문서의
[Error messages](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/15_error_messages.md)에
있습니다.

### 3.5 The hands are swapped between interfaces

기본값은 `left_hand_interface`가 `can0`, `right_hand_interface`가 `can1`입니다. SDK는 `hand_side`로 정한
쪽의 frame만 받으므로, 두 손이 반대로 꽂혀 있거나 USB adapter의 열거 순서가 부팅마다 바뀌면
hardware component의 configure가 다음 문구로 실패합니다.

```text
[left_hand_control]: [left] [E401] cannot connect hand: no data received from can0 within 300 ms
```

interface마다 `candump`로 ID를 확인합니다. `0x2xx`는 왼손, `0x1xx`는 오른손입니다.

```bash
candump -n 5 can0
candump -n 5 can1
```

확인한 대응을 인자로 줍니다. 다음은 왼손이 `can1`, 오른손이 `can0`에 연결된 경우입니다. 양손과 CAN
interface의 대응은 [3. Both hands](05_launch_and_configuration.md#3-both-hands)에 있습니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can1 right_hand_interface:=can0 auto_home:=false
```

### 3.6 The robot hand moves right after launch

`auto_home` 인자의 기본값이 `true`이기 때문입니다. hardware component가 activate된 직후 homing이 시작되어
finger가 hard stop까지 움직입니다. 다음 실행부터 인자로 끕니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py auto_home:=false
```

끈 뒤에는 command를 보내기 전에 `~/home` service로 homing해야 합니다. homing의 동작과 주의는
[4. Homing](06_hand_operation.md#4-homing)에 있습니다.

### 3.7 GUI cannot connect to rosbridge

rosbridge를 올립니다.

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py
```

다른 terminal에서 node와 port를 확인합니다.

```bash
ros2 node list | grep rosbridge
ss -ltnp | grep 26351
```

rosbridge log에 다음 메시지가 5초마다 반복되면 다른 프로그램이 이미 그 port를 쓰고 있습니다. 이때도
`ros2 node list`에는 `/rosbridge_websocket`이 나오지만 rosbridge는 접속을 받지 못합니다.

```text
Unable to start server: [Errno 98] Address already in use Retrying in 5.0s.
```

`ss -ltnp` 출력의 `users:` 항목에서 그 port를 쓰는 프로그램을 확인합니다. 다른 사용자가 실행한
프로그램은 `sudo ss -ltnp`로 확인합니다. 그 프로그램을 끄거나, rosbridge를 다른 port로 올리고 GUI에 적는
주소에도 그 port를 붙입니다(예: `192.168.0.10:26352`).

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py port:=26352
```

GUI가 다른 PC에서 실행되면 주소에 `localhost`가 아니라 robot host의 IP를 적습니다(예: `192.168.0.10`).
`address:=127.0.0.1`로 올렸다면 다른 PC에서는 접속할 수 없습니다. port를 신뢰할 수 없는 network에 열지
마십시오.

rosbridge log에 `No match found`가 있으면 GUI가 쓰는 이름 밖의 요청이 온 것입니다. launch에서 controller나
hardware component의 이름을 바꿨다면 [5. GUI bridge](05_launch_and_configuration.md#5-gui-bridge)에 있는
이름으로 remap합니다. 인자와 rosbridge가 허용하는 이름도 같은 절에 있습니다.

## 4. Controllers

controller 층의 증상은 mode 전환, command topic, controller parameter에서 나옵니다.

### 4.1 Mode switch is rejected

```text
cannot switch mode: command interfaces must be one complete mode port plus command_lock
```

로봇 핸드마다 command controller 하나만 활성화할 수 있습니다. 현재 활성화된 controller와
대상 controller를 확인하고, 기존 controller의 비활성화와 대상 controller의 활성화를 함께 요청합니다.
다음은 joint position이 `active` 상태이고 actuator position이 이미 `inactive` 상태로 load된 경우입니다.

```bash
ros2 control list_controllers
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_position_controller
```

새 controller가 `unconfigured`나 `finalized`이면 spawner log를 확인합니다. 전환 규칙은
[2. Switch controllers](07_commands.md#2-switch-controllers)에 있습니다.

### 4.2 A command is published but nothing moves

publish는 성공하는데 로봇 핸드가 움직이지 않는 경우입니다. 다음을 순서대로 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state
```

| Check | Expected |
|---|---|
| hardware component | `active` |
| `hand_diagnostics.lifecycle` | `Running` |
| `hand_diagnostics.homing_state` | `Succeeded` |
| 대상 command controller | `active`이고 chained mode가 아님 |
| topic 이름과 message 타입 | controller 이름 아래의 `~/cmd` topic과 `sensor_msgs/JointState`. `name`이 그 손의 이름 |
| `command_state.selected_source` | `1` |

`lifecycle` 값이 `Stopped`이면 `~/run` service를 호출합니다. `Faulted`이면
[6.2 Manual recovery](06_hand_operation.md#62-manual-recovery)의 순서대로 `~/reconnect`, `~/run`, `~/home`
service를 차례로 호출합니다. `homing_state` 값이 `NotRun` 또는 `Failed`이면 원인을 확인한 뒤 `~/home`
service를 호출하고, `InProgress`이면 완료를 기다립니다. `selected_source` 값이 `3`이면 homing 중, `2`면
quick stop입니다.

`lifecycle` 값이 `Running`이고 `homing_state` 값이 `Succeeded`인데도 움직이지 않으면 `~/stop`이나
`~/reconnect` 뒤에 `~/run` 없이 `~/home`만 호출한 경우입니다. `~/home`은 `lifecycle`을 `Running`으로
만들지만 wrapper는 `~/run`이 성공하기 전까지 command를 보내지 않습니다. `~/run` service를 호출합니다.

wrapper는 `lifecycle` 값이 `Running`이 아니거나 `homing_state` 값이 `Succeeded`가 아니면 command를 error
없이 건너뜁니다. command가 적용되는 조건은
[1.2 When commands apply](06_hand_operation.md#12-when-commands-apply)에 있습니다.

### 4.3 Part of a command is ignored

```text
command skipped: some axes have never been commanded
```

message에 없는 이름이나 NaN인 값의 축을 채울 직전 command가 없는 경우입니다. 16개 이름을 모두 유한한
값으로 담은 message를 한 번 보내면, 이후에는 빠진 축이 직전 값으로 채워집니다. 일부 이름만 보내도 되는
때는 [3. Command message](07_commands.md#3-command-message)에 있습니다.

Inf는 controller가 NaN으로 바꾸며 다음 warning을 남깁니다. 앞의 `JointPosition`은 controller에 따라
`JointImpedance`·`ActuatorPosition`·`ActuatorEffort`로 바뀝니다.

```text
JointPosition reference ignored: it has an Inf value
```

값이 유한한데도 `hand_diagnostics` topic의 `nan_command_count` 값이 늘면 SDK가 거부한 것입니다.
actuator position 목표가 `int32` 범위를 벗어난 경우가 해당합니다. 거부가 시작되면 SDK가
`/rosout` topic에 다음 warning을 한 번 남깁니다.

```text
[left] set_command: command with an invalid value dropped, previous command kept
```

### 4.4 A controller fails to configure

```text
hand_side must be 'left' or 'right', got 'left_'
```

controller의 `hand_side` parameter에 `prefix`를 준 경우입니다. `controllers.yaml`에서 `hand_side: left`로
고칩니다. user controller skeleton은 `hand_side` parameter가 틀리거나 `target_controller` parameter가 비어
있으면 이 문구 없이 configure에 실패하고, spawner가 `Failed to configure controller`를 남깁니다.

### 4.5 Joints move too fast

먼저 보내는 목표 각도의 변화량과 발행 주기를 확인합니다. joint position의 filter 설정도 확인합니다.

```bash
ros2 param get /left_hand_control joint_position_controller.filter_enabled
ros2 param get /left_hand_control joint_position_controller.cutoff_freq
```

`filter_enabled` 값이 `false`이면 filter 없이 목표가 반영됩니다. filter는 이동 속도의 상한을
보장하지 않으므로 속도 제한이 필요하면 목표를 보내는 쪽이 시간에 따른 목표를 생성해야 합니다. filter
설정의 의미와 바꾸는 방법은 [4. Joint position](07_commands.md#4-joint-position)에, joint impedance의 같은
설정은 [5. Joint impedance](07_commands.md#5-joint-impedance)에 있습니다.

### 4.6 Broadcasters missing on mock

mock에서는 `hand_state`·`hand_diagnostics`·`controller_config` topic에 message가 오지 않습니다. mock launch는
세 broadcaster를 띄우지 않고, 직접 spawn하면 activate가 다음처럼 실패해 `inactive`로 남습니다.

```text
Can't activate controller 'left_hand_state_broadcaster': State interface with key 'left_thumb_sensor/tactile_1' does not exist
```

mock은 세 broadcaster가 읽는 상태를 내보내지 않습니다. mock이 제공하는 것과 제공하지 않는 것은
[1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)에 있습니다.

### 4.7 A command message is dropped

```text
JointPosition command dropped: name and position differ in length, or a name repeats
```

controller가 message 전체를 버린 경우입니다. `name`과 `position`의 길이가 다르거나, 같은 이름이 두 번
있거나, `name`을 비우고 `position`에 16개가 아닌 값을 넣었을 때 나옵니다. 앞의 `JointPosition`은
controller에 따라 `JointImpedance`·`ActuatorPosition`·`ActuatorEffort`로 바뀌고, actuator effort
controller는 `position` 대신 `effort`를 읽습니다. user controller skeleton의 문구에는
`JointPosition upper command dropped`처럼 `upper`가 붙습니다. message 형식은
[3. Command message](07_commands.md#3-command-message)에 있습니다.

### 4.8 A subscriber receives nothing

publisher와 subscriber가 모두 있는데 message가 오지 않으면 QoS를 확인합니다. QoS가 호환되지 않으면
subscriber를 만든 C++ node에 다음 warning이 남습니다. `<policy>`는 `RELIABILITY_QOS_POLICY`나
`DURABILITY_QOS_POLICY` 등입니다.

```text
New publisher discovered on topic '<topic>', offering incompatible QoS. No messages will be sent to it. Last incompatible policy: <policy>
```

publisher 쪽 node에는 `New subscription discovered on topic '<topic>', requesting incompatible QoS.`로
시작하는 warning이 남습니다. 양쪽 endpoint의 `Reliability`·`Durability` 줄을 비교합니다.

```bash
ros2 topic info /left_hand_state_broadcaster/hand_state --verbose
```

`BEST_EFFORT` publisher와 `RELIABLE` subscriber, `VOLATILE` publisher와 `TRANSIENT_LOCAL` subscriber는
연결되지 않습니다. command controller의 `~/cmd` 구독과 `hand_state`·`hand_diagnostics` 발행은 RMW 기본값을
쓰므로 실제 값은 이 출력으로 확인하고, 자기 node의 QoS를 그에 맞춥니다. `ros2 topic echo`는 publisher에
맞춰 QoS를 고르므로 이 증상이 나오지 않습니다. topic별 QoS는 [1. Topics](08_state.md#1-topics)에 있습니다.

`controller_config` topic은 설정이 바뀔 때만 발행하고 마지막 message를 `transient_local`로 보관합니다.
자기 node가 기본 QoS(`volatile`)로 구독을 시작하면 다음 변경 전까지 message를 받지 못합니다.
`rclcpp::QoS(1).reliable().transient_local()`로 구독합니다.

### 4.9 A user controller fails to activate on mock

```text
Can't activate controller 'left_joint_position_upper': State interface with key 'left_thumb_sensor/tactile_1' does not exist
```

user controller skeleton의 `read_tactile` parameter가 `true`인 경우입니다. mock에는 tactile 상태가 없으므로
mock에서는 `read_tactile: false`로 둡니다. mock이 제공하는 것은
[1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)에, skeleton 실행은
[4. Run a skeleton](11_user_controllers.md#4-run-a-skeleton)에 있습니다.

## 5. Hardware component

hardware component 층의 증상은 service·parameter와 SDK lifecycle에서 나옵니다.

### 5.1 Service does not exist

```text
waiting for service to become available...
```

`/left_hand_control/home` service가 없는 원인은 다음 중 하나입니다.

- mock입니다. mock에는 service가 없습니다
  ([1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)).
- 로봇 핸드 연결에 실패했습니다. service는 hardware component의 configure가 성공한 뒤에 생깁니다. launch
  log와 hardware component 상태를 확인합니다
  ([3.4 Hardware component fails to configure](#34-hardware-component-fails-to-configure)).
- 자기 URDF에서 매크로 인자 `name`을 바꿨습니다. service는 `/<name>/home`입니다.
- `ROS_DOMAIN_ID`가 다릅니다.

다음 셋으로 원인을 좁힙니다.

```bash
ros2 service list | grep -E '/(run|stop|home|reconnect)$'
ros2 control list_hardware_components
printenv ROS_DOMAIN_ID
```

### 5.2 home succeeds but homing_state is not Succeeded

`~/home` service의 성공은 시작 접수이고 완료가 아닙니다. 완료는 `homing_state` 값이 `Succeeded`로 바뀌는
것으로 확인하며, 제한 시간과 완료 조건은 [4. Homing](06_hand_operation.md#4-homing)에 있습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

- `InProgress`이면 진행 중입니다. 단계마다 제한 시간이 있어 끝나지 않는 단계는 `Failed`로 끝납니다.
  `InProgress`가 계속되면 `control_cycles` 필드의 증가 여부와 오류 log를 확인합니다.
- `Failed`면 `actuator_fault_name` 필드에서 fault가 있는 actuator를 확인하고 원인을 제거한 뒤 `~/home`
  service를 다시 호출합니다. 실패한 단계는 log의 `[E502] homing failed at step`으로 시작하는 줄에 있습니다.
- `NotRun`으로 돌아간 원인은 둘입니다.
  - 직전에 `~/reconnect` service를 호출한 경우입니다. `~/run` service 뒤 `~/home` service를 다시
    호출합니다.
  - `auto_reconnect`가 통신을 자동으로 복구한 경우입니다. log에
    `[left] auto-reconnect succeeded on can0, control resumed`가 남고, `auto_reconnect_home`이 `false`이면
    homing 없이 `Running`으로 돌아갑니다. `~/home` service를 호출합니다.

### 5.3 Topics keep publishing but the robot hand has stopped

broadcaster는 마지막 관측값을 같은 주기로 반복 발행하므로 topic이 계속 와도 SDK가 정지한
상태일 수 있습니다. 값의 변화로 판단합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics
```

`Ctrl-C`로 관측을 끝냅니다. `lifecycle` 값이 `Faulted`이면 통신 오류나 제어·통신 루프 예외로 정지한
것이고, `control_cycles` 값이 `Faulted` 상태로 전이한 시점부터 멈춥니다. 원인은 `fault_code` 값으로
구별하며, 값별 뜻은 [6.1 Read the diagnostics](06_hand_operation.md#61-read-the-diagnostics)에 있습니다.
복구 절차는 [6.2 Manual recovery](06_hand_operation.md#62-manual-recovery)에 있습니다. `auto_reconnect`
인자가 `true`이면 복구 중에도 마지막 state가 반복 발행됩니다.

### 5.4 reconnect fails

```text
std_srvs.srv.Trigger_Response(success=False, message='[left] [E206] cannot reconnect hand: not faulted')
```

`~/reconnect` service는 `lifecycle` 필드가 `Faulted`일 때만 사용합니다. `Stopped`에서 제어를 재개하려면
`~/run` service를 호출합니다. 현재 상태는 다음으로 확인합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field lifecycle
```

`Faulted`인데도 실패하면 service 응답의 `message` 필드와 `/rosout` topic을 확인합니다.
첫 state 수신 시간 초과(E401)라면 [6. Communication](#6-communication)으로 전원과 CAN을 확인한 뒤
다시 호출합니다. 성공하면 `~/run`과 `~/home` service를 이어서 호출합니다. 복구 순서는
[6.2 Manual recovery](06_hand_operation.md#62-manual-recovery)에 있습니다.

### 5.5 stop fails

```text
[left] [E503] cannot stop hand: drives did not reach quick stop within 500 ms
[left] [E403] cannot stop hand: quick stop not confirmed (CAN communication failed)
```

`~/stop` service가 500 ms 안에 actuator quick stop을 확인하지 못하면 `success` 필드가 `false`이고
`message` 필드에 위 문구 중 하나가 담기며, `lifecycle` 값은 `Running`으로 남습니다. actuator가 마지막
command를 유지하고 있을 수 있습니다. 정지 동작은 [3. Run and stop](06_hand_operation.md#3-run-and-stop)에
있습니다.

> [!WARNING]
> `~/stop` service를 반복 호출하는 대신 로봇 핸드의 전원을 차단하십시오. CAN이 끊긴 상태라면 quick stop
> frame이 drive에 닿지 않습니다.

### 5.6 Real-time warning

SDK는 연결에 성공하면 `Connection Info` 블록을 log에 남깁니다. 실시간 설정이 적용되지 않으면 그 안의
두 줄이 다음과 같습니다.

```text
scheduler   SCHED_OTHER
memory      not locked
```

`scheduler` 줄이 `SCHED_FIFO 90`이 아니라 `SCHED_OTHER`이면 SDK가 제어·통신 루프를 `SCHED_FIFO` priority로
올리지 못한 것이고, `memory` 줄이 `locked`가 아니라 `not locked`이면 메모리를 잠그지 못한 것입니다. 동작은
계속되지만 `deadline_misses` 값이 늘어날 수 있습니다.
[2. Real-time settings](01_real_time_kernel_setup.md#2-real-time-settings)의 `realtime` group과 limit을
확인합니다.

```bash
id -nG          # realtime 포함
ulimit -r       # 99
ulimit -l       # unlimited
```

`left_hand_cpu_affinity`·`right_hand_cpu_affinity` 인자(자기 URDF에서는 매크로 인자 `rt_cpu_affinity`)에
없는 CPU 번호를 주면 SDK가 경고 없이 요청을 버립니다. `Connection Info` 블록의 `affinity` 줄과 `cpu` 줄의
값이 다르면 적용되지 않은 것입니다. `nproc`과 `lscpu --extended`로 번호를 확인하고, 확실하지 않으면 `-1`로
둡니다. 인자의 뜻은 [2.1 Argument list](05_launch_and_configuration.md#21-argument-list)에 있습니다.

### 5.7 A setting is rejected

`ros2 param set`이 `Setting parameter failed:`로 시작하는 줄을 출력하면 그 값은 적용되지 않고 이전 값이
유지됩니다.

```text
Setting parameter failed: max_effort must have 1 or 16 values
```

`Setting parameter failed:` 뒤의 문구로 조치를 찾습니다.

| Message | Action |
|---|---|
| `<name> must have 1 or 16 values` | `max_effort`·`joint_impedance_controller.stiffness`에 값 하나(16개 공통) 또는 16개를 줍니다 |
| `<name> must be finite and in [0, 2000]` | `max_effort`를 0~2000 사이 값으로 줍니다 |
| `<name> must be finite and in [0, 1]` | `joint_impedance_controller.stiffness`를 0~1 사이 값으로 줍니다 |
| `<name> must be finite and >= 0` | `cutoff_freq`·`deadband`를 0 이상으로 줍니다 |
| `Wrong parameter type, parameter {<name>} is of type {<type>}, setting it to {<type>} is not allowed.` | 앞의 `<type>`에 맞는 값을 줍니다. 실수에는 소수점을 붙입니다(`10.0`, `[1000.0]`) |

`controllers.yaml`의 초깃값이 같은 이유로 잘못되면 hardware component의 configure가 연결 전에 실패하고
`cannot configure hand: <reason>`이 ERROR로 남습니다. 값의 범위와 설정 방법은
[8.2 Change and keep settings](07_commands.md#82-change-and-keep-settings)에 있습니다.

### 5.8 Automatic recovery does not happen

`auto_reconnect:=true`로 launch했는데 `lifecycle` 값이 `Faulted`로 남는 경우입니다. 재시도 중이면 log에
다음 줄이 남고, 통신이 돌아오면 복구됩니다.

```text
[left] auto-reconnect started, retrying communication until it recovers
```

다음 둘에서는 자동 복구가 동작하지 않습니다.

- `fault_code` 값이 `702`인 경우
- `auto_reconnect_timeout_ms` 안에 통신이 돌아오지 않아 다음 줄이 남은 경우

```text
[left] [E406] auto-reconnect timed out
```

이때는 [6.2 Manual recovery](06_hand_operation.md#62-manual-recovery)의 순서로 복구합니다. 자동 복구의
동작은 [6.3 Automatic recovery](06_hand_operation.md#63-automatic-recovery)에 있습니다.

## 6. Communication

CAN 층의 문제는 wrapper와 무관하게 [1.4 Verify the link](02_can_fd_setup.md#14-verify-the-link)의 절차로
확인합니다.

```bash
ip -details -statistics link show can0
candump -n 5 can0
```

`state`가 `ERROR-ACTIVE`이고 `berr-counter`가 오르지 않으며, 로봇 핸드 전원이 켜져 있을 때 `0x2xx`(왼손)
또는 `0x1xx`(오른손) frame이 들어오면 정상입니다. `BUS-OFF`·`ERROR-PASSIVE`이거나 frame이 없으면
배선, termination, bitrate, 전원을 점검합니다. frame마다 500 Hz로 들어오는지는
[2. Check the receive rate](02_can_fd_setup.md#2-check-the-receive-rate)의 명령으로 확인합니다.

## 7. Support bundle

지원을 요청할 때 다음을 함께 보냅니다.

- `aidin-hand2-ros2`의 git commit, `ros2 pkg list | grep aidin_hand2_`의 package 목록
- 설치된 SDK 버전(`grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake`)
- Ubuntu, ROS 2 distribution, `uname -a`
- launch 명령과 config YAML
- `ros2 doctor --report`
- `ros2 control list_hardware_components`와 `ros2 control list_controllers`의 출력
- `hand_state`와 `hand_diagnostics` topic의 sample 또는 bag
- `/rosout` topic과 `journalctl -b`
- `ip -details -statistics link show can0`과 `candump` 기록
- 재현 순서와 취한 안전 조치
