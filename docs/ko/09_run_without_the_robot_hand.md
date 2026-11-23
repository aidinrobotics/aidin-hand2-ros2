[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Run without the robot hand

로봇 핸드 없이 mock으로 wrapper를 실행하고, controller 확인부터 command 전송과 종료까지 확인합니다.
로봇 핸드가 도착하기 전에 wrapper를 살펴볼 때, 자기 로봇의 launch에 로봇 핸드를 넣어 시험할 때,
user controller를 개발할 때 씁니다. 먼저 [Installation](03_installation.md)을 마치십시오.
RT kernel·CAN 설정과 homing은 필요하지 않습니다.

예제는 왼손을 사용합니다. `{side}`는 `left` 또는 `right`입니다.
새 터미널을 열 때마다 ROS 2와 workspace 환경을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. What the mock covers**](#1-what-the-mock-covers)<br>
&nbsp;&nbsp;[**2. Launch**](#2-launch)<br>
&nbsp;&nbsp;[**3. Check the controllers**](#3-check-the-controllers)<br>
&nbsp;&nbsp;[**4. Send a command**](#4-send-a-command)<br>
&nbsp;&nbsp;[**5. Stop**](#5-stop)<br>
&nbsp;&nbsp;[**6. Mock in your own launch**](#6-mock-in-your-own-launch)

## 1. What the mock covers

mock은 로봇 핸드의 [hardware component](../../README.ko.md#terms)를 대신해 CAN과 drive 없이 SDK의
kinematics로 자세를 계산합니다. 로봇 핸드와 같은 command topic으로 입력을 보내고 `/joint_states` topic으로
결과를 확인합니다. 로봇 핸드와 다른 점은 다음과 같습니다.

| Feature | Mock |
|---|---|
| [command 적용 조건](06_hand_operation.md#12-when-commands-apply) | homing과 `lifecycle`이 없습니다. command controller가 `active`이면 command를 바로 적용합니다 |
| [command controller](07_commands.md#1-choose-a-controller) 4종 | 로봇 핸드와 같은 이름과 `~/cmd` topic을 씁니다. mock launch는 joint position만 load합니다 |
| [joint position](07_commands.md#4-joint-position)·[joint impedance](07_commands.md#5-joint-impedance) | 도달 범위 보정과 kinematics 계산 결과를 즉시 반영합니다. filter와 stiffness는 적용하지 않습니다 |
| [actuator position](07_commands.md#6-actuator-position) | kinematics로 계산한 joint 각도를 반영합니다 |
| [actuator effort](07_commands.md#7-actuator-effort) | 자세를 바꾸지 않습니다 |
| 활성화·전환 뒤 [첫 command](07_commands.md#3-command-message) | 16개 이름을 모두 담아야 적용합니다. 일부만 담으면 warning 없이 자세를 유지합니다 |
| [`/joint_states`](08_state.md#2-joint-states) | 제공합니다. velocity는 자세가 바뀐 cycle에만 값이 있고 active joint의 effort는 `0`입니다 |
| actuator [state interface](11_user_controllers.md#3-interfaces) | `position_cnt`는 계산한 위치이고 `velocity_rpm`·`current_ma`는 항상 `0`입니다 |
| tactile [state interface](11_user_controllers.md#3-interfaces) | 없습니다. user controller의 `read_tactile`을 `true`로 두면 activate에 실패합니다 |
| [`hand_state`·`hand_diagnostics`·`controller_config`](08_state.md#1-topics) | 없습니다. 이 topic을 발행하는 손별 broadcaster 셋은 activate에 실패합니다 |
| [service](06_hand_operation.md#2-services) | 없습니다. `~/run`·`~/stop`·`~/home`·`~/reconnect`와 tactile bias service 모두 해당합니다 |
| [runtime parameter](07_commands.md#82-change-and-keep-settings) | 없습니다. `max_effort`·filter·stiffness를 바꿀 `/{side}_hand_control` node가 없습니다 |
| [hand model](05_launch_and_configuration.md#21-argument-list) | mock launch는 Gen2 kinematics만 씁니다. Gen2B는 [6. Mock in your own launch](#6-mock-in-your-own-launch)처럼 지정합니다 |

mock은 controller 연결과 목표값 전달을 확인하는 용도입니다. 로봇 핸드의 운동·힘 응답을 재현하지 않습니다.

## 2. Launch

양손 mock과 RViz를 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py
```

RViz에 양손이 나타납니다. 왼손과 오른손은 URDF에서 y축으로 ±0.1 m 벌려 두므로 겹치지 않습니다.
launch는 이 터미널에서 계속 실행되므로 이후 명령은 다른 터미널에서 실행합니다.
출력의 `[Deprecated] Passing the robot description parameter ...`와
`Could not enable FIFO RT scheduling policy` warning은 mock 실행에 영향을 주지 않습니다.

인자는 다음 셋입니다. CAN·homing·model 인자는 없습니다.

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | 왼손 mock을 만듭니다 |
| `use_right_hand` | `true` | 오른손 mock을 만듭니다 |
| `use_rviz` | `true` | RViz를 실행합니다. config는 `aidin_hand2_description/rviz/view_robot.rviz` |

다음은 왼손만 RViz 없이 실행하는 예입니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_right_hand:=false use_rviz:=false
```

`left_hand_model`·`right_hand_model` 인자를 받지 않으므로 mock launch는 항상 Gen2 kinematics로 계산합니다.
Gen2B로 확인하려면 [6. Mock in your own launch](#6-mock-in-your-own-launch)처럼 매크로 인자 `hand_model`을 지정합니다.

## 3. Check the controllers

다른 터미널에서 hardware component와 controller 상태를 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
```

출력에서 다음을 확인합니다.

- hardware component `left_hand_control`과 `right_hand_control`이 `active` 상태이고, `plugin name`이
  `aidin_hand2_hardware/AidinHand2MockSystemInterface`입니다. 로봇 핸드이면
  `aidin_hand2_hardware/AidinHand2SystemInterface`입니다.
- `joint_state_broadcaster`, `left_joint_position_controller`, `right_joint_position_controller`가
  `active` 상태입니다.

mock launch는 command controller 중 joint position 하나만 올리고, 손별 broadcaster는 올리지 않습니다.
hardware component와 controller의 `active` 상태가 뜻하는 것은 [1.1 Lifecycle](06_hand_operation.md#11-lifecycle)에 있습니다.

## 4. Send a command

`left_joint_position_controller`의 `~/cmd` topic에 `sensor_msgs/JointState` message를 보냅니다. mock에서는
활성화 뒤 첫 command에 active joint 16개의 이름을 모두 담아야 합니다. 이름과 필드 규칙은
[3. Command message](07_commands.md#3-command-message)에 있습니다.

다음은 SDK 예제 `09_joint_position.cpp`의 grasp 자세를 왼손에 보내는 예입니다. 목표 단위는 rad입니다.

```bash
ros2 topic pub --once \
  /left_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25,
               0.08, 0.45, 0.30,
               0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50,
               -0.08, 0.75, 0.60]}"
```

RViz에서 왼손이 grasp 자세로 굽고, `/joint_states` topic에 반영됩니다. 반영된 값을 읽습니다.

```bash
ros2 topic echo /joint_states --once
```

`name` 배열에서 `left_index_joint1`과 `left_index_joint2`를 찾습니다. 같은 위치의 `position` 값이
각각 0.08과 0.45 근처인지 확인합니다. 도달 범위 보정과 kinematics 계산을 거치므로
입력과 소수점 아래에서 다를 수 있습니다.

첫 command 뒤에는 바꿀 이름만 보내도 됩니다. 슬라이더로 보내는 방법은
[4. Joint position](07_commands.md#4-joint-position)에 있습니다.

다른 command controller는 mock launch가 load하지 않았으므로 `inactive` 상태로 load한 뒤 전환합니다.
다음은 joint impedance로 바꾸는 예입니다.

```bash
ros2 control load_controller --set-state inactive left_joint_impedance_controller
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

전환한 뒤에는 위와 같은 message를 `/left_joint_impedance_controller/cmd`로 보냅니다. 첫 command에는 다시
16개 이름을 모두 담습니다. 전환 규칙은 [2. Switch controllers](07_commands.md#2-switch-controllers)에 있습니다.

## 5. Stop

mock을 실행한 터미널에서 `Ctrl-C`를 누르고 프롬프트가 돌아올 때까지 기다립니다.

> [!IMPORTANT]
> 로봇 핸드 launch와 mock은 같은 node·controller 이름을 사용합니다. 로봇 핸드를 실행하기 전에 mock을
> 종료하십시오.

로봇 핸드를 실행하려면 [Real-time kernel setup](01_real_time_kernel_setup.md)과
[CAN-FD setup](02_can_fd_setup.md)을 마친 뒤 [First run](04_first_run.md)으로 진행합니다.

## 6. Mock in your own launch

자기 로봇의 URDF에서 제어 설정 매크로 `aidin_hand2_ros2_control`에 `use_mock="true"`를 주면 그 launch가
로봇 핸드 대신 mock을 실행합니다. 매크로 호출과 필수 인자는
[2. Add the hand to the URDF](10_add_to_your_robot.md#2-add-the-hand-to-the-urdf)에 있습니다.

`use_mock`을 xacro 인자로 받아 매크로에 넘기면 launch에서 mock과 로봇 핸드를 고를 수 있습니다.

```xml
<xacro:arg name="use_mock" default="false"/>

<xacro:aidin_hand2_ros2_control
  name="left_hand_control" prefix="left_" hand_side="left" can_interface="can0"
  hand_model="gen2"
  auto_home="false"
  use_mock="$(arg use_mock)"/>
```

launch에서는 xacro를 처리할 때 이 인자를 넘깁니다. `xacro_file`은 자기 URDF의 경로입니다.

```python
from launch.actions import DeclareLaunchArgument
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.parameter_descriptions import ParameterValue

use_mock_arg = DeclareLaunchArgument("use_mock", default_value="false")
robot_description = ParameterValue(
    Command(["xacro ", xacro_file, " use_mock:=", LaunchConfiguration("use_mock")]),
    value_type=str,
)
```

mock은 매크로 인자 중 `hand_side`와 `hand_model`만 씁니다. 매크로의 `hand_model`은 mock에도 적용되므로
Gen2B kinematics는 이 방법으로 확인합니다. `can_interface`는 mock에서 쓰지 않지만 필수 인자입니다. 빼면
xacro가 `Undefined parameters [can_interface]`로 실패합니다.

mock으로 실행할 때는 controller 구성을 [1. What the mock covers](#1-what-the-mock-covers)에 맞춥니다.

- command controller와 `joint_state_broadcaster`는 로봇 핸드와 같은 YAML과 spawner를 씁니다.
- `{side}_hand_state_broadcaster`·`{side}_diagnostics_broadcaster`·`{side}_controller_config_broadcaster`는
  spawn하지 않습니다. spawn하면 activate에 실패하고 `inactive` 상태로 남으며, launch 출력에 다음과 같은
  error가 나옵니다.

  ```text
  Can't activate controller 'left_hand_state_broadcaster': State interface with key 'left_thumb_sensor/tactile_1' does not exist
  ```

- `aidin_hand2_controllers.launch.py`는 세 broadcaster도 spawn하므로 mock에서는 쓰지 않고, 필요한 controller를
  개별 spawner로 실행합니다.
- user controller는 로봇 핸드와 같은 controller와 설정을 쓰고 `read_tactile` parameter만 `false`로 둡니다.
- mock에는 `/{side}_hand_control` node가 없으므로 service를 호출하거나 parameter를 바꾸는 코드는 응답을
  받지 못합니다.

로봇 핸드로 돌아갈 때는 `use_mock:=false`로 실행하고 세 broadcaster를 함께 spawn합니다. 확인 순서는
[5. Verify](10_add_to_your_robot.md#5-verify)에 있습니다.
