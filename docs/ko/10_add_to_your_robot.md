[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Add to your robot

로봇 핸드를 기존 로봇의 URDF와 `ros2_control_node`에 추가하고, controller를 실행해 동작을 확인합니다.
모델을 RViz로 보는 방법과 ROS 2 밖의 도구에서 여는 URDF도 함께 설명합니다.
먼저 [First run](04_first_run.md)으로 로봇 핸드의 단독 동작을 확인하십시오.

예제는 기존 로봇에 왼손을 추가하며 CAN interface는 `can0`입니다. `{side}`는 `left` 또는 `right`입니다.
수정할 파일은 사용자의 로봇 package에 있는 다음 세 파일이고, 경로는 예시입니다.

| Order | Your file (example) | Change |
|---|---|---|
| 1 | `my_robot_description/urdf/my_robot.urdf.xacro` | 로봇 핸드의 모델·제어 설정 매크로를 호출합니다. [2. Add the hand to the URDF](#2-add-the-hand-to-the-urdf) |
| 2 | `my_robot_bringup/config/controllers.yaml` | controller와 broadcaster를 선언합니다. [3. Controller configuration](#3-controller-configuration) |
| 3 | `my_robot_bringup/launch/my_robot.launch.py` | 수정한 URDF와 YAML을 전달하고 controller를 실행합니다. [4. Launch](#4-launch) |

새 터미널을 열 때마다 ROS 2와 workspace 환경을 적용합니다. `~/your_ws`는
[Installation](03_installation.md)에서 만든 workspace입니다. 사용자의 로봇 package가 다른 workspace에
있으면 그 workspace의 `setup.bash`도 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. Description files**](#1-description-files)<br>
&nbsp;&nbsp;[**2. Add the hand to the URDF**](#2-add-the-hand-to-the-urdf)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Files and macro calls](#21-files-and-macro-calls)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Macro settings](#22-macro-settings)<br>
&nbsp;&nbsp;[**3. Controller configuration**](#3-controller-configuration)<br>
&nbsp;&nbsp;[**4. Launch**](#4-launch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Pass the URDF and YAML](#41-pass-the-urdf-and-yaml)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Spawn the controllers](#42-spawn-the-controllers)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Include the controller launch](#43-include-the-controller-launch)<br>
&nbsp;&nbsp;[**5. Verify**](#5-verify)<br>
&nbsp;&nbsp;[**6. View the model**](#6-view-the-model)<br>
&nbsp;&nbsp;[**7. URDF for other tools**](#7-urdf-for-other-tools)

## 1. Description files

로봇 핸드의 xacro·URDF와 mesh는 `aidin_hand2_description` package가 제공합니다. 아래 경로는 이 package
디렉터리 기준이고, 빌드하면 같은 구조로
`~/your_ws/install/aidin_hand2_description/share/aidin_hand2_description/`에 설치됩니다.

모델은 한 손에 joint 21개와 actuator 16개를 포함합니다. 각 finger의 `joint4`는 four-bar로 같은 finger의
`joint3`에 연결된 수동 joint이므로 actuator가 없습니다. 촉각 센서는 finger마다 셋, 손바닥에 둘, 합쳐 한 손에
링크 17개이고 모두 fixed joint로 붙습니다. actuator가 없고 TF에서 각 패드의 위치를 얻기 위한 것입니다.

| Directory | Purpose |
|---|---|
| [xacro/](../../aidin_hand2_description/xacro) | ROS 2가 모델을 만드는 원본. 왼손·오른손 모델 매크로와, 단독 실행 launch가 쓰는 최상위 [aidin_hand2.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2.urdf.xacro) |
| [ros2_control/](../../aidin_hand2_description/ros2_control) | 로봇 핸드·mock 제어 설정 매크로 |
| [urdf/](../../aidin_hand2_description/urdf) | `package://`를 해석하지 않는 도구용 전개본. [7. URDF for other tools](#7-urdf-for-other-tools) |
| [meshes/](../../aidin_hand2_description/meshes) | 손별 visual·collision mesh. 파일 이름이 그 mesh를 그리는 링크 이름과 같습니다 |
| [launch/](../../aidin_hand2_description/launch) | [description.launch.py](../../aidin_hand2_description/launch/description.launch.py)로 모델을 시각화합니다. [6. View the model](#6-view-the-model) |
| [rviz/](../../aidin_hand2_description/rviz) | `description.launch.py`와 mock launch가 여는 RViz 설정 |

## 2. Add the hand to the URDF

### 2.1 Files and macro calls

수정할 파일은 사용자의 로봇 URDF입니다. 예제에서는
`my_robot_description/urdf/my_robot.urdf.xacro`를 사용합니다.

`aidin_hand2_description` package는 로봇 핸드의 모델과 제어 설정을 xacro 파일로 제공합니다.
사용자 URDF에서 이 파일을 불러와 사용할 수 있으므로, 제공된 파일의 내용을 직접 고칠 필요는 없습니다.

xacro 매크로는 이름을 붙여 재사용할 수 있게 만든 XML 묶음입니다. 매크로를 정의한 `.xacro` 파일을
`<xacro:include>`로 불러온 뒤, `<xacro:매크로이름 ...>`으로 호출하면 해당 내용이 URDF에 추가됩니다.
로봇 핸드에는 **모델을 추가하는 매크로와 제어 설정을 추가하는 매크로**가 필요합니다.

아래 파일은 모두 `aidin_hand2_description` package 안에 있습니다. 최상위 `aidin_hand2.urdf.xacro`는
`world` 링크를 만드는 단독 실행용이므로 사용자 URDF에서는 아래 파일을 불러옵니다.

| Purpose | Macro name | Definition file |
|---|---|---|
| 왼손의 링크·joint·mesh와 부착 위치 | `aidin_hand2_left` | [xacro/aidin_hand2_left.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_left.urdf.xacro) |
| 오른손의 링크·joint·mesh와 부착 위치 | `aidin_hand2_right` | [xacro/aidin_hand2_right.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_right.urdf.xacro) |
| 좌우 구분·CAN 연결 등 제어 설정 | `aidin_hand2_ros2_control` | [ros2_control/aidin_hand2.ros2_control.xacro](../../aidin_hand2_description/ros2_control/aidin_hand2.ros2_control.xacro) |

다음은 왼손을 붙이는 예제입니다. `$(find aidin_hand2_description)`은 설치된 package의 공유 디렉터리를
찾는 xacro 표현식이므로, 사용자의 workspace 절대 경로를 적지 않아도 됩니다.

아래 내용을 기존 URDF의 `<robot>` 요소 안에 추가합니다. 바깥 `<robot>`은 위치를 보여 주기
위한 것으로, 기존 `<robot>` 안에 다시 중첩하지 않습니다. 기존 요소에 `xmlns:xacro`가 없다면 추가하십시오.
예제의 `my_arm_left_tool0`는 기존 로봇의 링크 이름으로 바꿉니다.

```xml
<robot xmlns:xacro="http://www.ros.org/wiki/xacro" name="my_robot">
  <!-- 기존 로봇의 링크·joint 정의는 유지합니다. -->

  <!-- 제공된 매크로 정의를 불러옵니다. -->
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_left.urdf.xacro"/>
  <xacro:include filename="$(find aidin_hand2_description)/ros2_control/aidin_hand2.ros2_control.xacro"/>

  <!-- 왼손 모델을 기존 로봇의 링크에 붙입니다. -->
  <xacro:aidin_hand2_left prefix="left_" parent="my_arm_left_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_left>

  <!-- 왼손의 제어 설정을 추가합니다. -->
  <xacro:aidin_hand2_ros2_control
    name="left_hand_control" prefix="left_" hand_side="left" can_interface="can0"
    hand_model="gen2"
    auto_home="false"
    rt_cpu_affinity="-1"
    disabled_actuators=""
    auto_reconnect="false"
    auto_reconnect_timeout_ms="0"
    auto_reconnect_home="false"
    use_mock="false"/>
</robot>
```

모델의 `parent`는 부착할 기존 로봇의 링크 이름입니다. `<origin>`은 해당 링크 기준의 부착 위치
`xyz` [m]와 회전 `rpy` [rad]입니다. 예제의 `0`은 위치·회전 오프셋이 없는 경우이며 실제 장착 위치에
맞게 바꾸십시오. 같은 손의 모델 매크로와 제어 설정 매크로는 `prefix`를 일치시킵니다.

제어 설정 매크로에는 인자 12개를 모두 적었습니다. `name`·`prefix`·`hand_side`·`can_interface` 넷은
필수이고 나머지 여덟은 기본값이 있으므로, 기본값을 그대로 쓸 인자는 생략해도 됩니다. 각 인자의 뜻은
[2.2 Macro settings](#22-macro-settings)에 있습니다.

예제에서 기본값과 다르게 지정한 인자는 `auto_home` 하나이며, 나머지 일곱은 기본값을 그대로 적은 것입니다.
`auto_home`을 생략하면 기본값 `true`가 적용되어 launch 직후 로봇 핸드가 hard stop까지 움직입니다.
첫 실행에서는 예제처럼 `false`를 지정하고, 주변을 확인한 뒤 homing을 시작하십시오.

예제의 `can0`은 예시값입니다. 로봇 핸드가 연결된 CAN interface 이름은 컴퓨터마다 다르므로
실제 이름으로 바꾸십시오. `hand_model` 인자는 로봇 핸드를 전달할 때 함께 알려 주는 model이며, Gen2B이면
`gen2b`로 바꾸십시오.

양손을 붙이려면 같은 `<robot>` 안에 오른손의 모델 파일과 호출 한 쌍을 추가합니다. 제어 설정 파일은
좌우가 같은 매크로를 쓰므로 한 번만 불러옵니다. 다음은 기본값을 쓰는 인자를 생략한 예입니다.

```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_right.urdf.xacro"/>

  <xacro:aidin_hand2_right prefix="right_" parent="my_arm_right_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_right>

  <xacro:aidin_hand2_ros2_control
    name="right_hand_control" prefix="right_" hand_side="right" can_interface="can1"
    auto_home="false"/>
```

### 2.2 Macro settings

`aidin_hand2_ros2_control` 매크로를 호출할 때 지정하는 값입니다. 바꾸려면 URDF를 다시 만들어 launch합니다.
다음 넷은 매크로에서만 지정합니다.

| Argument | Type | Default | Description |
|---|---|---|---|
| `name` | string | 필수 | hardware component 이름. service node 이름과 초기 설정 블록의 이름으로도 쓰입니다. 다른 문서의 명령과 GUI bridge는 `{side}_hand_control`을 씁니다 |
| `prefix` | string | 필수 | joint·actuator·interface 이름 접두어. `hand_side` 값에 `_`를 붙인 `left_` 또는 `right_` |
| `hand_side` | string | 필수 | `left` 또는 `right`. CAN ID와 kinematics를 결정합니다 |
| `use_mock` | bool | `false` | CAN 대신 kinematics mock backend를 씁니다. [6. Mock in your own launch](09_run_without_the_robot_hand.md#6-mock-in-your-own-launch) |

로봇 핸드가 내보내는 joint·interface 이름은 `hand_side` 인자 값으로 정해집니다. `prefix`에 다른 값을 주면
URDF의 joint 이름과 어긋나므로 `hand_side`가 `left`이면 `left_`를 씁니다. `name`은 hardware component마다
달라야 하므로 좌우를 구별해 지정합니다.

나머지 여덟 인자 `can_interface`·`hand_model`·`auto_home`·`rt_cpu_affinity`·`disabled_actuators`·`auto_reconnect`·
`auto_reconnect_timeout_ms`·`auto_reconnect_home`은 단독 실행 launch의 인자가 전달하는 값과 같습니다.
각 값의 뜻과 기본값, 대응하는 launch 인자는 [2.1 Argument list](05_launch_and_configuration.md#21-argument-list)에
있습니다.

`hand_side` 인자는 `left`·`right`, `hand_model` 인자는 `gen2`·`gen2b` 중 하나여야 하고
`can_interface`는 비워 둘 수 없습니다. 링크와 mesh는 두 model이 같으므로 `aidin_hand2_left`·`aidin_hand2_right`
매크로는 model과 관계없이 그대로 씁니다.

## 3. Controller configuration

로봇의 controller 설정 파일(예: `my_robot_bringup/config/controllers.yaml`)을 엽니다. 아래 예제는 joint position
제어와 상태·진단 확인에 필요한 controller를 선언합니다. 기존 로봇에 `joint_state_broadcaster`가 있다면
기존 선언을 사용하고 중복으로 추가하지 않습니다.

| Controller | Type | Role |
|---|---|---|
| `joint_state_broadcaster` | `joint_state_broadcaster/JointStateBroadcaster` | 로봇의 모든 joint 각도·속도·effort를 `/joint_states` topic으로 발행합니다. 로봇에 하나 |
| `left_joint_position_controller` | `aidin_hand2_controllers/JointPositionController` | active joint 16개의 목표 각도[rad]를 받습니다 |
| `left_hand_state_broadcaster` | `aidin_hand2_controllers/HandStateBroadcaster` | joint·actuator·tactile 관측과 적용된 command를 `~/hand_state` topic으로 발행합니다 |
| `left_diagnostics_broadcaster` | `aidin_hand2_controllers/DiagnosticsBroadcaster` | lifecycle과 `Faulted` 원인, homing, 제어·통신 루프 통계, actuator fault를 `~/hand_diagnostics` topic으로 발행합니다 |
| `left_controller_config_broadcaster` | `aidin_hand2_controllers/ControllerConfigBroadcaster` | SDK에 적용된 max effort와 controller 설정을 `~/controller_config` topic으로 발행합니다 |

기존 `controllers.yaml`에 다음 선언과 설정을 합칩니다.

```yaml
controller_manager:
  ros__parameters:
    update_rate: 500                    # 로봇 핸드의 고정 제어 주기 500 Hz와 같게

    joint_state_broadcaster:
      type: joint_state_broadcaster/JointStateBroadcaster
    left_joint_position_controller:
      type: aidin_hand2_controllers/JointPositionController
    left_hand_state_broadcaster:
      type: aidin_hand2_controllers/HandStateBroadcaster
    left_diagnostics_broadcaster:
      type: aidin_hand2_controllers/DiagnosticsBroadcaster
    left_controller_config_broadcaster:
      type: aidin_hand2_controllers/ControllerConfigBroadcaster

joint_state_broadcaster:
  ros__parameters:
    update_rate: 100                    # 발행 주기. 없으면 500 Hz

left_joint_position_controller:
  ros__parameters:
    hand_side: left                     # prefix가 아니라 side 값

left_hand_state_broadcaster:
  ros__parameters:
    hand_side: left
    update_rate: 100

left_diagnostics_broadcaster:
  ros__parameters:
    hand_side: left
    update_rate: 20

left_controller_config_broadcaster:
  ros__parameters:
    hand_side: left                     # 값이 바뀔 때만 발행하므로 update_rate는 두지 않습니다
```

controller_manager의 `update_rate` parameter는 로봇 핸드의 고정 제어 주기와 같은 `500`으로 둡니다. 이보다
낮으면 목표값이 계단 모양으로 전달됩니다. 배포된 `controllers.yaml` 전체의 구성은
[4. Controller configuration](05_launch_and_configuration.md#4-controller-configuration)에 있습니다.

로봇 핸드의 controller와 broadcaster는 모두 `hand_side` parameter가 필수이고, 값은 `left` 또는 `right`입니다.
`hand_side` parameter는 `prefix`가 아니라 side 값입니다. `left_`를 주면 controller가 configure에서 실패합니다.
broadcaster의 `update_rate` parameter를 지정하지 않으면 controller_manager 주기(500 Hz)로 발행됩니다.
예제는 배포된 `controllers.yaml`과 같이 `hand_state`를 100 Hz, `hand_diagnostics`를 20 Hz로 설정합니다.

다른 command controller는 필요할 때 추가합니다. 로봇 핸드마다 command controller 하나만
활성화할 수 있습니다. 종류와 입력은 [1. Choose a controller](07_commands.md#1-choose-a-controller),
전환 방법은 [2. Switch controllers](07_commands.md#2-switch-controllers)에서 확인하십시오.
[4.3 Include the controller launch](#43-include-the-controller-launch)를 쓰려면 다음 셋도 선언해야 합니다.

```yaml
controller_manager:
  ros__parameters:
    left_actuator_position_controller:
      type: aidin_hand2_controllers/ActuatorPositionController
    left_actuator_effort_controller:
      type: aidin_hand2_controllers/ActuatorEffortController
    left_joint_impedance_controller:
      type: aidin_hand2_controllers/JointImpedanceController

left_actuator_position_controller:
  ros__parameters:
    hand_side: left

left_actuator_effort_controller:
  ros__parameters:
    hand_side: left

left_joint_impedance_controller:
  ros__parameters:
    hand_side: left
```

effort 상한과 controller 설정을 시작할 때 적용하려면 같은 YAML에 hardware component 이름의 블록
(`left_hand_control`)을 추가합니다. 이름은 매크로의 `name` 값과 같아야 하고, 블록을 두지 않으면 기본값을
사용합니다. 블록의 내용은 [8.2 Change and keep settings](07_commands.md#82-change-and-keep-settings)에 있습니다.

## 4. Launch

### 4.1 Pass the URDF and YAML

로봇의 launch 파일을 엽니다. 예제에서는 `my_robot_bringup/launch/my_robot.launch.py`입니다.
[2. Add the hand to the URDF](#2-add-the-hand-to-the-urdf)와
[3. Controller configuration](#3-controller-configuration)에서 수정한 URDF와 YAML을 읽도록 지정합니다. `ros2_control_node`에는 두 설정을 함께 전달하고,
`robot_state_publisher`에도 같은 URDF를 전달합니다.

다음은 기존 launch에서 두 node를 구성하는 부분입니다. `robot_description`은 전체 로봇 xacro를 처리한
문자열이고, `controllers_yaml`은 앞에서 수정한 YAML의 절대 경로입니다. 이미 있는 node 선언을 수정하며
두 번째 `ros2_control_node`를 추가하지 않습니다.

```python
from launch_ros.actions import Node

control_node = Node(
    package="controller_manager",
    executable="ros2_control_node",
    parameters=[{"robot_description": robot_description}, controllers_yaml],
    output="screen",
)

robot_state_publisher = Node(
    package="robot_state_publisher",
    executable="robot_state_publisher",
    parameters=[{"robot_description": robot_description}],
    output="screen",
)
```

launch가 URDF와 YAML을 설치 경로에서 읽는다면 수정한 뒤 로봇 package를 다시 빌드합니다.

> [!WARNING]
> launch를 실행하면 actuator가 enable되어 토크가 걸립니다. 매크로의 `auto_home` 인자가 `"true"`이면
> AIDIN Hand Gen2가 곧바로 hard stop까지 움직입니다. 주변을 비운 뒤 실행하십시오.

기존 로봇 launch를 실행합니다.

```bash
ros2 launch my_robot_bringup my_robot.launch.py
```

### 4.2 Spawn the controllers

다른 터미널에서 hardware component를 확인합니다.

```bash
ros2 control list_hardware_components
```

`left_hand_control`이 `active` 상태이면 선언한 controller를 실행합니다.
기존 로봇 launch가 이미 활성화한 controller는 다시 spawn하지 않습니다.

```bash
ros2 run controller_manager spawner left_joint_position_controller \
  left_hand_state_broadcaster left_diagnostics_broadcaster left_controller_config_broadcaster \
  --controller-manager /controller_manager
```

`joint_state_broadcaster`가 아직 실행되지 않은 경우에만 추가로 실행합니다.

```bash
ros2 run controller_manager spawner joint_state_broadcaster \
  --controller-manager /controller_manager
```

다른 command controller를 선언했다면 `--inactive`를 붙여 spawn합니다. 그 controller는 `inactive` 상태로
준비되고, 전환할 때 활성화됩니다.

```bash
ros2 run controller_manager spawner left_joint_impedance_controller \
  --inactive --controller-manager /controller_manager
```

### 4.3 Include the controller launch

`aidin_hand2_controllers.launch.py`는 이미 실행 중인 controller_manager에 controller를 spawn합니다.
자기 launch로 `ros2_control_node`를 실행하고 controller 이름을 `left_`·`right_` 관례로 둔 경우에 씁니다.
사용하려면 선택한 쪽의 command controller 4개와 broadcaster 3개, `joint_state_broadcaster`를 모두 YAML에
선언해야 합니다.

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | 왼손 controller를 spawn합니다 |
| `use_right_hand` | `true` | 오른손 controller를 spawn합니다 |
| `controller_manager` | `/controller_manager` | 대상 controller_manager node 이름 |

이 launch는 `joint_state_broadcaster`도 spawn합니다. 기존 로봇 launch가 이미 `joint_state_broadcaster`를
활성화했다면 이 spawner는 실패하므로, 그때는 [4.2 Spawn the controllers](#42-spawn-the-controllers)의
개별 spawner를 쓰십시오.

기본값은 다른 launch 파일과 같이 양손입니다. 다음은 기존 로봇 launch에서 왼손 controller만 기본
controller_manager에 올리는 예입니다. 반환된 `hand_controllers`를 launch description에 추가합니다.

```python
import os

from ament_index_python.packages import get_package_share_directory
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource

hand_controllers = IncludeLaunchDescription(
    PythonLaunchDescriptionSource(os.path.join(
        get_package_share_directory("aidin_hand2_bringup"),
        "launch", "aidin_hand2_controllers.launch.py")),
    launch_arguments={
        "use_left_hand": "true",
        "use_right_hand": "false",
        "controller_manager": "/controller_manager",
    }.items(),
)
```

터미널에서 따로 실행해도 됩니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_controllers.launch.py \
  use_left_hand:=true use_right_hand:=false controller_manager:=/controller_manager
```

joint position controller와 broadcaster는 `active`, 나머지 command controller는 `inactive` 상태로
실행됩니다. spawner가 controller_manager를 기다리는 시간은 30 s입니다.

## 5. Verify

실행한 controller와 로봇 핸드의 상태를 확인합니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

출력에서 다음을 확인합니다.

- hardware component `left_hand_control`이 `active` 상태입니다.
- spawn한 broadcaster와 `left_joint_position_controller`가 `active` 상태입니다. `--inactive`로 spawn한
  command controller는 `inactive` 상태이고, 로봇 핸드마다 `active`인 command controller는 하나입니다.
- `hand_diagnostics` topic의 `lifecycle` 값이 `Running`, `homing_state` 값이 `NotRun`,
  `actuator_fault_name` 필드 16개가 모두 빈 문자열입니다. `lifecycle` 값의 뜻은
  [1.1 Lifecycle](06_hand_operation.md#11-lifecycle)에 있습니다.

결과가 다르면 기존 로봇 launch 터미널의 오류 메시지로 [Troubleshooting](12_troubleshooting.md)에서 원인을
찾으십시오.

부착 위치는 TF로 확인합니다. 출력의 translation과 rotation이 `<origin>`에 적은 값과 같아야 합니다.
확인한 뒤 `Ctrl-C`로 끝냅니다.

```bash
ros2 run tf2_ros tf2_echo my_arm_left_tool0 left_hand_base_link
```

`lifecycle` 값이 `Running`이면 hardware component가 동작 중입니다. `~/home` service로 homing을 마쳐
`homing_state` 값이 `Succeeded`가 되고 command controller가 `active` 상태이면 command를 적용합니다.
세 조건을 읽는 방법은 [1.2 When commands apply](06_hand_operation.md#12-when-commands-apply)에 있습니다.
hardware component와 controller 이름을 예제대로 두었다면 homing과 첫 command는
[4. Home](04_first_run.md#4-home)과 [5. Send a command](04_first_run.md#5-send-a-command)의 명령을 그대로
따라 확인하십시오. 정지와 종료 순서는 [5. Shutdown](06_hand_operation.md#5-shutdown)을 따릅니다.

로봇 핸드 없이 같은 구성을 확인하려면 매크로의 `use_mock` 인자를 `"true"`로 바꿉니다. mock에서 달라지는 점은
[6. Mock in your own launch](09_run_without_the_robot_hand.md#6-mock-in-your-own-launch)에 있습니다.

기존 로봇의 controller에서 command controller로 목표값을 넣으려면
[1. How a user controller connects](11_user_controllers.md#1-how-a-user-controller-connects)로 진행하십시오.

## 6. View the model

`description.launch.py`는 hardware 없이 로봇 핸드의 URDF만 RViz에 표시합니다. `use_mock:=true`로
`robot_description`을 만들고 `robot_state_publisher`, `joint_state_publisher_gui`, `rviz2`를 실행합니다.
사용자 로봇 전체가 아니라 [1. Description files](#1-description-files)의 최상위 xacro로 만든 모델을 표시합니다.

이 launch도 `/joint_states` topic과 TF를 발행하므로, 로봇 핸드나 mock을 실행한 launch가 있으면 먼저
종료하십시오.

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | 왼손을 표시합니다 |
| `use_right_hand` | `true` | 오른손을 표시합니다 |
| `use_gui` | `true` | `joint_state_publisher_gui`의 slider로 joint를 움직입니다 |

인자 없이 실행하면 양손을 표시합니다.

```bash
ros2 launch aidin_hand2_description description.launch.py
```

한 손만 보려면 반대쪽을 끕니다.

```bash
ros2 launch aidin_hand2_description description.launch.py use_right_hand:=false
```

launch를 실행한 터미널에서 `Ctrl-C`로 종료합니다.

## 7. URDF for other tools

`package://`를 해석하지 않는 도구에서 로봇 핸드를 여는 파일입니다. MuJoCo·PyBullet·pinocchio와
브라우저 뷰어가 여기에 해당합니다. ROS 2에서는 이 파일을 쓰지 않고 xacro 매크로로 모델을 만듭니다.
RViz와 MoveIt은 mesh를 `package://`나 `file://`로만 찾으므로, 이 파일을 그대로 쓰면 링크는 나타나도
mesh가 표시되지 않습니다.

| File | Contents |
|---|---|
| [urdf/aidin_hand2_left.urdf](../../aidin_hand2_description/urdf/aidin_hand2_left.urdf) | 왼손 하나. root 링크는 `left_hand_base_link` |
| [urdf/aidin_hand2_right.urdf](../../aidin_hand2_description/urdf/aidin_hand2_right.urdf) | 오른손 하나. root 링크는 `right_hand_base_link` |

mesh 경로는 파일 기준 상대 경로입니다. 다른 곳으로 옮길 때는 `urdf/`와 `meshes/`의 위치 관계를
유지하십시오.

> [!IMPORTANT]
> 각 finger의 `joint4`는 실제 로봇 핸드에서 four-bar로 같은 finger의 `joint3`에 딸려 움직이지만,
> URDF는 이 폐루프를 표현하지 못합니다. 이 파일에서 `joint4`는 독립 joint이므로 사용하는 도구에서
> 구속을 지정하십시오. MuJoCo는 `equality`로, `<mimic>`을 읽는 도구는 mimic으로 지정합니다.

> [!NOTE]
> visual mesh와 collision mesh는 파일 이름이 같고 디렉터리로만 구분됩니다. MuJoCo처럼 mesh 파일
> 이름에서 경로를 떼는 도구에서는 `compiler`의 `strippath` 값을 `false`로 지정해야 두 mesh를
> 구별합니다.

xacro를 고치면 이 파일도 다시 만듭니다. `aidin_hand2_description` package 디렉터리에서 실행합니다.

```bash
cd ~/your_ws/src/aidin-hand2-ros2/aidin_hand2_description
xacro xacro/aidin_hand2.urdf.xacro use_left_hand:=false > urdf/aidin_hand2_right.urdf
```

전개한 결과에서 `<ros2_control>` 블록과 `world` 링크·그 링크에 붙은 고정 joint `right_hand_base_joint`를
지우고, `package://aidin_hand2_description/`를 `../`로 바꾸고, `<robot>`의 `name` 값을 `aidin_hand2_right`로
고칩니다. 왼손은 `use_right_hand:=false`로 전개하고 이름을 `aidin_hand2_left`로 고칩니다.
