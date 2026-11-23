[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# User controllers

자기 제어 알고리즘을 controller_manager의 cycle 안에서 실행하려는 개발자를 위한 문서입니다. user controller는
state interface로 로봇 핸드의 상태를 읽고, command controller의 reference interface에 목표값을 씁니다.
제공된 skeleton을 mock에서 실행해 연결을 확인한 뒤, 자기 package에서 user controller를 작성하는 데까지 다룹니다.

[Installation](03_installation.md)을 마친 상태에서 시작합니다. skeleton은 mock에서 실행하므로 로봇 핸드와
CAN adapter가 필요하지 않습니다. ros2_control 용어는 [Terms](../../README.ko.md#terms)에 있습니다.
일반 node에서 목표값만 보낸다면 user controller 없이 command controller의 `~/cmd` topic을 사용하십시오.
방법은 [3. Command message](07_commands.md#3-command-message)에 있습니다.

아래 예제의 workspace는 `~/your_ws`입니다. 새 터미널을 열 때마다 ROS 2와 workspace 환경을 먼저 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. How a user controller connects**](#1-how-a-user-controller-connects)<br>
&nbsp;&nbsp;[**2. Provided skeletons**](#2-provided-skeletons)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Files](#21-files)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Configuration](#22-configuration)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Update structure](#23-update-structure)<br>
&nbsp;&nbsp;[**3. Interfaces**](#3-interfaces)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Reference interfaces](#31-reference-interfaces)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 State interfaces](#32-state-interfaces)<br>
&nbsp;&nbsp;[**4. Run a skeleton**](#4-run-a-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Launch the mock](#41-launch-the-mock)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Activate the skeleton](#42-activate-the-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Send a command](#43-send-a-command)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.4 On the robot hand](#44-on-the-robot-hand)<br>
&nbsp;&nbsp;[**5. Write your own**](#5-write-your-own)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Start from a skeleton](#51-start-from-a-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 Implementation checklist](#52-implementation-checklist)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 Build with the SDK](#53-build-with-the-sdk)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.4 Load your controller](#54-load-your-controller)<br>
&nbsp;&nbsp;[**6. Release the command controller**](#6-release-the-command-controller)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 Release](#61-release)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 Change the mode](#62-change-the-mode)

## 1. How a user controller connects

사용자 node가 command를 보내는 경로는 둘입니다.

- command controller의 `~/cmd` topic에 `sensor_msgs/JointState` message를 직접 보냅니다. 이름 대조 규칙과
  읽는 필드·단위는 [3. Command message](07_commands.md#3-command-message)에 있습니다.
- user controller를 만들어 직접 정의한 topic과 message로 보냅니다. user controller는 command를
  처리해 목표값을 command controller의 reference interface에 쓰고, 그동안 command controller는 chained
  mode가 되어 자기 `~/cmd` topic을 읽지 않습니다.

어느 경로든 한 손에 active인 command controller는 하나입니다.

```text
사용자 알고리즘 또는 JTC
  → command controller의 reference interface
  → command controller
  → 로봇 핸드 또는 mock
```

user controller는 controller_manager 안에서 작동하기 때문에 actuator 위치·joint 각도·tactile 같은 상태를
topic이 아니라 state interface로 같은 cycle 안에서 읽을 수 있습니다. 상태 관측과 목표값 계산이 500 Hz
cycle 하나에서 닫히므로 topic 왕복이 없는 제어 루프가 됩니다.

user controller의 입력 topic과 message 타입은 user controller가 정의합니다. chained mode에서는 command
controller가 `~/cmd` topic을 구독하지 않으므로 그 topic에 보낸 message는 적용되지 않습니다.

user controller가 쓴 목표값도 topic으로 보낸 command와 같은 조건에서 적용됩니다. 로봇 핸드에서는
`lifecycle`이 `Running`이고 `homing_state`가 `Succeeded`이며 user controller와 command controller가 모두
`active`여야 합니다. 각 조건을 확인하는 방법은 [1.2 When commands apply](06_hand_operation.md#12-when-commands-apply)에
있습니다.

## 2. Provided skeletons

`aidin_hand2_examples` package는 command controller마다 하나씩, user controller skeleton 4개를 제공합니다.
skeleton은 알고리즘 자리를 표시하는 틀이며, 그 자리에는 입력에 0을 곱하는 한 줄이 들어 있습니다.
mock에서도 실행할 수 있습니다.

### 2.1 Files

네 skeleton은 같은 template이므로 소스는 `src/upper_controllers/`에 함께 있고 parameter만 controller별로
나뉩니다. 사용할 command controller와 같은 제어 방식의 skeleton을 선택합니다.

| Command controller | Plugin class | Source | Config |
|---|---|---|---|
| `JointPositionController` | `aidin_hand2_examples/JointPositionUpperController` | [joint_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_position_upper_controller.cpp) | [joint_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_position_upper.yaml) |
| `JointImpedanceController` | `aidin_hand2_examples/JointImpedanceUpperController` | [joint_impedance_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_impedance_upper_controller.cpp) | [joint_impedance_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_impedance_upper.yaml) |
| `ActuatorPositionController` | `aidin_hand2_examples/ActuatorPositionUpperController` | [actuator_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_position_upper_controller.cpp) | [actuator_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_position_upper.yaml) |
| `ActuatorEffortController` | `aidin_hand2_examples/ActuatorEffortUpperController` | [actuator_effort_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_effort_upper_controller.cpp) | [actuator_effort_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_effort_upper.yaml) |

각 skeleton은 `target_controller` parameter가 가리키는 command controller의 reference 16개를 자기 command
interface로 claim하고, 같은 형태의 reference를 자기 이름 아래 내보냅니다. 예를 들어 `left_joint_position_upper`는
`left_joint_position_upper/left_thumb_joint0/position`을 내보냅니다. 형태는
[3.1 Reference interfaces](#31-reference-interfaces)에 있습니다.

skeleton은 자기 `~/cmd` topic에 `sensor_msgs/JointState` message를 command controller와 같은 이름 대조 규칙으로
받습니다. actuator effort skeleton은 `effort` 필드를, 나머지 셋은 `position` 필드를 읽습니다. 로봇 핸드의
상태는 topic 없이 같은 cycle에 state interface로 읽습니다.

각 파일은 따로 복사해 고칠 수 있는 template이며, claim하고 내보내는 reference 형태만 다릅니다.
한 로봇 핸드에서 제어 방식이 다른 command controller 둘을 동시에 active로 둘 수 없으므로, 같은 방식의
skeleton과 command controller를 한 쌍으로 사용합니다.

### 2.2 Configuration

선택한 YAML에서 user controller가 연결할 command controller와 tactile을 읽을지를 지정합니다.
아래는 제공된 왼손 joint position 설정입니다.

```yaml
controller_manager:
  ros__parameters:
    left_joint_position_upper:
      type: aidin_hand2_examples/JointPositionUpperController

left_joint_position_upper:
  ros__parameters:
    hand_side: left
    target_controller: left_joint_position_controller
    read_tactile: false
```

| Parameter | Type | Default | Description |
|---|---|---|---|
| `hand_side` | `string` | 필수 | `left` 또는 `right` |
| `target_controller` | `string` | 필수 | 연결할 command controller 이름 |
| `read_tactile` | `bool` | `false` | `true`면 tactile state interface 143개도 claim합니다 |

오른손은 `hand_side: right`와 오른손 command controller 이름을 사용합니다. `hand_side`가 `left`·`right`가
아니거나 `target_controller`가 비어 있으면 configure가 실패합니다. skeleton은 이유를 log에 남기지 않고,
spawner가 `Failed to configure controller`를 출력합니다.

mock에는 tactile state interface가 없으므로 mock에서는 `read_tactile` parameter를 `false`로 두고, 로봇 핸드에서
tactile을 쓰려면 `true`로 바꿉니다. 없는 interface를 claim하면 activate가 실패합니다.

### 2.3 Update structure

skeleton은 알고리즘 예제가 아니라 구조를 보여 주는 template입니다. `update_and_write_commands()`는 주석으로
구분한 세 블록으로 나뉩니다.

- **READ** — `read_state()`가 상태 멤버를 갱신합니다. 멤버는 [3.2 State interfaces](#32-state-interfaces)에 있습니다.
- **WRITE** — 알고리즘 자리입니다. template은 `reference_interfaces_`의 입력에 0을 곱하므로 어떤 command를
  보내도 목표가 0이 됩니다. 이 블록을 바꾸십시오.
- **FORWARD** — 16개 값이 모두 유한할 때만 목표를 command controller로 보냅니다. 일부만 유한한 목표는
  warning을 남기고 버립니다. 입력이 없는 cycle에는 아무것도 쓰지 않으며, 마지막 command가 유지됩니다.

입력은 skeleton 자신의 `~/cmd` topic(단독 실행) 또는 그 위에 chain된 controller로부터 `reference_interfaces_`에
들어옵니다. `on_activate()`가 reference를 NaN으로 채우고, 사용한 입력은 NaN으로 되돌립니다.

## 3. Interfaces

### 3.1 Reference interfaces

user controller는 command controller가 내보내는 reference interface 16개에 목표값을 씁니다.
`target_controller`를 `left_joint_position_controller`로 두면 전체 이름은
`left_joint_position_controller/left_thumb_joint0/position`이 됩니다.

| Command controller | Reference name | Unit |
|---|---|---|
| `JointPositionController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `JointImpedanceController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `ActuatorPositionController` | `{target_controller}/{side}_{actuator}/position_cnt` ×16 | encoder count |
| `ActuatorEffortController` | `{target_controller}/{side}_{actuator}/effort_pct` ×16 | 정격 전류의 0.1%. `1000`이 100% |

`{side}`는 `left` 또는 `right`입니다. `{joint}`는 active joint 16개이며 이름의 숫자는 thumb이 0~3, 나머지
finger가 1~3입니다. `{actuator}`도 같은 규칙의 actuator 16개입니다. 이름과 배열 순서는
[4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)에 있습니다.

reference에 쓴 값은 command controller가 `~/cmd` topic으로 받은 값과 같게 처리됩니다.

- NaN인 축은 직전 command의 값으로 채워집니다. 한 번도 command를 받지 않은 축이 NaN이면 그 cycle의
  command를 건너뜁니다.
- Inf인 축은 NaN과 같이 처리되고 `JointPosition reference ignored: it has an Inf value` 같은 warning이 남습니다.
- 한 cycle에 아무 값도 쓰지 않으면 마지막 command가 유지됩니다.

전환 직후의 동작과 command 수명은 [3. Command message](07_commands.md#3-command-message)에 있습니다.

### 3.2 State interfaces

user controller는 로봇 핸드의 상태를 state interface로 읽습니다. 네 skeleton은 모두
`state_interface_configuration()`에서 state interface를 claim하고, `update_and_write_commands()` 첫머리의
`read_state()`가 이를 멤버 배열에 복사합니다. 멤버는 각 파일 끝의 주석 블록 하나에 SDK index 순서로 있습니다.

| Member | Size | Unit | State interface |
|---|---|---|---|
| `joint_position_rad_` | 21 | rad | `{side}_{joint}/position`, passive `joint4` 포함 |
| `actuator_position_cnt_` | 16 | encoder count | `{side}_{actuator}/position_cnt` |
| `actuator_velocity_rpm_` | 16 | rpm | `{side}_{actuator}/velocity_rpm` |
| `actuator_current_ma_` | 16 | mA | `{side}_{actuator}/current_ma` |
| `tactile_finger_` | 5 × 17 | raw value | `{side}_{finger}_sensor/tactile_1..17` |
| `tactile_palm1_upper_` · `tactile_palm1_lower_` | 20 · 20 | raw value | `{side}_palm_sensor/palm1_upper_1..20` · `palm1_lower_1..20` |
| `tactile_palm2_` | 18 | raw value | `{side}_palm_sensor/palm2_1..18` |

`{finger}`는 `thumb`·`index`·`middle`·`ring`·`baby`입니다. tactile interface는 `read_tactile` parameter가
`true`일 때만 claim하며, `false`이면 tactile 멤버는 NaN으로 남습니다. tactile bias를 설정하면 tactile 값은
bias와의 차이가 됩니다. bias는 [5. Tactile sensors](08_state.md#5-tactile-sensors)에 있습니다.
state interface는 공유되므로 claim해도 broadcaster가 읽는 데 영향을 주지 않습니다.

skeleton이 claim하지 않는 joint state interface도 같은 방법으로 읽을 수 있습니다.
`{side}_{joint}/velocity`는 passive `joint4`를 포함한 joint 21개의 속도[rad/s]이고,
`{side}_{joint}/effort`는 active joint 16개의 추정 토크[N·m]입니다. 추정 방식은
[2. Joint states](08_state.md#2-joint-states)에 있습니다.

## 4. Run a skeleton

joint position skeleton을 mock에서 실행해 command controller가 chained mode로 바뀌고 skeleton의 출력이 mock에
전달되는 것을 확인합니다. 터미널 둘을 사용합니다.

### 4.1 Launch the mock

터미널 1에서 mock을 실행합니다. mock은 joint position command controller를 active로 띄웁니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_rviz:=false
```

mock은 joint와 actuator의 state interface를 내보내지만 tactile은 내보내지 않으므로, 제공된 설정의
`read_tactile: false`를 그대로 둡니다. tactile 멤버는 NaN으로 남습니다. mock이 제공하는 범위는
[1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)에 있습니다.

### 4.2 Activate the skeleton

터미널 2에서 먼저 command controller에 목표를 보내 mock을 0이 아닌 자세로 옮깁니다. 4.3에서 skeleton이
만드는 0 자세와 구별하기 위한 것입니다.

```bash
ros2 topic pub --once /left_joint_position_controller/cmd sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25, 0.08, 0.45, 0.30, 0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50, -0.08, 0.75, 0.60]}"
```

skeleton을 load하고 activate합니다.

```bash
EXAMPLE_SHARE="$(ros2 pkg prefix aidin_hand2_examples)/share/aidin_hand2_examples"

ros2 run controller_manager spawner left_joint_position_upper \
  --inactive \
  --controller-manager /controller_manager \
  --controller-type aidin_hand2_examples/JointPositionUpperController \
  --param-file "$EXAMPLE_SHARE/config/upper_controllers/joint_position_upper.yaml"

ros2 control switch_controllers --strict \
  --activate left_joint_position_upper

ros2 control list_controllers
```

목록에서 두 controller가 모두 `active`이면 연결된 것입니다.

```text
left_joint_position_upper       aidin_hand2_examples/JointPositionUpperController  active
left_joint_position_controller  aidin_hand2_controllers/JointPositionController    active
```

`left_joint_position_upper`가 그 아래의 reference를 claim했으므로 `left_joint_position_controller`는 chained
mode가 되어 command topic 입력을 받지 않습니다.

### 4.3 Send a command

command는 skeleton의 `~/cmd` topic에 보냅니다. template은 입력에 0을 곱하므로 값과 관계없이 mock이 0 자세로
움직입니다. 16개 이름을 모두 보내야 합니다. 일부 이름만 보내면 나머지가 NaN이 되어 FORWARD 블록이
`JointPosition upper target dropped: not all 16 values are finite` warning을 남기고 목표를 버립니다.

```bash
ros2 topic pub --once /left_joint_position_upper/cmd sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25, 0.08, 0.45, 0.30, 0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50, -0.08, 0.75, 0.60]}"
```

`/joint_states` topic에서 `left_`로 시작하는 joint의 `position`이 모두 0에 가까우면 skeleton의 출력이 mock에
전달된 것입니다.

```bash
ros2 topic echo /joint_states --once
```

skeleton을 내리고 command controller의 topic 입력으로 돌아가는 방법은
[6. Release the command controller](#6-release-the-command-controller)에 있습니다. mock은 터미널 1에서
`Ctrl-C`로 종료합니다.

### 4.4 On the robot hand

로봇 핸드에서도 같은 controller와 설정 파일을 사용합니다. 다른 점은 다음과 같습니다.

- tactile을 읽으려면 `read_tactile: true`로 바꾼 설정 파일을 `--param-file`로 지정합니다.
- 목표값은 homing이 끝나 `homing_state`가 `Succeeded`가 된 뒤에 적용됩니다. homing은
  [4. Homing](06_hand_operation.md#4-homing)에 있습니다.
- bringup launch가 command controller 넷을 모두 load하므로 [6.2 Change the mode](#62-change-the-mode)의
  command controller load 명령을 건너뜁니다.

> [!WARNING]
> 고치지 않은 skeleton에 command를 보내면 로봇 핸드가 값과 관계없이 0 자세로 움직입니다.

## 5. Write your own

### 5.1 Start from a skeleton

사용할 command controller와 같은 방식의 skeleton 소스 하나를 자기 package로 복사해 시작합니다. 파일 하나가
다른 파일 없이 빌드되는 template입니다. 복사한 뒤 namespace, class 이름, 파일 끝의 `PLUGINLIB_EXPORT_CLASS`를
자기 이름으로 바꿉니다.

알고리즘은 `WRITE` 블록에 씁니다. 입력은 `reference_interfaces_[0..15]`에 있고 단위는
[3.1 Reference interfaces](#31-reference-interfaces) 표의 단위와 같습니다. 계산한 목표를 `target` 배열에 넣으면
FORWARD 블록이 command controller로 보냅니다. 상태는 [3.2 State interfaces](#32-state-interfaces)의 멤버에서
읽습니다. 복사한 소스는 `hand_side`·`target_controller`·`read_tactile` parameter를 그대로 선언하므로 설정 파일도
[2.2 Configuration](#22-configuration)의 형식을 따릅니다.

### 5.2 Implementation checklist

- `command_interface_configuration()`에서 command controller의 reference 이름을 정확히 claim합니다.
- 같은 형태의 reference를 내보내면 그 위에 controller를 한 단계 더 chain할 수 있습니다.
- subscriber callback에서 `JointState`를 이름으로 해석하고, update에는 고정 크기 배열을 넘깁니다.
- 상태는 topic이 아니라 state interface로 읽어 관측과 목표가 같은 cycle에 있게 합니다.
- update에서 NaN과 Inf를 거부합니다.
- activate할 때 reference를 NaN으로 둡니다.
- command controller를 전환하기 전에 user controller를 비활성화합니다.
- 로봇 핸드와 mock에서 같은 controller와 설정을 사용합니다. 다른 것은 `read_tactile`뿐입니다.

### 5.3 Build with the SDK

skeleton은 SDK의 상수(`kActuatorCount`·`kActiveJointCount` 등, `<aidin_hand2/types/description.hpp>`)를
사용합니다. 자기 package에서 SDK를 쓰려면 `CMakeLists.txt`에서 SDK를 찾고 target에 연결합니다. SDK는
[2. Install the SDK](03_installation.md#2-install-the-sdk)에서 `sdk/install.sh`가 `/usr/local`에 설치한 것을
사용합니다. 아래는 `aidin_hand2_examples/CMakeLists.txt`와 같은 구성이며, package 이름 `my_hand_controllers`는
예시입니다.

```cmake
cmake_minimum_required(VERSION 3.8)
project(my_hand_controllers)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(controller_interface REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(pluginlib REQUIRED)
find_package(realtime_tools REQUIRED)
find_package(aidin_hand2 0.9 REQUIRED)

add_library(my_hand_controllers SHARED
  src/my_hand_controller.cpp
)
target_compile_features(my_hand_controllers PUBLIC cxx_std_17)
target_link_libraries(my_hand_controllers aidin_hand2::aidin_hand2)
ament_target_dependencies(my_hand_controllers
  controller_interface
  pluginlib
  rclcpp
  realtime_tools
  sensor_msgs
)
install(TARGETS my_hand_controllers
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

pluginlib_export_plugin_description_file(
  controller_interface plugin/my_hand_controllers_plugins.xml)

ament_package()
```

`find_package(aidin_hand2 0.9 REQUIRED)`는 SDK 0.9.x만 찾습니다. `package.xml`에는 `rclcpp`·`controller_interface`·
`sensor_msgs`·`pluginlib`·`realtime_tools`를 `<depend>`로 넣습니다. `aidin_hand2`는 rosdep key가 아니므로 넣지
않습니다. 넣으면 `rosdep install`이 그 key를 찾지 못해 실패합니다.

plugin 설명 파일은 controller_manager가 `--controller-type`의 이름으로 class를 찾는 데 사용합니다.
`library path`는 CMake의 library 이름, `type`은 `PLUGINLIB_EXPORT_CLASS`의 class와 같아야 합니다.

```xml
<class_libraries>
<library path="my_hand_controllers">
  <class
    name="my_hand_controllers/MyHandController"
    type="my_hand_controllers::MyHandController"
    base_class_type="controller_interface::ChainableControllerInterface">
    <description>Joint position user controller.</description>
  </class>
</library>
</class_libraries>
```

joint 각도와 actuator encoder count 사이를 변환하려면 SDK의 `fk_actuator_to_joint()`·`ik_joint_to_actuator()`를
사용할 수 있습니다. 두 함수는 로봇 핸드의 model을 인자로 받으므로 launch의 `{side}_hand_model` 인자와 같은
model을 넘겨야 합니다. 이 인자는 [2.1 Argument list](05_launch_and_configuration.md#21-argument-list)에 있고,
함수 사용법은 SDK 문서의
[6. Kinematics](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/07_cpp_usage_guide.md#6-kinematics)에
있습니다.

### 5.4 Load your controller

workspace root에서 package를 빌드하고 환경을 다시 적용합니다.

```bash
cd ~/your_ws
colcon build --packages-select my_hand_controllers
source ~/your_ws/install/setup.bash
```

[4.2 Activate the skeleton](#42-activate-the-skeleton)의 spawner·`switch_controllers` 명령에서 controller 이름,
`--controller-type`, `--param-file`만 자기 것으로 바꿔 실행합니다. `--inactive`를 빼면 spawner가 activate까지
합니다.

user controller는 연결할 command controller가 `active`여야 activate할 수 있습니다. command controller가
`inactive`이면 controller_manager가 `The following controller with name 'left_joint_impedance_controller' is not
active and will not be activated.` 같은 warning을 남기고 요청을 거부합니다. 같은 `switch_controllers` 요청에서
command controller와 함께 activate하는 것은 됩니다. 자기 launch 파일에서 spawner를 실행할 때도 command
controller의 spawner가 끝난 뒤에 실행되게 합니다. 자기 launch 구성은 [4. Launch](10_add_to_your_robot.md#4-launch)에
있습니다.

mock에서 먼저 시험할 수 있습니다. mock에는 tactile state interface가 없으므로 `read_tactile: true`이면 activate가
실패합니다. mock이 제공하는 범위는
[1. What the mock covers](09_run_without_the_robot_hand.md#1-what-the-mock-covers)에 있습니다.

## 6. Release the command controller

user controller가 active인 동안 command controller는 chained mode에 있어 `~/cmd` topic을 받지 않고,
비활성화하거나 다른 command controller로 전환할 수도 없습니다. 항상 user controller를 먼저 내립니다.

### 6.1 Release

user controller를 비활성화하고 controller_manager에서 내립니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_upper
ros2 control unload_controller left_joint_position_upper
```

user controller를 비활성화하면 command controller는 chained mode에서 벗어나 다시 자기 `~/cmd` topic을
받습니다.

user controller를 내리지 않고 command controller를 비활성화하거나 전환하면 `switch_controllers`가
`Error switching controllers, check controller_manager logs`를 출력하고, controller_manager가 아무 controller도
전환하지 않습니다. launch를 실행한 터미널에는 다음 warning이 남습니다.

```text
Could not deactivate controller with name 'left_joint_position_controller' because preceding controller with name 'left_joint_position_upper' is active and will not be deactivated.
```

### 6.2 Change the mode

다른 제어 방식의 skeleton을 사용하려면 현재 user controller를 먼저 비활성화하고, command controller 둘을 한 번에
전환한 뒤, 새 user controller를 마지막에 올립니다. 한 로봇 핸드에서 제어 방식이 다른 command controller 둘을
동시에 active로 둘 수 없습니다. 아래는 [6.1 Release](#61-release)를 마친 뒤 joint impedance로 바꾸는 예입니다.

mock은 joint position command controller만 load하므로 joint impedance command controller를 먼저 load합니다.
로봇 핸드에서는 bringup launch가 이미 load했으므로 이 명령을 건너뜁니다.

```bash
ros2 run controller_manager spawner left_joint_impedance_controller \
  --inactive \
  --controller-manager /controller_manager
```

command controller를 전환하고 joint impedance skeleton을 올립니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller

EXAMPLE_SHARE="$(ros2 pkg prefix aidin_hand2_examples)/share/aidin_hand2_examples"

ros2 run controller_manager spawner left_joint_impedance_upper \
  --inactive \
  --controller-manager /controller_manager \
  --controller-type aidin_hand2_examples/JointImpedanceUpperController \
  --param-file "$EXAMPLE_SHARE/config/upper_controllers/joint_impedance_upper.yaml"

ros2 control switch_controllers --strict \
  --activate left_joint_impedance_upper
```

`ros2 control list_controllers`에서 `left_joint_impedance_upper`와 `left_joint_impedance_controller`가 `active`이고
`left_joint_position_controller`가 `inactive`이면 바뀐 것입니다. 전환 규칙과 `Idle`은
[2. Switch controllers](07_commands.md#2-switch-controllers)에 있습니다.
