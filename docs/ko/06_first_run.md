[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 첫 실행

설치한 wrapper로 로봇 핸드 한 손을 처음 실행합니다. 호스트 설정을 확인하고 `aidin_hand2.launch.py`를 실행한 뒤 상태 확인,
homing, 첫 명령, 정지까지 진행합니다. 마치면 로봇 핸드가 명령대로 움직이고 정지하는 것을
확인한 상태가 됩니다. 먼저 [3. 실시간 kernel 설정](03_real_time_kernel_setup.md),
[4. CAN FD 설정](04_can_fd_setup.md), [5. 빌드와 설치](05_installation.md)를 마치십시오.

이 문서는 [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md)·[`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)·[`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)
package를 다룹니다. 예제는 왼손과 CAN interface `can0`을 사용하며, 오른손이면 명령어의 `left`와 `right`를 서로
바꾸어 실행합니다.

## 목차

&nbsp;&nbsp;[**1. 호스트 확인**](#1-호스트-확인)<br>
&nbsp;&nbsp;[**2. 실행**](#2-실행)<br>
&nbsp;&nbsp;[**3. 상태 확인**](#3-상태-확인)<br>
&nbsp;&nbsp;[**4. Homing**](#4-homing)<br>
&nbsp;&nbsp;[**5. 명령 보내기**](#5-명령-보내기)<br>
&nbsp;&nbsp;[**6. 정지**](#6-정지)

## 1. 호스트 확인

[3. 실시간 kernel 설정](03_real_time_kernel_setup.md)의 결과를 확인합니다.

```bash
cat /sys/kernel/realtime        # 1
ulimit -r                       # 99
ulimit -l                       # unlimited
```

[4. CAN FD 설정](04_can_fd_setup.md)의 결과를 확인합니다.

```bash
ip -details link show can0 | grep -E '<FD>|bitrate'   # <FD>가 있고 bitrate 두 줄이 나와야 합니다
candump -n 5 can0                                     # 0x2xx → 왼손, 0x1xx → 오른손
```

`candump`가 5개 프레임을 출력하고 ID가 `0x2xx`이면 `can0`에 왼손이 연결되어 있고 전원이 켜진
상태입니다. 프레임이 없으면 로봇 핸드의 전원이 켜져 있고 CAN cable이 연결되어 있는지 확인하십시오.

## 2. 실행

`aidin_hand2.launch.py`를 실행하면 로봇 핸드에 연결하고 actuator를 enable합니다. 기본 config
`hand_bringup.yaml`은 양손을 `can0`·`can1`에 `auto_home=true`로 실행하므로, 첫 실행에서는 왼손만
homing 없이 실행하도록 명령어에 인자를 줍니다.

로봇 핸드의 model은 로봇 핸드를 전달할 때 함께 알려 줍니다. 기본값은 `gen2`이므로 Gen2는 `left_hand_model` 인자
없이 실행합니다. Gen2B이면 아래 명령어에 `left_hand_model:=gen2b` 인자를 추가하십시오.

> [!WARNING]
> `aidin_hand2.launch.py`를 실행하면 actuator가 enable되어 토크가 걸립니다.
> `auto_home:=false`는 자동 homing만 끄는 설정입니다. `auto_home:=true`이면 AIDIN Hand Gen2가
> 곧바로 hard stop까지 움직입니다. 주변을 비운 뒤 실행하십시오.

`ros2 launch`는 한 터미널에서 계속 실행하고 나머지 명령어는 다른 터미널에서 실행합니다. 새 터미널을 열 때마다
ROS 2와 워크스페이스 환경을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

왼손만 `can0`에서 homing 없이 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

인자 전체는 [7.2.1 인자 목록](07_launch_and_configuration.md#21-인자-목록)에, 인자 파일과
우선순위는 [7.2.2.2 인자 파일](07_launch_and_configuration.md#222-인자-파일)에 있습니다.

## 3. 상태 확인

다른 터미널에서 확인합니다. hardware component와 controller의 뜻은 [용어](../../README.ko.md#용어)에
있습니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

출력에서 hardware component와 controller의 상태가 다음과 같은지 확인합니다.

- `active` 상태
  - hardware component `left_hand_control`
  - `joint_state_broadcaster`
  - `left_hand_state_broadcaster`
  - `left_diagnostics_broadcaster`
  - `left_controller_config_broadcaster`
  - `left_joint_position_controller`
- `inactive` 상태
  - `left_actuator_position_controller`
  - `left_actuator_effort_controller`
  - `left_joint_impedance_controller`

`hand_diagnostics` topic에서는 다음 값을 확인합니다.

| 필드 | 값 |
|---|---|
| `lifecycle` | `Running` |
| `homing_state` | `NotRun` |
| `actuator_fault_name` | 16개 모두 빈 문자열 |

`lifecycle` 값의 뜻은 [8.1 Lifecycle](08_hand_operation.md#1-lifecycle)에, `active` 상태의 뜻은
[용어](../../README.ko.md#용어)에 있습니다.

`control_cycles` 필드는 제어·통신 루프가 지금까지 실행한 cycle 수입니다. 다음 명령어로 값이 증가하는지
확인하고 `Ctrl-C`로 종료합니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field control_cycles
```

상태가 위 목록·표와 다르거나 `control_cycles` 값이 증가하지 않으면 `ros2 launch` 터미널의 오류 메시지로 [16. 문제 해결](16_troubleshooting.md)에서 원인을 찾으십시오.

## 4. Homing

homing은 각 finger를 hard stop까지 밀어, hard stop 위치를 원점(encoder count `0`)으로 설정하는 절차입니다.
`homing_state` 값이 `Succeeded`가 되기 전에는 wrapper가 명령을 전송하지 않습니다.

> [!WARNING]
> finger가 완전히 펴지지 못하게 막혀 있으면 SDK가 막힌 지점을 hard stop으로 인식해, 원점이 어긋난 채
> `homing_state` 값이 `Succeeded`가 됩니다. homing 전에 주변을 비우고 완료까지 접촉하지 마십시오.

`~/home` service를 호출합니다.

```bash
ros2 service call /left_hand_control/home std_srvs/srv/Trigger
```

응답은 다음과 같습니다.

```text
response:
std_srvs.srv.Trigger_Response(success=True, message='homing started, watch homing_state in diagnostics')
```

`~/home` service 응답의 `success` 값이 `True`이면 homing 시작 요청이 성공한 것이고, homing이 끝난 것은
아닙니다. `homing_state` 값을 계속 읽습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

homing 중에는 `InProgress`가 출력되고, `Succeeded`가 출력되면 완료입니다. `ros2 topic echo` 명령어는
`Ctrl-C`로 종료합니다. `Failed`가 출력되면 명령을 보내지 마십시오. 제한 시간과
실패했을 때의 조치는 [8.2.3 Home](08_hand_operation.md#23-home)에 있습니다.

## 5. 명령 보내기

> [!NOTE]
> SDK는 joint 목표를 finger별 동작 범위로 투영한 뒤 적용합니다. 범위 모델은 SDK 문서의
> [Joint 동작 범위](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/12_workspace_limits.md)에 있습니다.

[`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) 하나에 active joint 16개의 이름과 목표 각도[rad]를 모두 담아 전송합니다. 다음은
grasp 자세를 왼손에 보내는 예입니다.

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

왼손이 grasp 자세로 굽습니다. 적용된 명령은 `hand_state` topic의 `command_state` 필드로 확인합니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state --flow-style
```

Gen2에서는 다음과 같이 출력됩니다.

```text
controller_input_mode: 1
controller_input: [0.2, 0.35, 0.1, 0.25, 0.08, 0.45, 0.3, 0.04, 0.55, 0.4, -0.04, 0.65, 0.5, -0.08, 0.75, 0.6]
controller_output_type: 1
controller_output: [26807.0, 85281.0, 104262.0, 26122.0, 53624.0, 46021.0, 17926.0, 64675.0, 60874.0, 26471.0, 74746.0, 78547.0, 36058.0, 87557.0, 95153.0, 46702.0]
selected_source: 1
---
```

`controller_input_mode` 값 `1`은 joint position, `selected_source` 값 `1`은 command입니다.
`controller_input` 필드는 동작 범위 안으로 투영한 목표값이며, grasp 자세의 목표는 모두 동작 범위 안이라 보낸 값과 같습니다.
실제 joint 각도는 `joint_position` 필드에서 확인합니다. 필드의 뜻은 [10.3 Hand state](10_state.md#3-hand-state)에,
배열 순서는 [1.2.2 전체 joint](01_specification.md#22-전체-joint)에, 전송값에 적용되는
effort 상한은 [9.1 Controller](09_commands.md#1-controller)에 있습니다.

## 6. 정지

`~/stop` service로 actuator를 stop합니다. 응답이 `stopped`이면 `lifecycle` 값이 `Stopped`이고
actuator는 무토크입니다.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

응답의 `success` 필드가 `False`이면 `message` 필드의 오류 번호에 따라 다음 표대로 조치합니다.

| 오류 | 의미 | 조치 |
|---|---|---|
| `E204` | 제어를 시작하지 않은 상태(`Connected`) | - |
| `E403`·`E503` | stop 실패. actuator가 마지막 명령을 유지하고 있을 수 있음 | `~/stop` service를 다시 호출합니다. 다시 호출해도 실패하면 로봇 핸드의 전원을 차단합니다([16.3.3.3 stop 실패](16_troubleshooting.md#333-stop-실패)) |
| `E601` | fault 상태 | [8.4 Fault와 복구](08_hand_operation.md#4-fault와-복구)를 따릅니다 |

`ros2 launch`는 실행한 터미널에서 `Ctrl-C`로 종료합니다.

단독 실행은 여기까지입니다. 다음 문서에서 이어 갑니다.

- [7. Launch 파일과 설정](07_launch_and_configuration.md): launch 인자, 설정 파일, 양손 실행
- [8. 동작 상태 제어](08_hand_operation.md): run·stop, homing, 종료, fault와 복구
- [9. 제어 모드와 명령](09_commands.md): controller 고르기와 전환, controller별 명령과 설정
- [10. 상태 정보](10_state.md): topic, message 필드, tactile

기존 로봇에 로봇 핸드를 추가할 때는 [14. ros2_control 통합](14_ros2_control_integration.md)로 진행하십시오.
