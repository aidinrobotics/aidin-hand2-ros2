[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Launch and configuration

로봇 핸드를 이 컴퓨터에서 어떻게 실행할지 정합니다. launch 파일을 고르고, 어느 손을 어느 CAN interface로
실행할지와 model·자동 homing·CPU 고정·사용하지 않을 actuator·log level을 launch 인자와 자기 config 파일로
지정합니다. controller 설정 파일과 GUI 연결용 bridge도 이 문서에서 다룹니다.

먼저 [First run](04_first_run.md)으로 로봇 핸드 한 손의 실행과 정지를 확인하십시오.

예제는 왼손을 사용하며 로봇 핸드의 CAN interface는 `can0`입니다. `{side}`는 `left` 또는 `right`입니다.
launch는 한 터미널에서 계속 실행하고 나머지 명령은 다른 터미널에서 실행합니다.
새 터미널을 열 때마다 ROS 2와 workspace 환경을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. Launch files**](#1-launch-files)<br>
&nbsp;&nbsp;[**2. Arguments**](#2-arguments)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Argument list](#21-argument-list)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Config file](#22-config-file)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 What the launch starts](#23-what-the-launch-starts)<br>
&nbsp;&nbsp;[**3. Both hands**](#3-both-hands)<br>
&nbsp;&nbsp;[**4. Controller configuration**](#4-controller-configuration)<br>
&nbsp;&nbsp;[**5. GUI bridge**](#5-gui-bridge)

## 1. Launch files

launch 파일은 [aidin_hand2_bringup/launch/](../../aidin_hand2_bringup/launch)에 있습니다.
로봇 핸드 실행, mock 실행, controller 실행, GUI 연결에 각각 사용합니다. 모델만 보는 launch는
`aidin_hand2_description` package에 있습니다.

| Launch | Package | Purpose | Details |
|---|---|---|---|
| `aidin_hand2.launch.py` | `aidin_hand2_bringup` | 로봇 핸드. hardware component와 controller 전체 | [2. Arguments](#2-arguments) |
| `aidin_hand2_mock.launch.py` | `aidin_hand2_bringup` | mock. CAN·drive 없이 controller 확인. CAN·homing·model 인자는 없습니다 | [2. Launch](09_run_without_the_robot_hand.md#2-launch) |
| `aidin_hand2_controllers.launch.py` | `aidin_hand2_bringup` | 이미 실행 중인 controller_manager에 controller만 spawn. `aidin_hand2.launch.py`도 이 파일을 include합니다 | [4. Launch](10_add_to_your_robot.md#4-launch) |
| `gui_bridge.launch.py` | `aidin_hand2_bringup` | GUI용 rosbridge WebSocket | [5. GUI bridge](#5-gui-bridge) |
| `description.launch.py` | `aidin_hand2_description` | hardware 없이 URDF만 RViz에 표시 | [6. View the model](10_add_to_your_robot.md#6-view-the-model) |

`aidin_hand2.launch.py`와 `aidin_hand2_mock.launch.py`는 같은 node·controller 이름을 사용하므로 함께
실행하지 않습니다. 하나를 종료한 뒤 다른 하나를 실행하십시오.

## 2. Arguments

`aidin_hand2.launch.py`는 로봇 핸드를 단독으로 실행하는 launch입니다. `aidin_hand2.urdf.xacro`로
`robot_description`을 만들고 `ros2_control_node`, `robot_state_publisher`, controller spawner를 실행합니다.
RViz는 포함하지 않습니다.

인자는 명령 뒤에 `key:=value`로 붙입니다. launch 인자는 실행할 때 한 번 적용되므로, 값을 바꾸려면 실행 중인
launch를 종료하고 다시 실행합니다. 종료 순서는 [5. Shutdown](06_hand_operation.md#5-shutdown)에 있습니다.

> [!WARNING]
> launch를 실행하면 actuator가 enable되어 토크가 걸립니다. `auto_home`의 기본값은 `true`이므로 인자로
> 끄지 않으면 launch 직후 AIDIN Hand Gen2가 hard stop까지 움직입니다. 주변을 비운 뒤 실행하십시오.

다음은 왼손만 `can0`에서 homing 없이 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

### 2.1 Argument list

`config`를 뺀 인자 15개의 기본값은 config 파일(기본은 `hand_bringup.yaml`)에서 전달됩니다
([2.2 Config file](#22-config-file)). `auto_home`·`log_level` 인자와 이름이 `auto_reconnect`로 시작하는 인자
셋은 양손 공통이고, 나머지는 이름의 `left`·`right`로 손을 구별합니다.

`Macro argument` 열은 launch가 그 값을 넘기는 `aidin_hand2_ros2_control` xacro 매크로 인자입니다.
자기 로봇의 URDF에서 매크로를 직접 호출할 때는 같은 값을 이 이름으로 지정합니다.

| Argument | Default | Macro argument | Description |
|---|---|---|---|
| `use_left_hand` | `true` | — | 왼손의 모델과 hardware component `left_hand_control`을 만듭니다 |
| `use_right_hand` | `true` | — | 오른손의 모델과 hardware component `right_hand_control`을 만듭니다 |
| `left_hand_interface` | `can0` | `can_interface` | 왼손 CAN interface |
| `right_hand_interface` | `can1` | `can_interface` | 오른손 CAN interface |
| `left_hand_model` | `gen2` | `hand_model` | 왼손의 model. `gen2` 또는 `gen2b` |
| `right_hand_model` | `gen2` | `hand_model` | 오른손의 model. `gen2` 또는 `gen2b` |
| `left_hand_cpu_affinity` | `-1` | `rt_cpu_affinity` | 왼손 제어·통신 루프를 고정할 CPU 번호. `-1`은 고정 안 함 |
| `right_hand_cpu_affinity` | `-1` | `rt_cpu_affinity` | 오른손 제어·통신 루프를 고정할 CPU 번호. `-1`은 고정 안 함 |
| `left_hand_disabled_actuators` | `""` | `disabled_actuators` | 왼손에서 사용하지 않을 actuator index. `0,1,2,3`처럼 쉼표로 구분 |
| `right_hand_disabled_actuators` | `""` | `disabled_actuators` | 오른손에서 사용하지 않을 actuator index. `0,1,2,3`처럼 쉼표로 구분 |
| `auto_home` | `true` | `auto_home` | launch 직후 hardware component가 activate될 때와 `~/run` service가 성공한 뒤, `homing_state` 값이 `Succeeded`가 아니면 homing을 한 번 시작합니다. AIDIN Hand Gen2가 움직입니다 |
| `auto_reconnect` | `false` | `auto_reconnect` | 통신 오류가 발생하면 SDK가 재연결을 반복 시도합니다 |
| `auto_reconnect_timeout_ms` | `0` | `auto_reconnect_timeout_ms` | 자동 재연결 제한 시간 [ms]. `0`은 제한 없음 |
| `auto_reconnect_home` | `false` | `auto_reconnect_home` | 자동 재연결 뒤 homing을 수행합니다 |
| `log_level` | `info` | — | `ros2_control_node`의 log level. `debug`·`info`·`warn`·`error`·`fatal` 중 하나 |
| `config` | `<share>/config/hand_bringup.yaml` | — | 위 인자의 기본값을 담은 YAML 경로. `<share>`는 `aidin_hand2_bringup` package의 share 디렉터리 |

model은 로봇 핸드를 전달할 때 함께 알려 줍니다. kinematics를 정하므로 실제 로봇 핸드와 맞게 지정하십시오.
값이 `gen2`·`gen2b`가 아니거나 숫자 인자에 숫자가 아닌 값을 주면 그 손의 hardware component를 만들지 못하고
`ros2_control_node`가 종료되어 어느 손도 시작하지 않습니다. 이때 남는 문구는
[3. Launch](12_troubleshooting.md#3-launch)에 있습니다.

homing이 시작되는 조건과 실패 처리는 [4. Homing](06_hand_operation.md#4-homing)에, 자동 재연결의 동작과
복구 뒤 상태는 [6.3 Automatic recovery](06_hand_operation.md#63-automatic-recovery)에 있습니다.

`{side}_hand_cpu_affinity`는 그 손의 SDK 제어·통신 루프 thread를 고정할 CPU 번호입니다. CPU 번호는
`nproc`과 `lscpu --extended`로 확인합니다. 없는 CPU 번호를 주면 SDK가 경고 없이 요청을 버립니다.
launch 터미널에 나오는 `Connection Info` 블록의 `affinity` 줄과 `cpu` 줄의 값이 같으면 적용된 것입니다.

`{side}_hand_disabled_actuators`에 지정한 actuator는 enable하지 않고, fault로 보고하지 않으며, homing에서도
제외합니다. 물리적으로 없는 actuator나 고장으로 당장 쓰지 않을 actuator를 뺄 때 쓰며, 되도록 finger 단위로
지정합니다. index와 actuator 이름의 대응은 다음과 같습니다. joint 이름까지 포함한 순서표는
[4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)에 있습니다.

```text
0..3    thumb_actuator0..3
4..6    index_actuator1..3
7..9    middle_actuator1..3
10..12  ring_actuator1..3
13..15  baby_actuator1..3
```

index는 공백 없이 쉼표로만 구분합니다. launch가 공백에서 인자를 나누므로 `7, 8`처럼 쓰면
`robot_description`을 만들지 못하고 `executed command failed`로 종료합니다. `0`~`15` 밖의 index는 SDK가
`disabled_actuators: ignoring out-of-range index <n>` 경고를 남기고 무시합니다.

`log_level`은 `ros2_control_node`의 log level이고, SDK가 남기는 줄도 이 값을 따릅니다. log는 launch를 실행한
터미널과 `/rosout` topic에 나옵니다. 로봇 핸드마다 hardware component의 이름(`left_hand_control`·
`right_hand_control`)이 logger 이름이며, SDK가 남기는 줄도 앞의 `[left]`·`[right]`에 따라 그 손의 logger로
나옵니다.

다음은 모든 logger를 `debug`로 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false log_level:=debug
```

한 logger만 바꾸려면 값 앞에 logger 이름을 붙입니다. 다음은 왼손의 logger만 `debug`로 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  log_level:=left_hand_control:=debug
```

effort 상한 `max_effort` parameter와 controller 설정은 launch 인자로 받지 않습니다. 초깃값은
`controllers.yaml`의 `left_hand_control`·`right_hand_control` 블록에 있고
([4. Controller configuration](#4-controller-configuration)), 실행 중에는
[8.2 Change and keep settings](07_commands.md#82-change-and-keep-settings)에 따라 `ros2 param set`으로 바꿉니다.

이 launch는 config 파일을 읽은 뒤 인자를 선언하므로 `ros2 launch --show-args`가 `config` 인자만 표시합니다.
전체 인자는 위 표와 `hand_bringup.yaml`을 보십시오.

`name`·`prefix`·`hand_side`·`use_mock`처럼 launch 인자가 없는 매크로 인자는 자기 URDF에서 매크로를 호출할 때
지정합니다. [2. Add the hand to the URDF](10_add_to_your_robot.md#2-add-the-hand-to-the-urdf)를 보십시오.

### 2.2 Config file

값은 CLI 인자가 config YAML을 덮고, config YAML이 launch 소스의 기본값을 덮습니다.

```text
CLI key:=value  ▸  config YAML  ▸  launch 소스의 기본값
```

`config` 인자를 주지 않으면 `aidin_hand2_bringup` package의 `config/hand_bringup.yaml`을 읽습니다.
`hand_bringup.yaml`은 ROS parameter 파일이 아니라 launch 인자 이름과 1:1인 최상위 `key: value`입니다.
배포되는 파일의 값은 [2.1 Argument list](#21-argument-list) 표의 기본값과 같습니다.

컴퓨터마다 다른 값(왼손과 오른손이 어느 interface에 있는지)은 `hand_bringup.yaml` 대신 자기 config 파일에
적어 `config` 인자로 넘깁니다. 자기 파일을 넘기면 `hand_bringup.yaml`은 읽지 않으며, 자기 파일에 없는 키는
launch 소스의 기본값을 씁니다. 바꿀 키만 적으면 됩니다.

다음은 왼손만 `can0`에서 homing 없이 실행하는 config 파일입니다. 홈 디렉터리에 `my_hand.yaml`로 저장합니다.

```yaml
use_right_hand: false
left_hand_interface: can0
auto_home: false
```

> [!WARNING]
> `config` 경로에 파일이 없으면 launch는 오류 없이 launch 소스의 기본값으로 실행합니다. 기본값은 양손을
> `can0`·`can1`에서 `auto_home=true`로 실행하므로 로봇 핸드가 launch 직후 움직일 수 있습니다. 파일 안의
> 키 이름이 인자 이름과 다르면 그 키도 오류 없이 무시됩니다. 경로는 절대 경로로 적고 `~` 대신 `$HOME`을
> 쓰십시오. `config:=~/my_hand.yaml`의 `~`는 shell이 펼치지 않습니다.

자기 config 파일로 실행합니다. 파일을 읽지 못한 경우에도 homing이 시작되지 않도록 `auto_home:=false`를
명령에도 줍니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  config:=$HOME/my_hand.yaml auto_home:=false
```

적용된 값은 다른 터미널에서 `robot_description`으로 확인합니다. 손마다 `hand_side` 줄로 시작하는 블록이
나오고, 이름은 [2.1 Argument list](#21-argument-list) 표의 `Macro argument` 열과 같습니다.

```bash
ros2 param get /robot_state_publisher robot_description | grep -oE '<param name="[a-z_]+">[^<]*'
```

위 config 파일로 실행했으면 다음과 같이 왼손 블록 하나만 나옵니다. `hand_side`가 `right`인 블록도 나오면
config 파일을 읽지 못한 것이므로 경로를 확인하십시오.

```text
<param name="hand_side">left
<param name="hand_model">gen2
<param name="can_interface">can0
<param name="auto_home">False
<param name="rt_cpu_affinity">-1
<param name="disabled_actuators">
<param name="auto_reconnect">False
<param name="auto_reconnect_timeout_ms">0
<param name="auto_reconnect_home">False
```

### 2.3 What the launch starts

controller는 `aidin_hand2_controllers.launch.py`를 include해 실행하고, `controllers.yaml`이 controller_manager의
parameter 파일입니다. launch가 실행하는 node와 controller는 다음과 같습니다. `use_left_hand`나
`use_right_hand`를 `false`로 준 손의 항목은 만들지 않습니다.

```text
xacro robot_description (aidin_hand2.urdf.xacro)
├── controller_manager/ros2_control_node   (/controller_manager, controllers.yaml)
│   └── {side}_hand_control                     hardware component   active
├── robot_state_publisher
└── aidin_hand2_controllers.launch.py
    ├── joint_state_broadcaster                  active
    ├── {side}_hand_state_broadcaster            active
    ├── {side}_diagnostics_broadcaster           active
    ├── {side}_controller_config_broadcaster     active
    ├── {side}_joint_position_controller         active
    ├── {side}_actuator_position_controller      inactive
    ├── {side}_actuator_effort_controller        inactive
    └── {side}_joint_impedance_controller        inactive
```

`joint_state_broadcaster`는 로봇 전체에 하나이고, 손마다 broadcaster 셋과 command controller 넷이 있습니다.
broadcaster 셋은 `hand_state`·`hand_diagnostics`·`controller_config` topic을 발행하며, topic 목록은
[1. Topics](08_state.md#1-topics)에 있습니다.

command controller 넷은 같은 command interface를 점유하므로 로봇 핸드마다 하나만 `active` 상태가 될 수
있습니다. launch는 `{side}_joint_position_controller`를 `active`로, 나머지 셋을 `inactive`로 올려 둡니다.
고르는 방법은 [1. Choose a controller](07_commands.md#1-choose-a-controller)에, 전환은
[2. Switch controllers](07_commands.md#2-switch-controllers)에 있습니다.

hardware component `{side}_hand_control`은 같은 이름의 node로 `~/run`·`~/stop`·`~/home`·`~/reconnect` 등의
service를 제공합니다([2. Services](06_hand_operation.md#2-services)). hardware component의 `active`와
controller의 `active`는 뜻이 다르며, 차이는 [1.1 Lifecycle](06_hand_operation.md#11-lifecycle)에 있습니다.
hardware component·controller 같은 ros2_control 용어는 [Terms](../../README.ko.md#terms)에 있습니다.

다른 터미널에서 실행된 항목을 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
```

실행한 손의 hardware component가 `active`이고 controller가 위 도식의 상태이면 됩니다.

## 3. Both hands

양손을 실행하려면 interface 둘과 왼손·오른손의 대응을 확인한 뒤 interface 인자 둘을 지정합니다.
한 손 launch가 실행 중이면 먼저 종료하십시오.

어느 interface에 왼손과 오른손 중 어느 쪽이 연결되어 있는지 interface마다 `candump`로 확인합니다.

```bash
candump -n 5 can0     # 0x2xx → 왼손, 0x1xx → 오른손
candump -n 5 can1
```

`candump`가 5개 frame을 출력하고 ID가 `0x2xx`이면 그 interface에 왼손이, `0x1xx`이면 오른손이 연결되어
있고 전원이 켜진 상태입니다. frame이 없으면 전원과 배선을 확인하십시오.

확인한 대응으로 양손을 실행합니다. 다음은 왼손이 `can0`, 오른손이 `can1`에 연결된 경우입니다.
Gen2B인 손이 있으면 `left_hand_model:=gen2b`·`right_hand_model:=gen2b` 중 그 손의 인자를 추가하십시오.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can0 right_hand_interface:=can1 auto_home:=false
```

`left_hand_control`과 `right_hand_control` 두 hardware component가 생기고 service도 각각의 namespace에
있습니다. [First run](04_first_run.md)의 확인·homing·command·정지는 오른손에 대해 `right_`로 반복합니다.

대응이 틀리면 그 손은 첫 state frame을 받지 못해 hardware component가 configure에서 실패합니다. 이때의
문구와 조치는 [3. Launch](12_troubleshooting.md#3-launch)에 있습니다.

`auto_home`과 이름이 `auto_reconnect`로 시작하는 인자는 양손에 함께 적용됩니다. 손마다 다르게 지정하려면
자기 URDF에서 매크로를 직접 호출합니다([2. Add the hand to the URDF](10_add_to_your_robot.md#2-add-the-hand-to-the-urdf)).

대응을 매번 인자로 주지 않으려면 자기 config 파일([2.2 Config file](#22-config-file))에 적습니다.

```yaml
left_hand_interface: can0
right_hand_interface: can1
auto_home: false
```

adapter를 다시 꽂거나 재부팅하면 `can0`·`can1`과 왼손·오른손의 대응이 바뀔 수 있습니다. 그때는 `candump`로
대응을 다시 확인하고 interface 인자나 config 파일의 값을 바꾸십시오.

## 4. Controller configuration

설정 파일은 [aidin_hand2_bringup/config/](../../aidin_hand2_bringup/config)에 있습니다.
controller_manager parameter 파일은 backend마다 하나입니다. 둘 모두 `update_rate: 500`이고 로봇 핸드의
고정 제어 주기 500 Hz와 같습니다.

| File | Launch | Controllers | Publish rate | Hardware node block |
|---|---|---|---|---|
| `controllers.yaml` | `aidin_hand2.launch.py` | 양손 각 command controller 4 + broadcaster 3, `joint_state_broadcaster` | `joint_states` 100 Hz, `hand_state` 100 Hz, `hand_diagnostics` 20 Hz, `controller_config` 값이 바뀔 때 | `left_hand_control`·`right_hand_control` |
| `controllers_mock.yaml` | `aidin_hand2_mock.launch.py` | 양손 각 command controller 4, `joint_state_broadcaster` | `joint_states` 100 Hz | 없음 |

`controllers.yaml`은 다음 블록으로 이루어집니다. 사용하지 않는 손의 블록이 있어도 spawner는 실행한 손의
controller만 올립니다.

| Block | Contents |
|---|---|
| `controller_manager` | `update_rate`와 controller마다 이름·`type`. controller_manager thread의 RT 옵션 `lock_memory`·`cpu_affinity`는 주석으로 들어 있습니다 |
| `joint_state_broadcaster` | `update_rate: 100` |
| `{side}_hand_control` | hardware component의 runtime 설정 초깃값. `max_effort`와 `joint_position_controller`·`joint_impedance_controller` 설정 |
| `{side}_hand_state_broadcaster`·`{side}_diagnostics_broadcaster` | `hand_side`, `update_rate` |
| `{side}_controller_config_broadcaster` | `hand_side` |
| `{side}_{joint_position,actuator_position,actuator_effort,joint_impedance}_controller` | `hand_side` |

controller parameter는 `controllers.yaml`의 controller 이름 블록에 둡니다.

| Controller | Parameter | Type | Default | Description |
|---|---|---|---|---|
| command controller 4종, broadcaster 3종 | `hand_side` | `string` | 필수 | `left` 또는 `right`. 제어하거나 관측할 로봇 핸드를 선택합니다 |
| `HandStateBroadcaster` | `update_rate` | `int` | controller_manager 주기 | 발행 주기 [Hz]. `controllers.yaml`은 `100` |
| `DiagnosticsBroadcaster` | `update_rate` | `int` | controller_manager 주기 | 발행 주기 [Hz]. `controllers.yaml`은 `20` |
| `joint_state_broadcaster` | `update_rate` | `int` | controller_manager 주기 | 발행 주기 [Hz]. `controllers.yaml`은 `100` |

`hand_side` parameter는 `prefix`가 아니라 side 값입니다. `left_`를 주면 controller가 configure에서 실패하고
`hand_side must be 'left' or 'right', got 'left_'`를 남깁니다.

broadcaster의 `update_rate` parameter를 지정하지 않으면 controller_manager 주기(500 Hz)로 발행됩니다.
`ControllerConfigBroadcaster`는 값이 바뀔 때만 발행하므로 `update_rate`를 두지 않습니다.

`{side}_hand_control` 블록은 그 손의 hardware component node가 시작할 때 읽는 runtime 설정입니다. 블록
이름은 hardware component 이름과 같아야 합니다. 각 값의 뜻과 실행 중에 바꾸는 방법은
[8.2 Change and keep settings](07_commands.md#82-change-and-keep-settings)에 있습니다.

`aidin_hand2.launch.py`에는 이 파일을 바꾸는 인자가 없습니다. 값을 바꾸려면 workspace의
`src/aidin-hand2-ros2/aidin_hand2_bringup/config/controllers.yaml`을 고친 뒤 launch를 다시 실행합니다.
[3. Build the wrapper](03_installation.md#3-build-the-wrapper)처럼 `--symlink-install`로 빌드했으면 설치된 파일이
이 파일을 가리키므로 다시 빌드하지 않아도 됩니다. 그렇지 않으면 package를 다시 빌드한 뒤 실행합니다.

자기 로봇에 통합할 때는 `controllers.yaml`을 복사하지 말고
[3. Controller configuration](10_add_to_your_robot.md#3-controller-configuration)의 최소 구성에서 시작하십시오.

## 5. GUI bridge

`gui_bridge.launch.py`는 GUI의 `web_bridge`가 접속하는 `rosbridge_websocket`을 실행합니다.
`aidin_hand2.launch.py`와 별도의 터미널에서 실행하며, 둘 중 어느 쪽을 먼저 실행해도 됩니다.

GUI 프로필의 `ip`에는 이 PC의 주소를 적습니다. GUI가 같은 PC에서 실행되면 `localhost`, 같은 network의
다른 PC에서 실행되면 이 PC의 IP(예: `192.168.0.10`)입니다. port를 적지 않으면 GUI가 기본 port인
`26351`을 붙입니다.

| Argument | Default | Description |
|---|---|---|
| `port` | `26351` | 접속을 받을 port. 바꾸면 GUI 프로필의 주소에 그 port를 적습니다(예: `192.168.0.10:26352`) |
| `address` | `""` | 접속을 받을 주소. 빈 값은 모든 network interface, `127.0.0.1`은 이 PC만 |

rosbridge는 GUI가 쓰는 이름으로만 구독·발행·호출을 받습니다. 그 밖의 이름은 rosbridge가
`No match found` 경고를 남기고 거절합니다.

| Kind | Name |
|---|---|
| 구독 | `/{side}_hand_state_broadcaster/hand_state`·`/{side}_diagnostics_broadcaster/hand_diagnostics`·`/rosout` |
| 발행·구독 | `/{side}_{joint_position,joint_impedance,actuator_position,actuator_effort}_controller/cmd` |
| service | `/{side}_hand_control/{run,stop,home,reconnect,get_parameters,set_parameters}`·`/controller_manager/switch_controller`·`/rosapi/*` |

> [!WARNING]
> rosbridge는 인증과 TLS를 제공하지 않습니다. 기본값은 모든 network interface에서 접속을 받으므로,
> 같은 network의 누구나 위 이름으로 command를 보낼 수 있습니다. 신뢰할 수 있는 격리 network에서만
> 쓰고, GUI가 같은 PC에서만 실행되면 `address:=127.0.0.1`로 실행하십시오.

다음은 기본값으로 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup gui_bridge.launch.py
```

GUI가 접속하지 못하면 [3. Launch](12_troubleshooting.md#3-launch)의 rosbridge 항목을 확인하십시오.
