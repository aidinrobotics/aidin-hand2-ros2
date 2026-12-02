[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# User controller 작성

직접 작성한 제어 알고리즘을 controller_manager의 cycle 안에서 실행하려는 개발자를 위한 문서입니다. user controller는
state interface로 로봇 핸드의 상태를 읽고, command controller의 reference interface에 목표값을 씁니다.
제공된 skeleton을 mock hardware component로 실행해 연결을 확인한 뒤, 사용자 package에서 user controller를 작성하는 데까지
다룹니다.

[5. 빌드와 설치](05_installation.md)를 마친 상태에서 시작합니다. skeleton은 mock hardware component로 실행하므로 로봇 핸드와
CAN adapter가 필요하지 않습니다. ros2_control 용어는 [용어](../../README.ko.md#용어)에 있습니다.
일반 node에서 목표값만 보낸다면 user controller 없이 command controller의 `~/cmd` topic을 사용하십시오.
방법은 [9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

이 문서는 [`aidin_hand2_examples`](../../aidin_hand2_examples/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)
package를 다룹니다. `~/your_ws`는 [5. 빌드와 설치](05_installation.md)에서 사용한 워크스페이스 경로이고, 명령어는 ROS 2와
워크스페이스 환경을 적용한 터미널에서
실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).

## 목차

&nbsp;&nbsp;[**1. 명령 경로**](#1-명령-경로)<br>
&nbsp;&nbsp;[**2. 제공하는 skeleton**](#2-제공하는-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 파일](#21-파일)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 설정](#22-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Update 함수 구조](#23-update-함수-구조)<br>
&nbsp;&nbsp;[**3. Interface**](#3-interface)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Reference interface](#31-reference-interface)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 State interface](#32-state-interface)<br>
&nbsp;&nbsp;[**4. Skeleton 실행**](#4-skeleton-실행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Mock 실행](#41-mock-실행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Skeleton 활성화](#42-skeleton-활성화)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 명령 보내기](#43-명령-보내기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.4 로봇 핸드에서 실행](#44-로봇-핸드에서-실행)<br>
&nbsp;&nbsp;[**5. 직접 작성**](#5-직접-작성)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Skeleton에서 시작](#51-skeleton에서-시작)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 구현 점검 목록](#52-구현-점검-목록)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 SDK와 함께 빌드](#53-sdk와-함께-빌드)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.4 작성한 controller load](#54-작성한-controller-load)<br>
&nbsp;&nbsp;[**6. Command controller 해제**](#6-command-controller-해제)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 해제](#61-해제)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 Mode 전환](#62-mode-전환)

## 1. 명령 경로

사용자 node가 명령을 보내는 경로는 2가지입니다.

- command controller의 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를 직접 보냅니다. 이름 대조 규칙과
  읽는 필드·단위는 [9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.
- user controller를 만들어 직접 정의한 topic과 message로 보냅니다. user controller는 명령을
  처리해 목표값을 command controller의 reference interface에 쓰고, 그동안 command controller는 chained
  mode가 되어 `~/cmd` topic을 읽지 않습니다.

어느 경로든 한 손에 active인 command controller는 하나입니다.

```text
사용자 알고리즘 또는 JTC
  → command controller의 reference interface
  → command controller
  → 로봇 핸드 또는 mock hardware component
```

user controller는 controller_manager 안에서 작동하기 때문에 actuator 위치·joint 각도·tactile 같은 상태를
topic이 아니라 state interface로 같은 cycle 안에서 읽을 수 있습니다. 상태 관측과 목표값 계산이 500 Hz
cycle 하나에서 닫히므로 topic 왕복이 없는 제어 루프가 됩니다.

user controller의 입력 topic과 message 타입은 user controller가 정의합니다. chained mode에서는 명령
controller가 `~/cmd` topic을 구독하지 않으므로 command controller의 `~/cmd` topic에 보낸 message는 적용되지
않습니다.

user controller가 쓴 목표값도 topic으로 보낸 명령과 같은 조건에서 적용됩니다. 로봇 핸드에서는
`lifecycle` 필드가 `Running`이고 `homing_state` 필드가 `Succeeded`이며 user controller와 command controller가 모두
`active`여야 합니다. 각 조건을 확인하는 방법은 [9.3 명령 message](09_commands.md#3-명령-message)에
있습니다.

## 2. 제공하는 skeleton

`aidin_hand2_examples` package는 command controller마다 하나씩, user controller skeleton 4개를 제공합니다.
skeleton은 알고리즘 자리를 표시하는 틀이며, 알고리즘 자리에는 입력에 0을 곱하는 한 줄이 들어 있습니다.
skeleton은 mock hardware component로도 실행할 수 있습니다.

### 2.1 파일

네 skeleton은 같은 template이므로 소스는 `src/upper_controllers/`에 함께 있고 parameter만 controller별로
나뉩니다. 사용할 command controller와 같은 제어 방식의 skeleton을 선택합니다.

| Command controller | Plugin 클래스 | 소스 | 설정 |
|---|---|---|---|
| `aidin_hand2_controllers/JointPositionController` | `aidin_hand2_examples/JointPositionUpperController` | [joint_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_position_upper_controller.cpp) | [joint_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_position_upper.yaml) |
| `aidin_hand2_controllers/JointImpedanceController` | `aidin_hand2_examples/JointImpedanceUpperController` | [joint_impedance_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_impedance_upper_controller.cpp) | [joint_impedance_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_impedance_upper.yaml) |
| `aidin_hand2_controllers/ActuatorPositionController` | `aidin_hand2_examples/ActuatorPositionUpperController` | [actuator_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_position_upper_controller.cpp) | [actuator_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_position_upper.yaml) |
| `aidin_hand2_controllers/ActuatorEffortController` | `aidin_hand2_examples/ActuatorEffortUpperController` | [actuator_effort_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_effort_upper_controller.cpp) | [actuator_effort_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_effort_upper.yaml) |

각 skeleton은 `target_controller` parameter가 가리키는 command controller의 reference 16개를 명령
interface로 claim하고, 같은 형태의 reference를 skeleton 이름 아래 내보냅니다. 예를 들어 `left_joint_position_upper`는
`left_joint_position_upper/left_thumb_joint0/position`을 내보냅니다. 형태는
[15.3.1 Reference interface](#31-reference-interface)에 있습니다.

skeleton은 `~/cmd` topic에 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를
command controller와 같은 이름 대조 규칙으로 받습니다. actuator effort skeleton은 `effort` 필드를, 나머지 3개는 `position` 필드를 읽습니다. 로봇 핸드의
상태는 topic 없이 같은 cycle에 state interface로 읽습니다.

각 파일은 따로 복사해 고칠 수 있는 template이며, claim하고 내보내는 reference 형태만 다릅니다.
한 로봇 핸드에서 제어 방식이 다른 command controller 2개를 동시에 active로 둘 수 없으므로, 같은 방식의
skeleton과 command controller를 한 쌍으로 사용합니다.

### 2.2 설정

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
```

| Parameter | 타입 | 기본값 | 설명 |
|---|---|---|---|
| `hand_side` | `string` | 필수 | `left` 또는 `right` |
| `target_controller` | `string` | 필수 | 연결할 command controller 이름 |

오른손은 `hand_side: right`와 오른손 command controller 이름을 사용합니다. `hand_side` parameter가 `left`·`right`가
아니거나 `target_controller`가 비어 있으면 configure가 실패하고, spawner가 `Failed to configure controller`를
출력합니다.

### 2.3 Update 함수 구조

skeleton은 알고리즘 예제가 아니라 구조를 보여 주는 template입니다. `update_and_write_commands()`는 주석으로
구분한 세 블록으로 나뉩니다.

- **READ**: `read_state()`가 상태 멤버를 갱신합니다. 멤버는 [15.3.2 State interface](#32-state-interface)에 있습니다.
- **WRITE**: 알고리즘 자리입니다. template은 `reference_interfaces_`의 입력에 0을 곱하므로 어떤 명령을
  보내도 목표가 0이 됩니다. WRITE 블록을 바꾸십시오.
- **FORWARD**: 16개 값이 모두 유한할 때만 명령을 command controller로 보냅니다. 일부만 유한한 명령은
  warning을 남기고 버립니다. 입력이 없는 cycle에는 아무것도 쓰지 않으며, 마지막 명령이 유지됩니다.

입력은 skeleton 자신의 `~/cmd` topic(단독 실행) 또는 skeleton 위에 chain된 controller로부터 `reference_interfaces_`에
들어옵니다. `on_activate()`가 reference를 NaN으로 채우고, 사용한 입력은 NaN으로 되돌립니다.

## 3. Interface

### 3.1 Reference interface

user controller는 command controller가 내보내는 reference interface 16개에 목표값을 씁니다.
`target_controller`를 `left_joint_position_controller`로 두면 전체 이름은
`left_joint_position_controller/left_thumb_joint0/position`이 됩니다.

| Command controller | Reference 이름 | 단위 |
|---|---|---|
| `JointPositionController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `JointImpedanceController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `ActuatorPositionController` | `{target_controller}/{side}_{actuator}/position_cnt` ×16 | encoder count |
| `ActuatorEffortController` | `{target_controller}/{side}_{actuator}/effort_pct` ×16 | 정격 전류(400 mA)의 0.1%. `1000`이 400 mA |

`{side}`는 `left` 또는 `right`입니다. `{joint}`는 active joint 16개이며 이름의 숫자는 thumb이 0~3, 나머지
finger가 1~3입니다. `{actuator}`도 같은 규칙의 actuator 16개입니다. 이름과 배열 순서는
[1.2 Joint와 actuator](01_specification.md#2-joint와-actuator)에 있습니다.

reference에 쓴 값은 command controller가 `~/cmd` topic으로 받은 값과 같게 처리됩니다.

- NaN인 축은 직전 명령의 값으로 채워집니다. 한 번도 명령을 받지 않은 축이 NaN이면 그 cycle의
  명령을 건너뜁니다.
- Inf인 축은 NaN과 같이 처리되고 `JointPosition reference ignored: it has an Inf value` 같은 warning이 남습니다.
- 한 cycle에 아무 값도 쓰지 않으면 마지막 명령이 유지됩니다.

전환 직후의 동작과 명령 수명은 [9.3 명령 message](09_commands.md#3-명령-message)에 있습니다.

### 3.2 State interface

user controller는 로봇 핸드의 상태를 state interface로 읽습니다. 네 skeleton은 모두
`state_interface_configuration()`에서 state interface를 claim하고, `update_and_write_commands()` 첫머리의
`read_state()`가 state interface 값을 멤버 배열에 복사합니다. 멤버는 각 파일 끝의 주석 블록 하나에 SDK 인덱스 순서로 있습니다.

| 멤버 | 크기 | 단위 | State interface |
|---|---|---|---|
| `joint_position_rad_` | 21 | rad | `{side}_{joint}/position`, passive `joint4` 포함 |
| `actuator_position_cnt_` | 16 | encoder count | `{side}_{actuator}/position_cnt` |
| `actuator_velocity_rpm_` | 16 | rpm | `{side}_{actuator}/velocity_rpm` |
| `actuator_current_ma_` | 16 | mA | `{side}_{actuator}/current_ma` |
| `tactile_finger_` | 5 × 17 | raw 값 | `{side}_{finger}_sensor/tactile_1..17` |
| `tactile_palm1_upper_` · `tactile_palm1_lower_` | 20 · 20 | raw 값 | `{side}_palm_sensor/palm1_upper_1..20` · `palm1_lower_1..20` |
| `tactile_palm2_` | 18 | raw 값 | `{side}_palm_sensor/palm2_1..18` |

`{finger}`는 `thumb`·`index`·`middle`·`ring`·`baby`입니다. tactile bias를 설정하면 tactile 값은
bias와의 차이가 됩니다. bias는 [11.2 Bias](11_tactile_sensors.md#2-bias)에 있습니다.
state interface는 공유되므로 claim해도 broadcaster가 읽는 데 영향을 주지 않습니다.

skeleton이 claim하지 않는 joint state interface도 같은 방법으로 읽을 수 있습니다.
`{side}_{joint}/velocity`는 passive `joint4`를 포함한 joint 21개의 속도[rad/s]이고,
`{side}_{joint}/effort`는 active joint 16개의 추정 토크[N·m]입니다. 추정 방식은
[10.2 Joint state](10_state.md#2-joint-state)에 있습니다.

## 4. Skeleton 실행

joint position skeleton을 mock hardware component로 실행해 command controller가 chained mode로 바뀌고 skeleton의
출력이 mock hardware component에 전달되는 것을 확인합니다. 터미널 2개를 사용합니다.

### 4.1 Mock 실행

터미널 1에서 `aidin_hand2_mock.launch.py` 파일을 실행합니다. joint position command controller가 active로
올라옵니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_rviz:=false
```

mock hardware component가 제공하는 것은
[12.1 제공하는 것](12_run_without_the_robot_hand.md#1-제공하는-것)에 있습니다.

### 4.2 Skeleton 활성화

터미널 2에서 먼저 command controller에 명령을 보내 mock hardware component를 0이 아닌 자세로 옮깁니다. 4.3에서 skeleton이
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

목록에서 두 controller가 모두 `active` 상태이면 연결된 것입니다.

```text
left_joint_position_upper       aidin_hand2_examples/JointPositionUpperController  active
left_joint_position_controller  aidin_hand2_controllers/JointPositionController    active
```

`left_joint_position_upper`가 `left_joint_position_controller`의 reference를 claim했으므로
`left_joint_position_controller`는 chained mode가 되어 명령 topic 입력을 받지 않습니다.

### 4.3 명령 보내기

명령은 skeleton의 `~/cmd` topic에 보냅니다. template은 입력에 0을 곱하므로 값과 관계없이 mock hardware
component가 0 자세로 움직입니다. 16개 이름을 모두 보내야 합니다. 일부 이름만 보내면 나머지가 NaN이 되어 FORWARD 블록이
`JointPosition upper target dropped: not all 16 values are finite` warning을 남기고 그 값을 버립니다.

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

`/joint_states` topic에서 `left_`로 시작하는 joint의 `position`이 모두 0에 가까우면 skeleton의 출력이 mock
hardware component에 전달된 것입니다.

```bash
ros2 topic echo /joint_states --once
```

skeleton을 내리고 command controller의 topic 입력으로 돌아가는 방법은
[15.6 Command controller 해제](#6-command-controller-해제)에 있습니다. mock 실행은 터미널 1에서
`Ctrl-C`로 종료합니다.

### 4.4 로봇 핸드에서 실행

로봇 핸드에서도 같은 controller와 설정 파일을 사용합니다. 다른 점은 다음과 같습니다.

- 목표값은 homing이 끝나 `homing_state` 필드가 `Succeeded`가 된 뒤에 적용됩니다. homing은
  [8.2.3 Home](08_hand_operation.md#23-home)에 있습니다.
- `aidin_hand2.launch.py`가 command controller 4개를 모두 load하므로 [15.6.2 Mode 전환](#62-mode-전환)의
  command controller load 명령어를 건너뜁니다.

> [!WARNING]
> 고치지 않은 skeleton에 명령을 보내면 로봇 핸드가 값과 관계없이 0 자세로 움직입니다.

## 5. 직접 작성

### 5.1 Skeleton에서 시작

사용할 command controller와 같은 방식의 skeleton 소스 하나를 사용자 package로 복사해 시작합니다. skeleton 소스는
파일 하나만으로 빌드되는 template입니다. 복사한 뒤 namespace, 클래스 이름, 파일 끝의 `PLUGINLIB_EXPORT_CLASS`를
새 이름으로 바꿉니다.

알고리즘은 `WRITE` 블록에 씁니다. 입력은 `reference_interfaces_[0..15]`에 있고 단위는
[15.3.1 Reference interface](#31-reference-interface) 표의 단위와 같습니다. 계산한 목표를 `target` 배열에 넣으면
FORWARD 블록이 command controller로 보냅니다. 상태는 [15.3.2 State interface](#32-state-interface)의 멤버에서
읽습니다. 복사한 소스는 `hand_side`·`target_controller` parameter를 그대로 선언하므로 설정 파일도
[15.2.2 설정](#22-설정)의 형식을 따릅니다.

### 5.2 구현 점검 목록

- `command_interface_configuration()`에서 command controller의 reference 이름을 정확히 claim합니다.
- 같은 형태의 reference를 내보내면 user controller 위에 controller를 한 단계 더 chain할 수 있습니다.
- subscriber 콜백에서 [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message를
  이름으로 해석하고, update에는 고정 크기 배열을 넘깁니다.
- 상태는 topic이 아니라 state interface로 읽어 관측과 목표가 같은 cycle에 있게 합니다.
- update에서 NaN과 Inf를 거부합니다.
- activate할 때 reference를 NaN으로 둡니다.
- command controller를 전환하기 전에 user controller를 비활성화합니다.
- 로봇 핸드와 mock hardware component에서 같은 controller와 설정을 사용합니다.

### 5.3 SDK와 함께 빌드

skeleton은 SDK의 상수(`kActuatorCount`·`kActiveJointCount` 등, `<aidin_hand2/types/description.hpp>`)를
사용합니다. 사용자 package에서 SDK를 쓰려면 `CMakeLists.txt`에서 SDK를 찾고 target에 연결합니다. SDK는
[5.2 SDK 설치](05_installation.md#2-sdk-설치)에서 `sdk/install.sh`가 `/usr/local`에 설치한 것을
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
않습니다. 넣으면 `rosdep install`이 `aidin_hand2` key를 찾지 못해 실패합니다.

plugin 설명 파일은 controller_manager가 `--controller-type`의 이름으로 클래스를 찾는 데 사용합니다.
`library path`는 CMake의 library 이름, `type` 속성은 `PLUGINLIB_EXPORT_CLASS`의 클래스와 같아야 합니다.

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
사용할 수 있습니다. 두 함수는 로봇 핸드의 model을 인자로 받으므로 `{side}_hand_model` launch 인자와 같은
model을 넘겨야 합니다. `{side}_hand_model` 인자는 [7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)에 있고,
함수 사용법은 SDK 문서의
[6. Kinematics](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/06_cpp_usage_guide.md#6-kinematics)에
있습니다.

### 5.4 작성한 controller load

워크스페이스 root에서 package를 빌드하고 환경을 다시 적용합니다.

```bash
cd ~/your_ws
colcon build --packages-select my_hand_controllers
source ~/your_ws/install/setup.bash
```

[15.4.2 Skeleton 활성화](#42-skeleton-활성화)의 spawner·`switch_controllers` 명령어에서 controller 이름,
`--controller-type`, `--param-file`만 작성한 controller에 맞게 바꿔 실행합니다. `--inactive`를 빼면 spawner가 activate까지
합니다.

user controller는 연결할 command controller가 `active`여야 activate할 수 있습니다. command controller가
`inactive`이면 controller_manager가 `The following controller with name 'left_joint_impedance_controller' is not
active and will not be activated.` 같은 warning을 남기고 요청을 거부합니다. 같은 `switch_controllers` 요청에서
command controller와 함께 activate하는 것은 됩니다. 사용자 launch 파일에서는 user controller의 spawner가 명령
controller의 spawner가 끝난 뒤에 실행되게 합니다. launch 파일 구성은 [14.2 Launch 파일에 include 추가](14_ros2_control_integration.md#2-launch-파일에-include-추가)에
있습니다.

작성한 user controller는 mock hardware component로 먼저 시험할 수 있습니다.
mock hardware component가 제공하는 것은 [12.1 제공하는 것](12_run_without_the_robot_hand.md#1-제공하는-것)에 있습니다.

## 6. Command controller 해제

user controller가 active인 동안 command controller는 chained mode에 있어 `~/cmd` topic을 받지 않고,
비활성화하거나 다른 command controller로 전환할 수도 없습니다. 항상 user controller를 먼저 내립니다.

### 6.1 해제

user controller를 비활성화하고 controller_manager에서 내립니다.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_upper
ros2 control unload_controller left_joint_position_upper
```

user controller를 비활성화하면 command controller는 chained mode에서 벗어나 다시 `~/cmd` topic을
받습니다.

user controller를 내리지 않고 command controller를 비활성화하거나 전환하면 `switch_controllers`가
`Error switching controllers, check controller_manager logs`를 출력하고, controller_manager가 아무 controller도
전환하지 않습니다. `ros2 launch`를 실행한 터미널에는 다음 warning이 남습니다.

```text
Could not deactivate controller with name 'left_joint_position_controller' because preceding controller with name 'left_joint_position_upper' is active and will not be deactivated.
```

### 6.2 Mode 전환

다른 제어 방식의 skeleton을 사용하려면 현재 user controller를 먼저 비활성화하고, command controller 2개를 한 번에
전환한 뒤, 새 user controller를 마지막에 activate합니다. 한 로봇 핸드에서 제어 방식이 다른 command controller 2개를
동시에 active로 둘 수 없습니다. 아래는 [15.6.1 해제](#61-해제)를 마친 뒤 joint impedance로 바꾸는 예입니다.

`aidin_hand2_mock.launch.py` 파일은 joint position command controller만 실행하므로 joint impedance command controller를
먼저 load합니다. 로봇 핸드에서는 `aidin_hand2.launch.py`가 이미 load했으므로 이 명령어를 건너뜁니다.

```bash
ros2 run controller_manager spawner left_joint_impedance_controller \
  --inactive \
  --controller-manager /controller_manager
```

command controller를 전환하고 joint impedance skeleton을 실행합니다.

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

`ros2 control list_controllers`에서 `left_joint_impedance_upper`와 `left_joint_impedance_controller`가 `active` 상태이고
`left_joint_position_controller`가 `inactive` 상태이면 바뀐 것입니다. 전환 방법은
[9.2 Controller 전환](09_commands.md#2-controller-전환)에 있습니다.
