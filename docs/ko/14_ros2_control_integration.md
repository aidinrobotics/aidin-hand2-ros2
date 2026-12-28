[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/14_ros2_control_integration.md) | 한국어

# ros2_control 통합

ros2_control로 실행하는 로봇에 로봇 핸드를 추가합니다. 로봇의 URDF에 매크로를, `ros2_control_node`를 실행하는 launch
파일에 controller launch 파일의 include를 추가하면 로봇의 controller_manager가 로봇 핸드까지 구동합니다. 먼저
[6. 첫 실행](06_first_run.md)으로 로봇 핸드의 단독 동작을 확인하십시오.

이 문서는 [`aidin_hand2_description`](../../aidin_hand2_description/README.ko.md)·[`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)
package를 다룹니다. 예제는 로봇의 링크 `my_arm_left_tool0`에 왼손을 붙이고 CAN interface `can0`으로 연결하며,
`{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. URDF에 매크로 추가**](#1-urdf에-매크로-추가)<br>
&nbsp;&nbsp;[**2. Launch 파일에 include 추가**](#2-launch-파일에-include-추가)<br>
&nbsp;&nbsp;[**3. 실행**](#3-실행)<br>
&nbsp;&nbsp;[**4. 매크로 인자**](#4-매크로-인자)

## 1. URDF에 매크로 추가

로봇 핸드는 `aidin_hand2_description` package의 xacro 매크로 두 개로 추가합니다. 하나는 모델, 하나는 제어 설정입니다.

| 용도 | 매크로 이름 | 정의 파일 |
|---|---|---|
| 왼손 모델 | `aidin_hand2_left` | [xacro/aidin_hand2_left.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_left.urdf.xacro) |
| 오른손 모델 | `aidin_hand2_right` | [xacro/aidin_hand2_right.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_right.urdf.xacro) |
| 제어 설정(좌우 공통) | `aidin_hand2_ros2_control` | [ros2_control/aidin_hand2.ros2_control.xacro](../../aidin_hand2_description/ros2_control/aidin_hand2.ros2_control.xacro) |

로봇의 URDF에서 `<robot>` 요소 안에 다음을 추가합니다. `<robot>` 요소에 `xmlns:xacro`가 없으면 함께 추가합니다.

```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_left.urdf.xacro"/>
  <xacro:include filename="$(find aidin_hand2_description)/ros2_control/aidin_hand2.ros2_control.xacro"/>

  <!-- 왼손 모델 -->
  <xacro:aidin_hand2_left prefix="left_" parent="my_arm_left_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_left>

  <!-- 왼손 제어 설정 -->
  <xacro:aidin_hand2_ros2_control
    name="left_hand_control" prefix="left_" hand_side="left" can_interface="can0"
    hand_model="gen2" auto_home="false"/>
```

예제에서 다음 값을 사용자의 로봇에 맞게 바꿉니다.

- `parent` 인자: 로봇 핸드를 붙일 링크 이름
- `<origin>`: `parent` 링크 기준의 부착 위치 `xyz` [m]와 회전 `rpy` [rad]
- `can_interface` 인자: 로봇 핸드가 연결된 CAN interface 이름
- `hand_model` 인자: `gen2b`는 로봇 핸드를 납품할 때 따로 안내하며, 그 외에는 `gen2`

`prefix` 인자는 모델 매크로와 제어 설정 매크로에 같은 값을 줍니다. 다른 인자는 [14.4 매크로 인자](#4-매크로-인자)에
있습니다.

> [!WARNING]
> `auto_home` 인자를 생략하면 `true`가 되어 실행 직후 로봇 핸드가 hard stop까지 움직입니다. 처음에는 예제처럼
> `"false"`로 두고, 주변을 확인한 뒤 homing을 시작하십시오.

양손을 붙이려면 오른손 모델 파일의 include와 두 매크로 호출을 같은 방식으로 추가합니다. 제어 설정 파일은 한 번만
include합니다.

```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_right.urdf.xacro"/>

  <xacro:aidin_hand2_right prefix="right_" parent="my_arm_right_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_right>

  <xacro:aidin_hand2_ros2_control
    name="right_hand_control" prefix="right_" hand_side="right" can_interface="can1"
    hand_model="gen2" auto_home="false"/>
```

## 2. Launch 파일에 include 추가

`ros2_control_node`를 실행하는 launch 파일에서
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py)를 include하고,
반환된 `hand_controllers`를 launch description에 추가합니다. 로봇의 controller 설정 YAML에는 로봇 핸드의
controller를 선언하지 않습니다.

```python
import os

from ament_index_python.packages import get_package_share_directory
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource

hand_controllers = IncludeLaunchDescription(
    PythonLaunchDescriptionSource(os.path.join(
        get_package_share_directory("aidin_hand2_bringup"),
        "launch", "aidin_hand2_controllers.launch.py")),
    launch_arguments={"use_left_hand": "true", "use_right_hand": "false"}.items(),
)
```

| 인자 | 기본값 | 설명 |
|---|---|---|
| `use_left_hand` | `true` | 왼손 controller를 spawn합니다 |
| `use_right_hand` | `true` | 오른손 controller를 spawn합니다 |
| `controller_manager` | `/controller_manager` | 대상 controller_manager node 이름 |
| `controllers_file` | 배포된 [`controllers.yaml`](../../aidin_hand2_bringup/config/controllers.yaml) | controller별 `type`·`hand_side`·`hand_model`·`update_rate`를 지정한 YAML. Gen2B이면 파일을 복사해 `hand_model` 값을 `"gen2b"`로 바꾼 뒤 지정합니다 |

- `joint_state_broadcaster`는 spawn하지 않습니다. 로봇의 `joint_state_broadcaster`가 로봇 핸드의 joint도 발행합니다.
- SDK는 로봇 핸드를 500 Hz로 제어합니다. controller_manager의 `update_rate` parameter가 500 Hz보다 낮으면 명령이
  계단 입력으로 전달됩니다.
- URDF를 설치 경로에서 읽는다면 URDF가 든 package를 다시 빌드합니다.

effort 상한, controller 설정, workspace clamp의 초깃값을 정하려면 로봇의 controller 설정 YAML에 hardware component
이름의 블록을 추가합니다. 다음은 기본값을 적은 예이며, 각 값은 [7.3.1 설정 목록](07_launch_and_configuration.md#31-설정-목록)에
있습니다.

```yaml
left_hand_control:                      # 매크로의 name 값
  ros__parameters:
    max_effort: [1000.0]
    joint_position:
      filter_enabled: true
      cutoff_freq: 10.0
      deadband: 0.000873
    joint_impedance:
      stiffness: [0.8]
      filter_enabled: true
      cutoff_freq: 10.0
    workspace_clamp: nearest
```

## 3. 실행

> [!WARNING]
> launch 파일을 실행하면 actuator가 enable되어 토크가 걸립니다. 주변을 비운 뒤 실행하십시오.

로봇의 launch 파일을 실행한 뒤, 다른 터미널에서 로봇 핸드의 controller를 확인합니다.

```bash
ros2 control list_controllers
```

`left_joint_position_controller`와 broadcaster 3개는 `active`, 나머지 command controller 3개는 `inactive` 상태입니다.
각 controller의 역할은 [9.1 Controller](09_commands.md#1-controller)에, broadcaster가 발행하는 topic은
[10.1 Topic](10_state.md#1-topic)에 있습니다. controller 상태가 위와 다르면 launch 파일을 실행한 터미널의 오류 메시지를
확인하십시오. error code가 붙은 메시지는 [16. 오류 메시지와 조치](16_error_messages.md)에서, error code가 없는
메시지는 [17. 문제 해결](17_troubleshooting.md)에서 원인을 찾습니다.

다음 단계는 다음과 같습니다.

- homing과 첫 명령: [6.4 Homing](06_first_run.md#4-homing)과 [6.5 명령 발행](06_first_run.md#5-명령-발행)의
  명령어를 사용합니다. 명령은 homing을 마친 뒤 적용됩니다.
- 정지: [8.2.2 Stop](08_hand_operation.md#22-stop)
- user controller에서 명령 쓰기: [15. User controller 작성](15_user_controllers.md)

## 4. 매크로 인자

다음은 `aidin_hand2_ros2_control` 매크로의 인자를 모두 적은 호출입니다. 필수 인자를 뺀 나머지는 기본값입니다.
바꾼 값은 launch 파일을 다시 실행하면 적용됩니다.

```xml
  <xacro:aidin_hand2_ros2_control
    name="left_hand_control"
    prefix="left_"
    hand_side="left"
    can_interface="can0"
    hand_model="gen2"
    auto_home="true"
    rt_cpu_affinity="-1"
    disabled_actuators=""
    connection_mode="tactile_included"
    actuator_safety_policy="safe"
    tactile_safety_policy="loose_safe"
    use_mock="false"/>
```

| 인자 | 기본값 | 설명 |
|---|---|---|
| `name` | 필수 | hardware component 이름. 손마다 달라야 합니다. 다른 문서의 명령어는 `{side}_hand_control`을 사용합니다 |
| `prefix` | 필수 | joint·actuator·interface 이름 접두어. `hand_side` 값에 `_`를 붙인 `left_` 또는 `right_` |
| `hand_side` | 필수 | `left` 또는 `right` |
| `can_interface` | 필수 | 로봇 핸드가 연결된 CAN interface |
| `hand_model` | `gen2` | `gen2` 또는 `gen2b` |
| `auto_home` | `true` | homing을 마치지 않은 상태에서 실행하거나 `~/run` service를 호출하면 homing을 시작합니다. [8.2.3 Home](08_hand_operation.md#23-home) |
| `rt_cpu_affinity` | `-1` | 제어·통신 루프의 CPU affinity. `-1`이면 지정하지 않습니다 |
| `disabled_actuators` | `""` | 사용하지 않을 [actuator 인덱스](01_specification.md#23-액추에이터). `7,8,9`처럼 공백 없이 쉼표로 구분합니다 |
| `connection_mode` | `tactile_included` | SDK가 사용하는 CAN 프레임. `tactile_included`·`tactile_excluded`·`tactile_only` 중 하나. [7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록) |
| `actuator_safety_policy` | `safe` | actuator 오류에 적용하는 안전 정책. `loose_safe`·`safe`·`strict_safe` 중 하나. [8.4 안전 정책](08_hand_operation.md#4-안전-정책) |
| `tactile_safety_policy` | `loose_safe` | tactile 프레임 끊김에 적용하는 안전 정책. `loose_safe`·`safe`·`strict_safe` 중 하나. [8.4 안전 정책](08_hand_operation.md#4-안전-정책) |
| `use_mock` | `false` | 로봇 핸드 대신 mock hardware component를 사용합니다. 제공하는 것은 [12.1 제공하는 것](12_run_without_the_robot_hand.md#1-제공하는-것)에 있습니다 |
