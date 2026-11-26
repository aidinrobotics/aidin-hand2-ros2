[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Launch 파일과 설정

로봇 핸드를 실행하는 launch 파일의 인자와 controller 설정을 정합니다. 어느 손을 어느 CAN interface로 실행할지, model,
사용하지 않을 actuator, CPU affinity, 자동 homing, log level을 지정하고 자주 쓰는 값을 파일에 저장합니다.
controller 설정 파일과 GUI 연결도 이 문서에서 다룹니다. 먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

이 문서는 [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md) package를 다룹니다. 예제는 왼손과
CAN interface `can0`을 사용하며 `{side}`는 `left` 또는 `right`입니다. `ros2 launch`는 한 터미널에서 계속 실행하고,
나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

## 목차

&nbsp;&nbsp;[**1. Launch 파일**](#1-launch-파일)<br>
&nbsp;&nbsp;[**2. 인자**](#2-인자)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 인자 목록](#21-인자-목록)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 인자 지정 방법](#22-인자-지정-방법)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.1 커맨드 라인](#221-커맨드-라인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.2 인자 파일](#222-인자-파일)<br>
&nbsp;&nbsp;[**3. Controller 설정**](#3-controller-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 설정 목록](#31-설정-목록)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 설정 방법](#32-설정-방법)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.1 Controller 파일](#321-controller-파일)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.2 실행 중 변경](#322-실행-중-변경)<br>
&nbsp;&nbsp;[**4. GUI bridge**](#4-gui-bridge)

## 1. Launch 파일

`aidin_hand2_bringup` package는 다음 launch 파일을 제공합니다.

| Launch 파일 | 용도 | 문서 |
|---|---|---|
| `aidin_hand2.launch.py` | 로봇 핸드와 controller를 실행합니다 | [7.2 인자](#2-인자) |
| `aidin_hand2_mock.launch.py` | 로봇 핸드 없이 mock hardware component로 실행합니다 | [12.2 실행](12_run_without_the_robot_hand.md#2-실행) |
| `aidin_hand2_controllers.launch.py` | 이미 실행 중인 controller_manager에 controller만 spawn합니다 | [14.2 Launch 파일에 include 추가](14_ros2_control_integration.md#2-launch-파일에-include-추가) |
| `gui_bridge.launch.py` | GUI가 접속하는 rosbridge를 실행합니다 | [7.4 GUI bridge](#4-gui-bridge) |

`aidin_hand2.launch.py`와 `aidin_hand2_mock.launch.py`는 같은 node·controller 이름을 쓰므로 함께 실행하지
않습니다. 하나를 종료한 뒤 다른 하나를 실행하십시오.

## 2. 인자

### 2.1 인자 목록

이름에 `left`·`right`가 들어간 인자는 그 손에만, 나머지는 양손에 함께 적용됩니다.

| 인자 | 기본값 | 설명 |
|---|---|---|
| `use_left_hand` | `true` | 왼손을 실행합니다. hardware component 이름은 `left_hand_control`입니다 |
| `use_right_hand` | `true` | 오른손을 실행합니다. hardware component 이름은 `right_hand_control`입니다 |
| `left_hand_interface` | `can0` | 왼손의 CAN interface |
| `right_hand_interface` | `can1` | 오른손의 CAN interface |
| `left_hand_model` | `gen2` | 왼손의 model. `gen2` 또는 `gen2b` |
| `right_hand_model` | `gen2` | 오른손의 model. `gen2` 또는 `gen2b` |
| `left_hand_disabled_actuators` | `""` | 왼손에서 사용하지 않을 [actuator 인덱스](01_specification.md#23-actuator). `7,8,9`처럼 공백 없이 쉼표로 구분합니다 |
| `right_hand_disabled_actuators` | `""` | 오른손에서 사용하지 않을 [actuator 인덱스](01_specification.md#23-actuator). `7,8,9`처럼 공백 없이 쉼표로 구분합니다 |
| `left_hand_cpu_affinity` | `-1` | 왼손 제어·통신 루프의 CPU affinity. `-1`이면 지정하지 않습니다 |
| `right_hand_cpu_affinity` | `-1` | 오른손 제어·통신 루프의 CPU affinity. `-1`이면 지정하지 않습니다 |
| `auto_home` | `true` | homing을 마치지 않은 상태에서 실행하거나 `~/run` service를 호출하면 homing을 시작합니다. [8.2.3 Home](08_hand_operation.md#23-home) |
| `auto_reconnect` | `false` | 통신 오류가 발생하면 SDK가 다시 연결합니다. [8.4.2 자동 복구](08_hand_operation.md#42-자동-복구) |
| `auto_reconnect_timeout_ms` | `0` | 자동 재연결을 포기하기까지의 시간 [ms]. `0`은 제한하지 않습니다 |
| `auto_reconnect_home` | `false` | 자동 재연결 뒤 homing을 시작합니다 |
| `log_level` | `info` | `ros2_control_node`와 SDK의 log level. `debug`·`info`·`warn`·`error`·`fatal` 중 하나. 한 손만 바꾸려면 `left_hand_control:=debug`처럼 hardware component 이름을 앞에 붙입니다 |
| `controllers_file` | `""` | controller 설정 파일의 경로. 비우면 설치된 `controllers.yaml`을 씁니다. [7.3.2.1 Controller 파일](#321-controller-파일) |
| `config` | `hand_bringup.yaml` | 인자 값을 담은 파일의 경로. [7.2.2.2 인자 파일](#222-인자-파일) |

`ros2 launch --show-args`는 `config` 인자만 표시하므로 전체 인자는 위 표를 보십시오.

### 2.2 인자 지정 방법

인자는 명령어 뒤에 `key:=value`로 붙입니다. 값을 하나씩 적거나, 값을 모은 파일을 `config` 인자로 넘깁니다.
controller 설정 파일은 `controllers_file` 인자로 넘깁니다([7.3.2.1 Controller 파일](#321-controller-파일)). 인자는 `aidin_hand2.launch.py`를 실행할 때 한 번 적용되므로, 값을
바꾸려면 종료하고 다시 실행합니다.

같은 인자를 여러 곳에서 주면 다음 순서로 앞의 값이 우선합니다.

```text
명령의 key:=value  ▸  인자 파일  ▸  2.1 표의 기본값
```

#### 2.2.1 커맨드 라인

다음은 모든 인자를 기본값으로 적은 명령어입니다. 이 명령어를 복사해 값을 바꿔 씁니다.

> [!WARNING]
> `aidin_hand2.launch.py`를 실행하면 actuator가 enable되어 토크가 걸립니다. 아래 명령어에는 기본값인 `auto_home:=true`가 들어 있어
> 그대로 실행하면 실행 직후 AIDIN Hand Gen2가 hard stop까지 움직입니다. 주변을 비운 뒤 실행하십시오.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_left_hand:=true use_right_hand:=true \
  left_hand_interface:=can0 right_hand_interface:=can1 \
  left_hand_model:=gen2 right_hand_model:=gen2 \
  left_hand_disabled_actuators:="" right_hand_disabled_actuators:="" \
  left_hand_cpu_affinity:=-1 right_hand_cpu_affinity:=-1 \
  auto_home:=true \
  auto_reconnect:=false auto_reconnect_timeout_ms:=0 auto_reconnect_home:=false \
  log_level:=info \
  controllers_file:=""
```

다음 값은 연결한 로봇 핸드와 컴퓨터에 맞게 직접 정합니다.

- `use_left_hand`·`use_right_hand`: 연결하지 않은 손은 `false`로 둡니다.
- `left_hand_interface`·`right_hand_interface`: interface 이름과 어느 손이 연결되어 있는지는 컴퓨터마다
  다릅니다. [4.1.4 연결 확인](04_can_fd_setup.md#14-연결-확인)에서 `candump`로 확인한 대로 씁니다.
- `left_hand_model`·`right_hand_model`: 로봇 핸드를 전달할 때 `gen2b`로 안내받았으면 `gen2b`, 그 외에는 `gen2`를 씁니다.
- `auto_home`: `true`이면 실행 직후 로봇 핸드가 움직입니다. 직접 homing하려면 `false`로 두고 `~/home` service를
  호출합니다([8.2.3 Home](08_hand_operation.md#23-home)).

나머지 인자는 필요할 때만 바꿉니다. 기본값과 같은 인자는 빼도 되므로 실제 명령어에는 바꾼 값만 적습니다.
다음은 왼손만 `can0`에서 homing 없이 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

#### 2.2.2 인자 파일

자주 쓰는 인자 값은 파일에 적어 두고 `config` 인자로 넘깁니다.

- `config` 인자를 주지 않으면 `aidin_hand2_bringup` package의 `config/hand_bringup.yaml`을 읽습니다. 이 파일의
  값은 [7.2.1 인자 목록](#21-인자-목록) 표의 기본값과 같습니다.
- 사용자 파일에는 바꿀 키만 적으면 되고, 적지 않은 키는 기본값을 씁니다.

다음은 왼손만 `can0`에서 homing 없이 실행하는 인자 파일입니다. 키 이름은 인자 이름과 같고, 파일 이름과
위치는 자유롭게 정합니다. 이 예에서는 홈 디렉터리에 `my_hand.yaml`로 저장합니다.

```yaml
use_right_hand: false
left_hand_interface: can0
auto_home: false
```

> [!WARNING]
> 다음 경우 `aidin_hand2.launch.py`는 오류 없이 실행되고 해당 값을 무시합니다. 기본값은 양손을 `auto_home=true`로 실행하므로
> 로봇 핸드가 실행 직후 움직일 수 있습니다.
>
> - `config` 경로에 파일이 없으면 파일 전체를 무시합니다. 경로는 절대 경로로 적고, `~`는 shell이 펼치지
>   않으므로 `$HOME`을 씁니다.
> - 키 이름이 인자 이름과 다르면 그 키를 무시합니다.

`my_hand.yaml`로 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py config:=$HOME/my_hand.yaml
```

다른 터미널에서 hardware component 목록을 확인합니다.

```bash
ros2 control list_hardware_components
```

`left_hand_control` 하나만 나오면 인자 파일이 적용된 것입니다. `right_hand_control`도 나오면 파일을 읽지
못한 것이므로 경로를 확인하십시오.

## 3. Controller 설정

controller 설정은 controller 파일에 있고, controller_manager가 시작할 때 읽습니다. 그중 hardware node의 parameter는 실행 중에도
바꿀 수 있습니다.

### 3.1 설정 목록

controller 파일의 블록과 키입니다. 기본 파일은
[aidin_hand2_bringup/config/controllers.yaml](../../aidin_hand2_bringup/config/controllers.yaml)입니다.

다음 값은 실행 중에 바꿀 수 없습니다.

| 블록 | 키 | 타입 | 기본값 | 설명 |
|---|---|---|---|---|
| `controller_manager` | `update_rate` | `int` | `500` | controller_manager의 주기 [Hz]. 로봇 핸드의 제어 주기(500 Hz)보다 낮으면 명령이 계단 입력으로 전달됩니다 |
| `controller_manager` | `lock_memory` | `bool` | 주석 처리됨 | memory lock. 쓰려면 주석을 풉니다 |
| `controller_manager` | `cpu_affinity` | `int` | 주석 처리됨 | CPU affinity. 쓰려면 주석을 풀고 `{side}_hand_cpu_affinity` 인자와 다른 CPU를 지정합니다 |
| `joint_state_broadcaster` | `update_rate` | `int` | `100` | `/joint_states` topic의 발행 주기 [Hz] |
| `{side}_hand_state_broadcaster` | `update_rate` | `int` | `100` | `hand_state` topic의 발행 주기 [Hz] |
| `{side}_diagnostics_broadcaster` | `update_rate` | `int` | `20` | `hand_diagnostics` topic의 발행 주기 [Hz] |

다음 값은 `{side}_hand_control` 블록에 있는 hardware node `/{side}_hand_control`의 parameter이며, 실행 중에도
바꿀 수 있습니다.

| Parameter | 타입 | 기본값 | 허용 값 | 설명 |
|---|---|---|---|---|
| `max_effort` | `double[]` | `1000.0` × 16 | `[0, 2000]` | actuator effort 상한. 정격 전류(400 mA)의 0.1% 단위이며 `1000`이 400 mA입니다. 모든 command controller에 적용됩니다 |
| `joint_position_controller.filter_enabled` | `bool` | `true` | `true`·`false` | `false`이면 명령의 filter와 deadband를 생략합니다 |
| `joint_position_controller.cutoff_freq` | `double` | `10.0` | `0` 이상 | 명령 filter의 차단 주파수 [Hz]. `0`이면 filter를 생략합니다 |
| `joint_position_controller.deadband` | `double` | `0.000873` | `0` 이상 | 목표 deadband [rad]. `0`이면 생략합니다 |
| `joint_impedance_controller.stiffness` | `double[]` | `0.8` × 16 | `[0, 1]` | active joint별 stiffness. `1`이 최대입니다 |
| `joint_impedance_controller.filter_enabled` | `bool` | `true` | `true`·`false` | `false`이면 명령의 filter를 생략합니다 |
| `joint_impedance_controller.cutoff_freq` | `double` | `10.0` | `0` 이상 | 명령 filter의 차단 주파수 [Hz]. `0`이면 filter를 생략합니다 |

- 배열 parameter는 값이 1개면 16개 항목에 같은 값을, 16개면 항목마다 다른 값을 적용합니다. `max_effort` parameter는
  actuator 순서, `stiffness` parameter는 active joint 순서입니다([1.2 Joint와 actuator](01_specification.md#2-joint와-actuator)).
- `double` 값에는 소수점을 붙이고(`1000` 대신 `1000.0`), 유한한 값만 받습니다.

### 3.2 설정 방법

모든 값은 controller 파일로 정하고, hardware node의 parameter는 실행 중에 `ros2 param set`으로도 바꿉니다.

#### 3.2.1 Controller 파일

기본 파일을 복사해 고친 뒤 `aidin_hand2.launch.py`에 넘깁니다. 다음은 홈 디렉터리에 `my_controllers.yaml`로 복사하는 예입니다.

```bash
cp $(ros2 pkg prefix --share aidin_hand2_bringup)/config/controllers.yaml $HOME/my_controllers.yaml
```

고친 파일의 경로는 `controllers_file` 인자로 넘기며, 절대 경로로 적습니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  controllers_file:=$HOME/my_controllers.yaml
```

인자 파일([7.2.2.2 인자 파일](#222-인자-파일))에 적을 때는 같은 이름의 키를 씁니다. YAML 파일에는 `$HOME`과
`~`를 쓸 수 없으므로 전체 경로를 적습니다.

```yaml
controllers_file: /home/user/my_controllers.yaml
```

hardware node의 parameter가 형식이나 범위에 맞지 않으면 hardware node가 `cannot configure hand:`로 시작하는 오류를
남기고 로봇 핸드에 연결하지 않습니다.

#### 3.2.2 실행 중 변경

hardware node의 parameter는 `ros2 param set`으로 바꿉니다. 다음은 parameter마다 값을 바꾸는 예이며, 필요한 줄만
실행합니다.

```bash
ros2 param set /left_hand_control max_effort "[800.0]"
ros2 param set /left_hand_control joint_position_controller.filter_enabled false
ros2 param set /left_hand_control joint_position_controller.cutoff_freq 5.0
ros2 param set /left_hand_control joint_position_controller.deadband 0.001
ros2 param set /left_hand_control joint_impedance_controller.stiffness "[0.5]"
ros2 param set /left_hand_control joint_impedance_controller.filter_enabled false
ros2 param set /left_hand_control joint_impedance_controller.cutoff_freq 5.0
```

배열 parameter에 항목마다 다른 값을 줄 때는 16개를 모두 적습니다. 다음은 thumb actuator 4개만 `1000.0`으로 두고
나머지를 `800.0`으로 낮추는 예입니다.

```bash
ros2 param set /left_hand_control max_effort \
  "[1000.0, 1000.0, 1000.0, 1000.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0]"
```

현재 값은 `ros2 param get`으로 읽습니다.

```bash
ros2 param get /left_hand_control max_effort
```

- 바꾼 값은 다음 제어 주기부터 적용됩니다. 정지 중에도 바꿀 수 있고 `~/reconnect` 뒤에도 유지되며, `ros2 launch`를
  다시 실행하면 파일의 값으로 돌아갑니다.
- 거부되면 `ros2 param set`이 `Setting parameter failed:` 뒤에 이유를 출력하고 어느 값도 바뀌지 않습니다.
  `[1000]`·`20`처럼 소수점이 없는 값은 `Wrong parameter type`으로 거부됩니다.
- SDK에 적용된 값은 [10.4 적용된 설정](10_state.md#4-적용된-설정)에서 확인합니다.

## 4. GUI bridge

`gui_bridge.launch.py`는 GUI의 `web_bridge`가 접속하는 `rosbridge_websocket`을 실행합니다.
`aidin_hand2.launch.py`와 별도의 터미널에서 실행하며, 어느 쪽을 먼저 실행해도 됩니다.

| 인자 | 기본값 | 설명 |
|---|---|---|
| `port` | `26351` | 접속을 받을 포트 |
| `address` | `""` | 접속을 받을 주소. 빈 값은 모든 네트워크 interface, `127.0.0.1`은 같은 PC에서 오는 접속만 받습니다 |

> [!WARNING]
> `address` 인자가 기본값이면 rosbridge가 모든 네트워크 interface에서 접속을 받으므로, 같은 네트워크의 누구나
> 로봇 핸드에 명령을 보낼 수 있습니다. 신뢰할 수 있는 격리 네트워크에서만 쓰고, GUI가 같은 PC에서만
> 실행되면 `address:=127.0.0.1`로 실행하십시오.

다음은 기본값으로 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py
```

GUI 프로필의 `ip`에는 `gui_bridge.launch.py`를 실행한 PC의 주소를 적습니다.

- GUI가 같은 PC에서 실행되면 `localhost`
- GUI가 다른 PC에서 실행되면 그 PC의 IP(예: `192.168.0.10`)
- `port` 인자를 바꿨으면 주소 뒤에 그 포트(예: `192.168.0.10:26352`)

rosbridge는 GUI가 쓰는 topic과 service만 허용하고, 그 밖의 요청은 `No match found` 경고를 남기고 거절합니다.

GUI가 접속하지 못하면 [16.2.2.7 GUI가 rosbridge에 접속하지 못함](16_troubleshooting.md#227-gui가-rosbridge에-접속하지-못함)을
확인하십시오.
