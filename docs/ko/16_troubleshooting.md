[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 문제 해결

빌드·실행·제어 중 나타나는 증상과 오류 메시지로 원인을 찾아 조치합니다. 빌드, 실행, controller·topic, wrapper의
service·parameter에서 나오는 문제는 [16.2 ROS 2 오류](#2-ros-2-오류)에 있고, `[E401]`처럼 오류 번호가 붙은 SDK
오류는 [16.3 SDK 오류](#3-sdk-오류)에 있습니다. 목차에서 겪고 있는 증상을 선택하십시오.

예시는 왼손과 `can0`를 기준으로 합니다. 실행 상태를 조회하는 명령어는 `ros2 launch`를 실행한 터미널이 아닌 다른 터미널에서,
ROS 2와 워크스페이스 환경을 적용한 뒤 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

## 목차

&nbsp;&nbsp;[**1. 기본 정보 수집**](#1-기본-정보-수집)<br>
&nbsp;&nbsp;[**2. ROS 2 오류**](#2-ros-2-오류)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 빌드](#21-빌드)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1.1 ament_cmake를 찾지 못함](#211-ament_cmake를-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1.2 aidin_hand2를 찾지 못함](#212-aidin_hand2를-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1.3 rosdep 실패](#213-rosdep-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1.4 sdk/install.sh가 중단됨](#214-sdkinstallsh가-중단됨)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 실행](#22-실행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.1 libaidin_hand2.so를 찾지 못함](#221-libaidin_hand2so를-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.2 Package나 launch 파일을 찾지 못함](#222-package나-launch-파일을-찾지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.3 Hardware parameter가 거부됨](#223-hardware-parameter가-거부됨)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.4 robot_description deprecation 경고](#224-robot_description-deprecation-경고)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.5 실시간 설정이 적용되지 않음](#225-실시간-설정이-적용되지-않음)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.6 실행 직후 로봇 핸드가 움직임](#226-실행-직후-로봇-핸드가-움직임)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.7 GUI가 rosbridge에 접속하지 못함](#227-gui가-rosbridge에-접속하지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Controller와 topic](#23-controller와-topic)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.1 Mode 전환이 거부됨](#231-mode-전환이-거부됨)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.2 명령을 발행해도 움직이지 않음](#232-명령을-발행해도-움직이지-않음)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.3 명령 일부가 무시됨](#233-명령-일부가-무시됨)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.4 명령 message가 버려짐](#234-명령-message가-버려짐)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.5 Joint가 너무 빠르게 움직임](#235-joint가-너무-빠르게-움직임)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.6 Controller configure 실패](#236-controller-configure-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.7 Mock hardware component에서 controller activate 실패](#237-mock-hardware-component에서-controller-activate-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.8 Subscriber가 아무것도 받지 못함](#238-subscriber가-아무것도-받지-못함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3.9 User controller activate 실패](#239-user-controller-activate-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 Service와 parameter](#24-service와-parameter)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4.1 Service가 없음](#241-service가-없음)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4.2 설정이 거부됨](#242-설정이-거부됨)<br>
&nbsp;&nbsp;[**3. SDK 오류**](#3-sdk-오류)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 오류 번호 목록](#31-오류-번호-목록)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 연결](#32-연결)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.1 Hardware component configure 실패](#321-hardware-component-configure-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.2 CAN 연결 확인](#322-can-연결-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.3 Interface에 왼손과 오른손이 바뀌어 연결됨](#323-interface에-왼손과-오른손이-바뀌어-연결됨)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.4 reconnect 실패](#324-reconnect-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 제어](#33-제어)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.1 run 실패](#331-run-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.2 Homing이 끝나지 않음](#332-homing이-끝나지-않음)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.3 stop 실패](#333-stop-실패)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.4 Service가 E601을 반환함](#334-service가-e601을-반환함)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4 Fault와 복구](#34-fault와-복구)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4.2 Topic은 계속 발행되지만 로봇 핸드가 멈춤](#342-topic은-계속-발행되지만-로봇-핸드가-멈춤)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4.3 자동 복구](#343-자동-복구)<br>
&nbsp;&nbsp;[**4. 문의 자료**](#4-문의-자료)

## 1. 기본 정보 수집

`ros2 launch`가 실행 중일 때 다음 명령어 중 문제와 관련된 정보를 수집합니다.
빌드에 실패했거나 `ros2_control_node`가 실행되지 않았다면 실행 상태 조회 명령어는 건너뜁니다.
문제가 난 시각과 실행한 `ros2 launch` 명령어도 함께 남깁니다.

> [!WARNING]
> AIDIN Hand Gen2가 의도하지 않게 움직이면 log 수집보다 전원 차단을 먼저 하십시오. `Ctrl-C`로 종료할 때
> SDK가 요청하는 stop은 실패해도 log에만 남고, 네트워크가 끊겨도 로봇 핸드는 마지막 명령을 유지합니다.

```bash
printenv ROS_DISTRO
ros2 doctor --report
ros2 pkg prefix aidin_hand2_bringup
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
ip -details -statistics link show can0
```

log는 `ros2 launch`를 실행한 터미널과 `/rosout` topic에 나옵니다. logger 이름은 hardware component의 이름
(`left_hand_control`·`right_hand_control`)입니다. SDK가 남기는 줄도 줄 맨 앞의 `[left]`·`[right]`에 따라
`left_hand_control`·`right_hand_control` logger로 나옵니다.

```bash
ros2 topic echo /rosout
```

더 자세한 log가 필요하면 `log_level` launch 인자를 `debug`로 주고 실행합니다. 한 로봇 핸드의 log level만 바꾸려면 값 앞에
logger 이름을 붙입니다. `hand_bringup.yaml` 파일의 `log_level` 키로도 지정할 수 있습니다. 인자의 형식은
[7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)에 있습니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py log_level:=debug                     # 모든 logger
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py log_level:=left_hand_control:=debug  # 왼손만
```

`[E401]`처럼 오류 번호가 있는 줄은 [16.3 SDK 오류](#3-sdk-오류)에서 찾습니다.

## 2. ROS 2 오류

빌드, 실행, controller·topic, wrapper의 service·parameter에서 나오는 문제입니다. 문구에 `[E401]`처럼 오류
번호가 있으면 [16.3.1 오류 번호 목록](#31-오류-번호-목록)에서 찾습니다.

### 2.1 빌드

#### 2.1.1 ament_cmake를 찾지 못함

```text
Could not find a package configuration file provided by "ament_cmake"
```

ROS 2 환경을 적용하지 않은 shell에서 `colcon build`를 실행한 경우입니다. 같은 shell에서 환경을 적용한 뒤 다시
빌드합니다. 새 터미널마다 적용해야 합니다.

```bash
source /opt/ros/humble/setup.bash
cd ~/your_ws
colcon build --base-paths src/aidin-hand2-ros2 --symlink-install \
  --cmake-args -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

#### 2.1.2 aidin_hand2를 찾지 못함

```text
Could not find a package configuration file provided by "aidin_hand2"
```

```text
Could not find a configuration file for package "aidin_hand2" that is
compatible with requested version "0.9".
```

첫 문구는 `/usr/local`에 SDK가 없는 경우이고, 둘째 문구는 설치된 SDK의 minor가 0.9가 아닌 경우입니다.
설치된 SDK의 버전을 확인합니다.

```bash
grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake
```

| 결과 | 조치 |
|---|---|
| `No such file or directory` | [5.2 SDK 설치](05_installation.md#2-sdk-설치)대로 `sudo ./sdk/install.sh`를 실행합니다 |
| `0.9.`로 시작하지 않는 버전 | wrapper 저장소 root에서 `sudo ./sdk/install.sh --force`로 저장소에 담긴 SDK를 설치합니다 |

설치한 뒤 `colcon build`를 다시 실행합니다.

#### 2.1.3 rosdep 실패

```text
ERROR: your rosdep installation has not been initialized yet. Please run: sudo rosdep init
```

rosdep이 초기화되지 않은 경우입니다. 초기화한 뒤 `rosdep install`을 다시 실행합니다.

```bash
sudo rosdep init
rosdep update
```

#### 2.1.4 sdk/install.sh가 중단됨

`sudo ./sdk/install.sh`가 설치하지 않고 끝나면 마지막 줄로 원인을 확인합니다.

| 문구 | 조치 |
|---|---|
| `Run with sudo: sudo ./sdk/install.sh` | `sudo`를 붙여 다시 실행합니다 |
| `SDK <installed> in /usr/local is newer than <bundled>. Run with --force to replace it.` | 설치된 SDK가 0.9.x이면 그대로 사용합니다. 0.10 이상이면 `--force`를 붙여 다시 실행합니다 |
| `No SDK for <arch> in <dir>, only for x86_64 and aarch64` | 저장소에는 x86_64·aarch64용 SDK만 있습니다. [5.5 직접 빌드한 SDK 사용](05_installation.md#5-직접-빌드한-sdk-사용)대로 SDK를 빌드해 설치합니다 |
| `Usage: sudo ./sdk/install.sh [--force]` | `sdk/install.sh`는 `--force` 인자 하나만 받습니다 |

### 2.2 실행

`ros2 launch` 터미널에 `[left] [E305]`처럼 오류 번호가 있는 줄이 남고 hardware component가 `active` 상태가 되지 않으면
[16.3.2.1 Hardware component configure 실패](#321-hardware-component-configure-실패)를 확인합니다.

#### 2.2.1 libaidin_hand2.so를 찾지 못함

```text
libaidin_hand2.so.0.9: cannot open shared object file: No such file or directory
```

빌드는 통과했는데 실행할 때 SDK 라이브러리를 찾지 못하는 경우입니다. 라이브러리 등록을 확인합니다.

```bash
ldconfig -p | grep aidin_hand2          # libaidin_hand2.so.0.9로 시작하는 줄이 나와야 합니다
```

줄이 없으면 [5.2 SDK 설치](05_installation.md#2-sdk-설치)대로 `sudo ./sdk/install.sh`를 다시
실행합니다. `sdk/install.sh`가 라이브러리 등록까지 합니다.

wrapper가 적재하는 파일은 `ldd`로 확인합니다.

```bash
ldd ~/your_ws/install/aidin_hand2_hardware/lib/libaidin_hand2_hardware.so | grep aidin_hand2
```

`/usr/local/lib/libaidin_hand2.so.0.9`가 아닌 경로가 나오면 `LD_LIBRARY_PATH`에 옛 SDK 경로가 남아 있는
것입니다. [5.2 SDK 설치](05_installation.md#2-sdk-설치)의 안내대로 옛 SDK와 `LD_LIBRARY_PATH` 설정을 지웁니다.

#### 2.2.2 Package나 launch 파일을 찾지 못함

```text
Package 'aidin_hand2_bringup' not found
```

워크스페이스 환경을 적용하지 않은 shell에서 실행한 경우입니다. 새 터미널에서 두 setup 파일을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
ros2 pkg prefix aidin_hand2_bringup
```

다른 워크스페이스에 있는 같은 이름의 package가 `aidin_hand2_bringup` package를 가리는 경우도 있습니다. `AMENT_PREFIX_PATH`의 순서를 확인합니다.

```bash
printf '%s\n' "$AMENT_PREFIX_PATH" | tr ':' '\n'
```

#### 2.2.3 Hardware parameter가 거부됨

launch 인자나 기존 로봇 URDF의 매크로 인자 값이 잘못되면 hardware component를 만들지 못하고 다음 중 하나가
FATAL로 남습니다. hardware component를 하나라도 만들지 못하면 `ros2_control_node`가 종료되어 어느 로봇 핸드도
시작하지 않습니다.

| 문구 | 조치 |
|---|---|
| `missing hardware parameter: can_interface` | `{side}_hand_interface` launch 인자(매크로에서는 `can_interface` 인자)에 CAN interface 이름을 줍니다 |
| `hand_side must be 'left' or 'right', got '<value>'` | `hand_side` 매크로 인자를 `left`나 `right`로 줍니다 |
| `hand_model must be 'gen2' or 'gen2b', got '<value>'` | `{side}_hand_model` launch 인자(매크로에서는 `hand_model` 인자)를 `gen2`나 `gen2b`로 줍니다 |
| `auto_home must be True/False, got '<value>'` | `auto_home` 인자를 `true`나 `false`로 줍니다 |
| `invalid numeric hardware parameter: <text>` | `{side}_hand_cpu_affinity`·`auto_reconnect_timeout_ms`·`{side}_hand_disabled_actuators` launch 인자(매크로에서는 `rt_cpu_affinity`·`auto_reconnect_timeout_ms`·`disabled_actuators` 인자)에 숫자를 줍니다 |

인자의 값 형식은 [7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)에 있습니다.

#### 2.2.4 robot_description deprecation 경고

```text
[Deprecated] Passing the robot description parameter directly to the control_manager node is deprecated. Use '~/robot_description' topic from 'robot_state_publisher' instead.
```

deprecation 경고 뒤에 hardware component와 controller가 configure·activate되면 deprecation 경고는 실패 원인이
아니므로 무시합니다.

#### 2.2.5 실시간 설정이 적용되지 않음

SDK는 연결에 성공하면 log에 `Connection Info` 블록을 남깁니다. 실시간 설정이 적용되지 않으면 `Connection Info`
블록의 `scheduler`·`memory` 줄이 다음과 같습니다.

```text
scheduler   SCHED_OTHER
memory      not locked
```

`scheduler` 줄이 `SCHED_FIFO 90`이 아니라 `SCHED_OTHER`이면 SDK가 제어·통신 루프를 `SCHED_FIFO` priority로
설정하지 못한 것이고, `memory` 줄이 `locked`가 아니라 `not locked`이면 memory lock이 적용되지 않은 것입니다. 동작은
계속되지만 `deadline_misses` 필드 값이 늘어날 수 있습니다.
[3.2 실시간 설정](03_real_time_kernel_setup.md#2-실시간-설정)의 `realtime` group과 limit을
확인합니다.

```bash
id -nG          # realtime 포함
ulimit -r       # 99
ulimit -l       # unlimited
```

`{side}_hand_cpu_affinity` launch 인자(기존 로봇의 URDF에서는 `rt_cpu_affinity` 매크로 인자)에 없는 CPU 번호를
주면 요청한 CPU가 적용되지 않습니다. `Connection Info` 블록의 `affinity` 줄에 번호가 있는데 `cpu` 줄의 값과
다르면 요청한 CPU 번호가 적용되지 않은 것입니다. `nproc`과 `lscpu --extended`로 번호를 확인하고, 확실하지 않으면
`-1`로 둡니다.

#### 2.2.6 실행 직후 로봇 핸드가 움직임

`auto_home` launch 인자의 기본값이 `true`이기 때문입니다. hardware component가 activate된 직후 homing이
시작되어 finger가 hard stop까지 움직입니다. 다음 실행부터 `auto_home` 인자를 `false`로 줍니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py auto_home:=false
```

`auto_home` 인자가 `false`이면 명령을 보내기 전에 `~/home` service로 homing해야 합니다. homing의 동작과 주의는
[8.2.3 Home](08_hand_operation.md#23-home)에 있습니다.

#### 2.2.7 GUI가 rosbridge에 접속하지 못함

rosbridge를 실행합니다.

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py
```

다른 터미널에서 node와 포트를 확인합니다.

```bash
ros2 node list | grep rosbridge
ss -ltnp | grep 26351
```

rosbridge log에 다음 메시지가 5초마다 반복되면 다른 프로그램이 이미 rosbridge의 포트를 쓰고 있습니다. 이때도
`ros2 node list`에는 `/rosbridge_websocket`이 나오지만 rosbridge는 접속을 받지 못합니다.

```text
Unable to start server: [Errno 98] Address already in use Retrying in 5.0s.
```

`ss -ltnp` 출력의 `users:` 항목에서 rosbridge의 포트를 쓰는 프로그램을 확인합니다. 다른 사용자가 실행한
프로그램은 `sudo ss -ltnp`로 확인합니다. rosbridge의 포트를 쓰는 프로그램을 종료하거나, rosbridge를 다른 포트로 실행하고 GUI에 적는
주소에도 새 포트를 붙입니다(예: `192.168.0.10:26352`).

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py port:=26352
```

GUI가 다른 PC에서 실행되면 주소에 `localhost`가 아니라 robot host의 IP를 적습니다(예: `192.168.0.10`).
rosbridge를 `address:=127.0.0.1`로 실행했다면 다른 PC의 GUI는 접속할 수 없습니다. 포트를 신뢰할 수 없는
네트워크에 열지 마십시오.

rosbridge log에 `No match found`가 있으면 rosbridge가 허용하는 topic·service 밖의 요청이 온 것입니다. launch 파일에서 controller나
hardware component의 이름을 바꿨다면 [7.4 GUI bridge](07_launch_and_configuration.md#4-gui-bridge)에 있는
이름으로 remap합니다. 인자와 rosbridge가 허용하는 이름도 같은 절에 있습니다.

### 2.3 Controller와 topic

#### 2.3.1 Mode 전환이 거부됨

```text
cannot switch mode: command interfaces must be one complete mode port plus command_lock
```

로봇 핸드마다 command controller 하나만 활성화할 수 있습니다. 현재 활성화된 controller와 대상 controller를
확인하고, 기존 controller의 비활성화와 대상 controller의 활성화를 함께 요청합니다. 다음은 joint position
controller가 `active` 상태이고 actuator position controller가 이미 `inactive` 상태로 load된 경우입니다.

```bash
ros2 control list_controllers
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_position_controller
```

새 controller가 `unconfigured`나 `finalized`이면 spawner log를 확인합니다. 전환 규칙은
[9.2 Controller 전환](09_commands.md#2-controller-전환)에 있습니다.

```text
Could not deactivate controller with name 'left_joint_position_controller' because preceding controller with name 'left_joint_position_upper' is active and will not be deactivated.
```

user controller가 active인 동안 command controller를 비활성화하거나 전환한 경우입니다. `switch_controllers`가
`Error switching controllers, check controller_manager logs`를 출력하고, controller_manager가 아무 controller도
전환하지 않습니다. `Could not deactivate controller` warning은 `ros2 launch`를 실행한 터미널에 남습니다.
[15.6.1 해제](15_user_controllers.md#61-해제)대로 user controller를 먼저 비활성화한 뒤 전환합니다.

#### 2.3.2 명령을 발행해도 움직이지 않음

publish는 성공하는데 로봇 핸드가 움직이지 않는 경우입니다. 다음을 순서대로 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state
```

| 확인 항목 | 기대 값 | 조치 |
|---|---|---|
| hardware component | `active` | [16.3.2.1 Hardware component configure 실패](#321-hardware-component-configure-실패)를 확인합니다 |
| `lifecycle` 필드 | `Running` | `Stopped`이면 `~/run` service를 호출합니다. `Faulted`이면 [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)대로 복구합니다 |
| `homing_state` 필드 | `Succeeded` | `NotRun`·`Failed`이면 원인을 확인한 뒤 `~/home` service를 호출하고, `InProgress`이면 완료를 기다립니다([16.3.3.2 Homing이 끝나지 않음](#332-homing이-끝나지-않음)) |
| 대상 command controller | `active`이고 chained mode가 아님 | [9.2 Controller 전환](09_commands.md#2-controller-전환)대로 전환합니다 |
| topic 이름과 message 타입 | controller 이름 아래의 `~/cmd` topic과 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html). 왼손이면 `name` 필드의 이름이 `left_`로 시작 | [9.3 명령 message](09_commands.md#3-명령-message)를 확인합니다 |
| `selected_source` 필드 | `1` | `2`이면 `lifecycle` 값이 `Stopped`이거나, homing 진행 중·homing 전이거나, homing이나 `~/run` 뒤 명령을 받기 전이고, `0`이면 `lifecycle` 값이 `Connected`·`Faulted`입니다([10.3.1.1 제어 주체](10_state.md#311-제어-주체selected_source)) |

`lifecycle` 값이 `Running`이고 `homing_state` 값이 `Succeeded`인데도 움직이지 않으면 `~/stop`이나
`~/reconnect` service 뒤에 `~/run` 없이 `~/home` service만 호출한 경우입니다. `~/home` service는 `lifecycle`
필드를 `Running` 상태로 만들지만 wrapper는 `~/run` service가 성공하기 전까지 명령을 보내지 않습니다. `~/run`
service를 호출합니다.

wrapper는 명령이 적용되는 조건이 맞지 않을 때 받은 명령을 오류 없이 건너뜁니다. 조건은
[9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

#### 2.3.3 명령 일부가 무시됨

```text
command skipped: some axes have never been commanded
```

message에 없는 이름이나 NaN인 값의 축을 채울 직전 명령이 없는 경우입니다. 16개 이름을 모두 유한한
값으로 담은 message를 한 번 보내면, 이후에는 빠진 축이 직전 명령의 값으로 채워집니다. 일부 이름만 보내도 되는
때는 [9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

Inf 값도 NaN 값과 같이 직전 명령의 값으로 채워지며 다음 warning이 남습니다. 문구의 `JointPosition`은 controller에 따라
`JointImpedance`·`ActuatorPosition`·`ActuatorEffort`로 바뀝니다.

```text
JointPosition reference ignored: it has an Inf value
```

값이 유한한데도 `hand_diagnostics` topic의 `nan_command_count` 필드 값이 늘면 SDK가 명령을 거부한 것입니다.
actuator position 명령이 `int32` 범위를 벗어난 경우가 해당하며, 명령 값을 `int32` 범위 안에서 보냅니다. 거부가
시작되면 SDK가 log에 다음 warning을 한 번 남깁니다.

```text
[left] set_command: command with an invalid value dropped, previous command kept
```

#### 2.3.4 명령 message가 버려짐

```text
JointPosition command dropped: name and position differ in length, or a name repeats
```

controller가 message 전체를 버린 경우입니다. `name`과 `position`의 길이가 다르거나, 같은 이름이 두 번
있거나, `name`을 비우고 `position`에 16개가 아닌 값을 넣었을 때 나옵니다. 문구의 `JointPosition`은
controller에 따라 `JointImpedance`·`ActuatorPosition`·`ActuatorEffort`로 바뀌고, actuator effort
controller는 `position` 대신 `effort`를 읽습니다. user controller skeleton의 문구에는
`JointPosition upper command dropped`처럼 `upper`가 붙습니다. message 형식은
[9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

#### 2.3.5 Joint가 너무 빠르게 움직임

먼저 보내는 목표 각도의 변화량과 발행 주기를 확인합니다. joint position controller의 filter 설정도 확인합니다.

```bash
ros2 param get /left_hand_control joint_position_controller.filter_enabled
ros2 param get /left_hand_control joint_position_controller.cutoff_freq
```

`filter_enabled` 값이 `false`이면 filter 없이 명령이 적용됩니다. filter를 켜도 명령 값이 크게 바뀌면 joint가
빠르게 움직이므로, 속도 제한이 필요하면 명령을 보내는 사용자 node가 시간에 따라 변하는 명령을 만들어야 합니다. filter
설정의 의미와 바꾸는 방법은 [9.4 Joint position](09_commands.md#4-joint-position)에, joint impedance의 같은
설정은 [9.5 Joint impedance](09_commands.md#5-joint-impedance)에 있습니다.

#### 2.3.6 Controller configure 실패

```text
hand_side must be 'left' or 'right', got 'left_'
```

controller의 `hand_side` parameter에 `prefix` 인자의 값을 준 경우입니다. `controllers.yaml` 파일에서
`hand_side: left`로 고칩니다. user controller skeleton은 `hand_side` parameter가 틀리거나 `target_controller`
parameter가 비어 있으면 configure에 실패하고, spawner가 `Failed to configure controller`를 남깁니다.

#### 2.3.7 Mock hardware component에서 controller activate 실패

mock hardware component는 joint·actuator·tactile 상태만 내보냅니다. 명령 상태·diagnostics·controller 설정을 읽는
broadcaster는 activate에 실패해 `inactive` 상태로 남습니다.

```text
Can't activate controller 'left_hand_state_broadcaster': State interface with key 'left_commanded/controller_input_mode' does not exist
```

`{side}_hand_state_broadcaster`·`{side}_diagnostics_broadcaster`·`{side}_controller_config_broadcaster`는 mock
hardware component로 activate할 수 없습니다. `aidin_hand2_mock.launch.py` 파일은 이 broadcaster 3개를 실행하지 않습니다.
`hand_state`·`hand_diagnostics`·`controller_config` topic은 로봇 핸드로 실행해 확인합니다.

mock hardware component가 제공하는 것은 [12.1 제공하는 것](12_run_without_the_robot_hand.md#1-제공하는-것)에 있습니다.

#### 2.3.8 Subscriber가 아무것도 받지 못함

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
쓰므로 실제 값은 `ros2 topic info --verbose` 출력으로 확인하고, 사용자 node의 QoS를 출력의 `Reliability`·`Durability`
값과 같게 설정합니다.
`ros2 topic echo`는 publisher의 QoS와 호환되는 QoS를 고르므로 message를 받습니다.

#### 2.3.9 User controller activate 실패

```text
The following controller with name 'left_joint_impedance_controller' is not active and will not be activated.
```

user controller를 activate할 때 연결할 command controller가 `inactive`인 경우입니다. controller_manager가 위
warning을 남기고 요청을 거부합니다. command controller를 먼저 activate하거나, 같은 `switch_controllers` 요청에서
command controller와 함께 activate합니다. 순서는
[15.5.4 작성한 controller load](15_user_controllers.md#54-작성한-controller-load)에 있습니다.

### 2.4 Service와 parameter

service 응답의 `success` 필드가 `False`이고 `message` 필드가 `[left] [E601]`처럼 오류 번호로 시작하면
[16.3.1 오류 번호 목록](#31-오류-번호-목록)에서 번호를 찾습니다.

#### 2.4.1 Service가 없음

```text
waiting for service to become available...
```

`/left_hand_control/home` service가 없는 원인은 다음 중 하나입니다.

- mock hardware component로 실행했습니다. mock hardware component로 실행하면 `~/run`·`~/stop`·`~/home`·
  `~/reconnect` service를 호출할 수 없습니다([12.1 제공하는 것](12_run_without_the_robot_hand.md#1-제공하는-것)).
- 로봇 핸드 연결에 실패했습니다. service는 hardware component의 configure가 성공한 뒤에 생깁니다. `ros2 launch`
  터미널의 log와 hardware component 상태를 확인합니다
  ([16.3.2.1 Hardware component configure 실패](#321-hardware-component-configure-실패)).
- 기존 로봇의 URDF에서 `name` 매크로 인자를 바꿨습니다. service는 `/<name>/home`입니다.
- `ros2 launch`를 실행한 터미널과 조회하는 터미널의 `ROS_DOMAIN_ID`가 다릅니다.

다음 3가지로 원인을 좁힙니다.

```bash
ros2 service list | grep -E '/(run|stop|home|reconnect)$'
ros2 control list_hardware_components
printenv ROS_DOMAIN_ID
```

#### 2.4.2 설정이 거부됨

`ros2 param set`이 `Setting parameter failed:`로 시작하는 줄을 출력하면 이전 값이 유지됩니다.

```text
Setting parameter failed: max_effort must have 1 or 16 values
```

`Setting parameter failed:` 뒤의 문구로 조치를 찾습니다.

| 문구 | 조치 |
|---|---|
| `<name> must have 1 or 16 values` | `max_effort`·`joint_impedance_controller.stiffness` parameter에 값 하나(16개 공통) 또는 16개를 줍니다 |
| `<name> must be finite and in [0, 2000]` | `max_effort` parameter를 0~2000 사이 값으로 줍니다 |
| `<name> must be finite and in [0, 1]` | `joint_impedance_controller.stiffness` parameter를 0~1 사이 값으로 줍니다 |
| `<name> must be finite and >= 0` | `cutoff_freq`·`deadband` parameter를 0 이상으로 줍니다 |
| `Wrong parameter type, parameter {<name>} is of type {<type>}, setting it to {<type>} is not allowed.` | `is of type {<type>}`의 타입에 맞는 값을 줍니다. 실수에는 소수점을 붙입니다(`10.0`, `[1000.0]`) |

`controllers.yaml` 파일의 초깃값이 위 표의 문구와 같은 이유로 잘못되면 hardware component의 configure가 연결 전에 실패하고
`ros2 launch` 터미널에 다음 문구가 ERROR로 남습니다. `<reason>`은 위 표의 문구입니다.

```text
cannot configure hand: <reason>
```

값의 범위와 설정 방법은 [7.3 Controller 설정](07_launch_and_configuration.md#3-controller-설정)에 있습니다.

## 3. SDK 오류

SDK 오류 문구는 다음 두 형태입니다. 문구 맨 앞의 `[left]`·`[right]`는 어느 로봇 핸드인지를 나타내고, `E` 뒤의 번호가
오류 번호입니다.

```text
[<side>] [E<code>] cannot <action>: <reason> (<detail>)
[<side>] [E<code>] <event> (<detail>)
```

첫째 형태는 요청이 실패했을 때 나옵니다. 실행 직후 hardware component의 configure·activate가 실패하면 `ros2 launch`
터미널에 ERROR로 남고, service가 실패하면 응답의 `message` 필드에 담깁니다. 둘째 형태는 통신 끊김처럼 요청과
상관없이 생긴 사건이며 log에만 남습니다.

### 3.1 오류 번호 목록

wrapper를 쓸 때 나올 수 있는 SDK 오류 번호입니다. 나타나는 곳 열의 "`ros2 launch` 터미널"은 실행 직후 hardware
component가 연결(configure)하거나 제어를 시작(activate)할 때의 실패입니다. "log"는 `ros2 launch` 터미널과 `/rosout`
topic에 남는 줄이고, 괄호 안은 log level입니다. 표에 없는 번호가 나오면 문의하십시오.

| 오류 | 문구 | 나타나는 곳 | 조치 |
|---|---|---|---|
| `E204` | `cannot <action>: not running` | `~/stop` 응답, log(ERROR) | `~/stop` 응답이면 제어를 시작하지 않은 `Connected` 상태입니다. log이면 `~/stop` service 호출이 끝나기 전에 도착한 명령이 적용되지 않은 것입니다. 둘 다 조치하지 않습니다 |
| `E206` | `cannot reconnect hand: not faulted` | `~/reconnect` 응답 | `Faulted` 상태가 아닙니다([16.3.2.4 reconnect 실패](#324-reconnect-실패)) |
| `E301` | `cannot connect hand: CAN interface '<name>' not found` | `ros2 launch` 터미널, `~/reconnect` 응답 | interface 이름과 USB to CAN FD adapter 연결을 확인합니다([16.3.2.2 CAN 연결 확인](#322-can-연결-확인)) |
| `E302` | `cannot connect hand: permission denied opening CAN socket on '<name>'` | `ros2 launch` 터미널, `~/reconnect` 응답 | container나 AppArmor·SELinux 같은 실행 환경이 CAN socket을 허용하는지 확인합니다 |
| `E303` | `cannot connect hand: CAN not supported by the kernel` | `ros2 launch` 터미널, `~/reconnect` 응답 | `sudo modprobe can can_raw`를 실행합니다. 직접 빌드한 kernel이면 [3.1.5 Kernel 빌드 옵션 설정](03_real_time_kernel_setup.md#15-kernel-빌드-옵션-설정)의 `CONFIG_CAN`·`CONFIG_CAN_RAW`를 확인합니다 |
| `E304` | `cannot connect hand: kernel or interface '<name>' is not configured for CAN FD (CAN_RAW_FD_FRAMES)` | `ros2 launch` 터미널, `~/reconnect` 응답 | [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)으로 interface에 `<FD>`가 있는지 확인합니다 |
| `E305` | `cannot connect hand: CAN interface '<name>' is down` | `ros2 launch` 터미널, `~/reconnect` 응답 | [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 실행합니다 |
| `E306` | `cannot connect hand: CAN interface '<name>' could not be opened (<reason>)` | `ros2 launch` 터미널, `~/reconnect` 응답 | [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 다시 실행합니다. 반복되면 문의하십시오 |
| `E307` | `cannot connect hand: another master is commanding this hand on <name>` | `ros2 launch` 터미널, `~/reconnect` 응답 | 같은 로봇 핸드에 명령을 보내는 다른 프로그램(같은 컴퓨터나 같은 CAN bus의 다른 컴퓨터)을 끝냅니다 |
| `E401` | `cannot connect hand: no data received from <name> within 300 ms` | `ros2 launch` 터미널, `~/reconnect` 응답 | 전원과 CAN 연결, interface와 왼손·오른손의 대응을 확인합니다([16.3.2.2 CAN 연결 확인](#322-can-연결-확인)) |
| `E402` | `cannot <action>: CAN communication failed` | `ros2 launch` 터미널, `~/run`·`~/home`·`~/set_tactile_bias` 응답 | CAN 연결을 확인하고 같은 service를 다시 호출합니다. `lifecycle` 필드가 `Faulted`이면 [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임) |
| `E403` | `cannot stop hand: quick stop not confirmed (CAN communication failed)` | `~/stop` 응답, `Ctrl-C` 종료 때 log(FATAL) | [16.3.3.3 stop 실패](#333-stop-실패) |
| `E404` | `communication lost (no RX)` | log(FATAL), `fault_code` 필드 `404` | [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임) |
| `E405` | `CAN TX failed (errno <number>: <text>)` | log(FATAL), `fault_code` 필드 `405` | [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임) |
| `E406` | `auto-reconnect timed out` | log(FATAL) | [16.3.4.3 자동 복구](#343-자동-복구) |
| `E501` | `cannot run hand: actuators did not reach operation enabled within 4000 ms` | `ros2 launch` 터미널, `~/run` 응답 | [16.3.3.1 run 실패](#331-run-실패) |
| `E502` | `homing failed at step (<k>/3) <step>: <reason> (actuators <list>)` | log(WARN), `homing_state` 필드 `Failed` | [16.3.3.2 Homing이 끝나지 않음](#332-homing이-끝나지-않음) |
| `E503` | `cannot stop hand: actuators did not reach quick stop within 500 ms` | `~/stop` 응답, `Ctrl-C` 종료 때 log(FATAL) | [16.3.3.3 stop 실패](#333-stop-실패) |
| `E504` | `actuator <index> fault set (<name> 0x<code>)` | log(WARN), `actuator_fault_name` 필드 | fault가 난 actuator만 제어에서 제외되고 나머지 actuator는 제어를 계속합니다. fault가 풀리면 `actuator <index> fault cleared`가 INFO로 남습니다. 원인을 찾지 못하면 문의하십시오 |
| `E601` | `cannot <action>: hand faulted (E<code> <event>)` | `ros2 launch` 터미널, `~/run`·`~/stop`·`~/home`·`~/set_tactile_bias`·`~/reset_tactile_bias` 응답 | [16.3.3.4 Service가 E601을 반환함](#334-service가-e601을-반환함) |
| `E701` | `cannot connect hand: failed to start SDK threads (<reason>)` | `ros2 launch` 터미널, `~/reconnect` 응답 | process의 스레드·메모리 한도를 확인한 뒤 다시 실행하거나 `~/reconnect` service를 호출합니다. 반복되면 문의하십시오 |
| `E702` | `control loop terminated, quick stop sent without confirmation (<reason>)` | log(FATAL), `fault_code` 필드 `702` | SDK 내부 오류입니다. [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)대로 복구하고 문의하십시오 |
| `E703` | `event logging thread terminated (<reason>)` | log(FATAL) | SDK 내부 오류입니다. 제어는 계속되지만 이후의 사건은 log에 남지 않습니다. `hand_diagnostics` topic으로 상태를 확인하고 문의하십시오 |
| `E901` | `cannot <action>: unexpected failure (<detail>)` | `ros2 launch` 터미널, service 응답 | SDK 내부 오류입니다. 문의하십시오 |

### 3.2 연결

hardware component가 연결하거나 `~/reconnect` service가 다시 연결할 때 CAN interface를 열지 못하거나(E3xx)
로봇 핸드와 통신하지 못한(E4xx) 경우입니다.

#### 3.2.1 Hardware component configure 실패

실행 직후 hardware component가 `active` 상태가 되지 않고 `ros2 launch` 터미널에 SDK 문구가 ERROR로 남는 경우입니다.

```text
[left_hand_control]: [left] [E305] cannot connect hand: CAN interface 'can0' is down
```

```bash
ros2 control list_hardware_components
```

오류 번호의 백의 자리로 점검 대상을 나눕니다.

| 코드 | 의미 | 조치 |
|---|---|---|
| E3xx | CAN interface를 열지 못함 | [16.3.2.2 CAN 연결 확인](#322-can-연결-확인)대로 interface를 확인합니다 |
| E4xx | 로봇 핸드와 통신하지 못함 | 로봇 핸드 전원을 확인하고 [16.3.2.2 CAN 연결 확인](#322-can-연결-확인)대로 프레임을 확인합니다. 양손이면 [16.3.2.3 Interface에 왼손과 오른손이 바뀌어 연결됨](#323-interface에-왼손과-오른손이-바뀌어-연결됨)도 확인합니다 |
| 그 밖의 번호 | 번호마다 다름 | [16.3.1 오류 번호 목록](#31-오류-번호-목록)에서 찾습니다 |

원인을 해결한 뒤 `ros2 launch`를 다시 실행합니다. activate에서 `E501`·`E402`·`E601`로 실패하면
[16.3.3.1 run 실패](#331-run-실패)를 확인합니다. 오류 번호 없이 `cannot configure hand: <reason>`이 남으면
`controllers.yaml` 파일의 설정 초깃값이 잘못된 것입니다([16.2.4.2 설정이 거부됨](#242-설정이-거부됨)).

#### 3.2.2 CAN 연결 확인

CAN 연결은 [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)의 절차로 확인합니다. `candump`는 프레임
5개를 받으면 끝나고, 프레임이 오지 않으면 `Ctrl-C`로 종료합니다.

```bash
ip -details -statistics link show can0
candump -n 5 can0
```

`state`가 `ERROR-ACTIVE`이고 `berr-counter`가 오르지 않으며, 로봇 핸드 전원이 켜져 있을 때 `0x2xx`(왼손)
또는 `0x1xx`(오른손) 프레임이 들어오면 정상입니다. 아니면 다음 표로 조치합니다.

| 증상 | 원인 | 조치 |
|---|---|---|
| `can0`가 없거나, `DOWN` 상태이고 `<FD>`가 없음 | USB to CAN FD adapter를 뺐다가 다시 꽂아 bitrate와 CAN FD 설정이 사라짐 | [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 다시 실행하고, [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)으로 interface 이름과 왼손·오른손 대응을 다시 확인합니다 |
| `state`가 `BUS-OFF` | bus 오류가 쌓여 CAN controller가 송수신을 멈춤 | CAN cable 연결과 termination을 점검한 뒤 [4.1.3 Interface 활성화](04_can_fd_setup.md#13-interface-활성화)의 명령어를 다시 실행합니다 |
| `state`가 `ERROR-PASSIVE`이거나 `berr-counter`가 계속 오름 | CAN cable 연결·termination·bitrate 문제 | CAN cable 연결, termination, bitrate를 점검합니다 |
| 프레임이 들어오지 않음 | 로봇 핸드 전원이 꺼졌거나 CAN cable이 빠짐 | 전원과 CAN cable 연결을 점검합니다 |
| 다른 쪽의 ID가 들어옴(`can0`의 왼손 설정에 `0x1xx`) | interface와 로봇 핸드의 대응이 바뀜 | [16.3.2.3 Interface에 왼손과 오른손이 바뀌어 연결됨](#323-interface에-왼손과-오른손이-바뀌어-연결됨)대로 확인한 대응을 launch 인자로 줍니다 |

`left_hand_interface` launch 인자로 준 interface에는 왼손이, `right_hand_interface` launch 인자로 준 interface에는 오른손이 연결되어 있어야 합니다.

원인을 해결한 뒤, configure에서 실패했으면 `ros2 launch`를 다시 실행하고, `lifecycle` 필드가 `Faulted`이면 `~/reconnect` service를
호출합니다. `~/reconnect` service는 실행할 때 준 interface 이름으로 다시 연결합니다. adapter를 다시 꽂아 interface
이름이나 왼손·오른손 대응이 바뀌었으면 `ros2 launch`를 종료하고 바뀐 이름을 `{side}_hand_interface` launch 인자로 주어
다시 실행합니다.

프레임마다 500 Hz로 들어오는지는 [4.2 수신 주기 확인](04_can_fd_setup.md#2-수신-주기-확인)의
명령어로 확인합니다.

#### 3.2.3 Interface에 왼손과 오른손이 바뀌어 연결됨

기본값은 `left_hand_interface` launch 인자가 `can0`, `right_hand_interface` launch 인자가 `can1`입니다. 두
로봇 핸드가 반대로 연결되어 있거나, USB to CAN FD adapter를 다시 꽂거나 재부팅해 interface 이름이 바뀌면
hardware component의 configure가 다음 문구로 실패합니다.

```text
[left_hand_control]: [left] [E401] cannot connect hand: no data received from can0 within 300 ms
```

interface마다 `candump`로 ID를 확인합니다. `0x2xx`는 왼손, `0x1xx`는 오른손입니다.

```bash
candump -n 5 can0
candump -n 5 can1
```

확인한 대응을 launch 인자로 줍니다. 다음은 왼손이 `can1`, 오른손이 `can0`에 연결된 경우입니다. 어느 손이 어느 CAN
interface에 연결되어 있는지 확인하는 방법은 [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)에 있습니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can1 right_hand_interface:=can0 auto_home:=false
```

#### 3.2.4 reconnect 실패

```text
std_srvs.srv.Trigger_Response(success=False, message='[left] [E206] cannot reconnect hand: not faulted')
```

`~/reconnect` service는 `lifecycle` 필드가 `Faulted`일 때만 사용합니다. 현재 상태를 확인합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field lifecycle
```

| `lifecycle` | 조치 |
|---|---|
| `Stopped` | `~/reconnect` 대신 `~/run` service를 호출합니다 |
| `Connected`·`Running` | 이미 연결되어 있습니다. `Connected`이면 `~/run` service를 호출합니다 |
| `Faulted` | 응답의 `message` 필드에 있는 E3xx·E4xx 번호로 원인을 확인합니다. [16.3.2.2 CAN 연결 확인](#322-can-연결-확인)대로 전원과 CAN을 확인한 뒤 `~/reconnect` service를 다시 호출합니다. 실패하는 동안 `lifecycle` 값은 `Faulted`로 남습니다 |

성공하면 `lifecycle` 값이 `Connected`가 됩니다. [8.4.1 수동 복구](08_hand_operation.md#41-수동-복구)대로
`~/run` service를 호출하고, homing을 마친 뒤 명령을 다시 보냅니다.

### 3.3 제어

제어를 시작·정지하거나 homing할 때 나오는 오류입니다.

#### 3.3.1 run 실패

실행 직후 hardware component의 activate가 실패하거나 `~/run` service가 실패하는 경우입니다.

```text
[left] [E501] cannot run hand: actuators did not reach operation enabled within 4000 ms
```

| 오류 | 원인 | 조치 |
|---|---|---|
| `E501` | fault가 없는 actuator가 4000 ms 안에 모두 enable되지 않았거나, 모든 actuator가 fault 상태 | `actuator_fault_name` 필드나 log의 `[E504] actuator <index> fault set` 줄에서 fault가 있는 actuator를 확인하고 원인을 제거합니다 |
| `E402` | 제어를 시작하는 동안 CAN 통신이 끊김 | [16.3.2.2 CAN 연결 확인](#322-can-연결-확인)대로 확인합니다 |
| `E601` | `lifecycle` 필드가 `Faulted` | [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)대로 복구합니다 |

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field actuator_fault_name
```

`E501`이면 SDK가 stop을 요청하고, stop이 확인되면 `lifecycle` 값이 `Stopped`가 됩니다. 원인을
제거한 뒤 실행 직후에 실패했으면 `ros2 launch`를 다시 실행하고, `~/run` service에서 실패했으면 `~/run` service를 다시
호출합니다. 원인을 찾지 못하면 문의하십시오.

#### 3.3.2 Homing이 끝나지 않음

`~/home` service 응답의 `success` 값이 `True`이면 homing 시작 요청이 성공한 것이고, homing이 끝난 것은
아닙니다. 완료는 `homing_state` 필드 값이 `Succeeded`로 바뀌는 것으로 확인합니다([8.2.3 Home](08_hand_operation.md#23-home)).

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

| `homing_state` | 조치 |
|---|---|
| `InProgress` | 진행 중입니다. 단계마다 제한 시간이 있어 끝나지 않는 단계는 `Failed`로 끝납니다. `InProgress`가 계속되면 `control_cycles` 필드의 증가 여부와 오류 log를 확인합니다 |
| `Failed` | 아래 log 줄과 `actuator_fault_name` 필드로 원인을 확인합니다 |
| `NotRun` | 아래 "`NotRun`으로 돌아간 경우"를 확인합니다 |

homing이 실패하면 log에 다음 줄이 WARN으로 남습니다. `<list>`는 실패한 actuator 인덱스입니다
([1.2.3 Actuator](01_specification.md#23-actuator)).

```text
[left] [E502] homing failed at step (<k>/3) <step>: <reason> (actuators <list>)
```

| `<reason>` | 의미 |
|---|---|
| `no actuator could be brought under control` | 제한 시간 안에 어느 actuator도 enable되지 않았거나, 모든 actuator가 `{side}_hand_disabled_actuators` launch 인자에 지정됨 |
| `some actuators could not be prepared for homing` | homing 준비가 제한 시간 안에 끝나지 않음 |
| `some actuators reported a homing error` | actuator가 homing 오류를 보고함 |
| `some actuators did not finish homing` | homing을 시작한 뒤 제한 시간 안에 actuator가 완료를 알리지 않음 |

원인을 제거한 뒤 `~/home` service를 다시 호출합니다. 같은 실패가 반복되면 문의하십시오.

`NotRun`으로 돌아간 원인은 2가지입니다.

- 직전에 `~/reconnect` service를 호출한 경우입니다. `~/run` service를 호출합니다. `auto_home` launch 인자가
  `false`이면 이어서 `~/home` service를 호출합니다.
- `auto_reconnect` launch 인자가 `true`이고 SDK가 통신을 자동으로 복구한 경우입니다. log에
  `[left] auto-reconnect succeeded on can0, control resumed`가 남고, `auto_reconnect_home` launch 인자가
  `false`이면 `lifecycle` 필드가 homing 없이 `Running`으로 돌아갑니다. `homing_state` 값이 `InProgress`가 아니면
  `~/home` service를 호출합니다([16.3.4.3 자동 복구](#343-자동-복구)).

#### 3.3.3 stop 실패

```text
[left] [E503] cannot stop hand: actuators did not reach quick stop within 500 ms
[left] [E403] cannot stop hand: quick stop not confirmed (CAN communication failed)
```

`~/stop` service가 500 ms 안에 actuator의 stop을 확인하지 못하면 `success` 필드가 `False`이고
`message` 필드에 E503 또는 E403 문구가 담기며, `lifecycle` 값은 `Running`으로 남습니다. actuator가 마지막
명령을 유지하고 있을 수 있습니다. 정지 동작은 [8.2.2 Stop](08_hand_operation.md#22-stop)에
있습니다.

> [!WARNING]
> `~/stop` service를 다시 호출하고, 그래도 실패하면 로봇 핸드의 전원을 차단하십시오. CAN이 끊긴 상태라면
> SDK가 stop을 로봇 핸드로 전송하지 못합니다.

`[E204] cannot stop hand: not running`은 제어를 시작하지 않은 `Connected` 상태라는 뜻이므로 조치하지 않습니다.
`Faulted` 상태에서는 `~/stop` service가 E601로 거부됩니다([16.3.3.4 Service가 E601을 반환함](#334-service가-e601을-반환함)).

로봇 핸드를 멈출 때는 `~/stop` service를 호출합니다. 다음 동작으로는 로봇 핸드가 정지하지 않습니다.

| 조치 | 결과 |
|---|---|
| 명령을 보내던 publisher 종료 | 로봇 핸드가 마지막 명령을 유지합니다 |
| command controller를 모두 비활성화 | SDK가 effort `0`을 보내지만 actuator는 enable 상태로 남습니다 |
| `ros2 launch`를 `Ctrl-C`로 종료 | SDK가 stop을 요청하지만, 실패해도 log에만 남습니다 |
| `SIGKILL`, 터미널 닫기, 네트워크 단절 | stop이 확인되지 않습니다 |

#### 3.3.4 Service가 E601을 반환함

```text
std_srvs.srv.Trigger_Response(success=False, message='[left] [E601] cannot run hand: hand faulted (E404 communication lost)')
```

`lifecycle` 필드가 `Faulted`여서 `~/reconnect`가 아닌 service가 거부된 것입니다. 괄호 안은 `Faulted` 상태가 된
원인의 번호와 사건입니다(`E404 communication lost`, `E405 CAN TX failed`, `E702 control loop terminated`).
[16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)대로 복구합니다. 괄호 없이 `hand faulted`로
끝나면 SDK 내부 오류이므로 복구한 뒤 문의하십시오.

`Faulted` 상태에서는 `~/stop` service도 거부됩니다. 로봇 핸드가 움직이고 있으면 전원을 차단하십시오.

### 3.4 Fault와 복구

#### 3.4.1 로봇 핸드가 Faulted 상태임

`lifecycle` 필드가 `Faulted`이면 통신 오류나 SDK 내부 오류로 제어가 끝난 상태입니다. `fault_code` 필드로
원인을 확인합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field fault_code
```

| `fault_code` | Log | 원인 |
|---|---|---|
| `404` | `[left] [E404] communication lost (no RX)` | 로봇 핸드의 프레임을 받지 못함 |
| `405` | `[left] [E405] CAN TX failed (errno <number>: <text>)` | CAN 송신 실패 |
| `702` | `[left] [E702] control loop terminated, quick stop sent without confirmation (<reason>)` | SDK 내부 오류 |

E404 log 줄의 `no RX` 뒤에 `, last RX error: conflicting command`가 붙으면, 연결한 뒤 다른 프로그램이 같은
로봇 핸드에 명령을 보낸 적이 있는 것입니다. 다른 프로그램을 끝낸 뒤 복구합니다.

복구는 [8.4.1 수동 복구](08_hand_operation.md#41-수동-복구)대로 합니다.

#### 3.4.2 Topic은 계속 발행되지만 로봇 핸드가 멈춤

broadcaster는 마지막 관측값을 같은 주기로 반복 발행하므로 topic이 계속 와도 SDK가 정지한 상태일 수
있습니다. `lifecycle`·`control_cycles` 필드 값의 변화로 판단합니다. `ros2 topic echo` 명령어는 `Ctrl-C`로 종료합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics
```

`lifecycle` 값이 `Faulted`이면 통신 오류나 제어·통신 루프 예외로 정지한 것이고, `control_cycles` 값이
`Faulted` 상태로 전이한 시점부터 멈춥니다. 원인과 복구는 [16.3.4.1 로봇 핸드가 Faulted 상태임](#341-로봇-핸드가-faulted-상태임)에
있습니다. `auto_reconnect` launch 인자가 `true`이면 복구 중에도 마지막 관측값이 반복 발행됩니다.

#### 3.4.3 자동 복구

`auto_reconnect:=true`로 실행했는데 `lifecycle` 값이 `Faulted`로 남는 경우입니다. 재시도 중이면 log에
다음 줄이 남고, 통신이 다시 연결되면 `lifecycle` 값이 `Running`으로 돌아갑니다.

```text
[left] auto-reconnect started, retrying communication until it recovers
```

다음 2가지 경우에는 자동 복구가 동작하지 않습니다.

- `fault_code` 값이 `702`인 경우
- `auto_reconnect_timeout_ms` launch 인자에 준 시간 안에 통신이 다시 연결되지 않아 다음 줄이 남은 경우. 기본값
  `0`은 시간 제한 없이 재시도합니다.

```text
[left] [E406] auto-reconnect timed out
```

자동 복구가 동작하지 않으면 [8.4.1 수동 복구](08_hand_operation.md#41-수동-복구)대로 복구합니다. 자동 복구의
동작은 [8.4.2 자동 복구](08_hand_operation.md#42-자동-복구)에 있습니다.

`auto_reconnect_home=false`여도 자동 복구 직후 homing이 시작될 수 있습니다. `auto_home=true`이고 마지막으로
성공한 `~/run` service를 homing이 끝난 상태에서 호출했다면 wrapper가 복구 직후 homing을 시작합니다.
`~/home` service를 호출하기 전에 `homing_state` 값이 `InProgress`인지 확인하십시오.

## 4. 문의 자료

원인을 찾지 못해 문의할 때 다음을 함께 보냅니다.

- `aidin-hand2-ros2`의 git commit, `ros2 pkg list | grep aidin_hand2_`의 package 목록
- 설치된 SDK 버전(`grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake`)
- Ubuntu, ROS 2 distribution, `uname -a`
- `ros2 launch` 명령어와 인자 파일
- `ros2 doctor --report`
- `ros2 control list_hardware_components`와 `ros2 control list_controllers`의 출력
- `hand_state`와 `hand_diagnostics` topic의 sample 또는 bag
- `/rosout` topic과 `journalctl -b`
- `ip -details -statistics link show can0`과 `candump` 기록
- 재현 순서와 취한 안전 조치
