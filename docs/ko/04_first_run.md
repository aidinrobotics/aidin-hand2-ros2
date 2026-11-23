[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# First run

설치한 wrapper로 로봇 핸드 한 손을 처음 실행합니다. host 설정을 확인하고 launch한 뒤 상태 확인,
homing, 첫 command, 정지까지 진행합니다. 마치면 로봇 핸드가 command대로 움직이고 정지하는 것을
확인한 상태가 됩니다.

먼저 [Real-time kernel setup](01_real_time_kernel_setup.md), [CAN-FD setup](02_can_fd_setup.md),
[Installation](03_installation.md)을 마치십시오.

예제는 왼손을 사용하며 로봇 핸드의 CAN interface는 `can0`입니다. 오른손이면 명령의 `left`와 `right`를
서로 바꾸어 실행합니다. launch는 한 터미널에서 계속 실행하고 나머지 명령은 다른 터미널에서 실행합니다.
새 터미널을 열 때마다 ROS 2와 workspace 환경을 적용합니다.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## Contents

&nbsp;&nbsp;[**1. Check the host**](#1-check-the-host)<br>
&nbsp;&nbsp;[**2. Launch**](#2-launch)<br>
&nbsp;&nbsp;[**3. Check the state**](#3-check-the-state)<br>
&nbsp;&nbsp;[**4. Home**](#4-home)<br>
&nbsp;&nbsp;[**5. Send a command**](#5-send-a-command)<br>
&nbsp;&nbsp;[**6. Stop**](#6-stop)

## 1. Check the host

[Real-time kernel setup](01_real_time_kernel_setup.md)의 결과를 확인합니다.

```bash
cat /sys/kernel/realtime        # 1
ulimit -r                       # 99
ulimit -l                       # unlimited
```

[CAN-FD setup](02_can_fd_setup.md)의 결과를 확인합니다.

```bash
ip -details link show can0 | grep -E '<FD>|bitrate'   # <FD>가 있고 bitrate 두 줄이 나와야 합니다
candump -n 5 can0                                     # 0x2xx → 왼손, 0x1xx → 오른손
```

`candump`가 5개 frame을 출력하고 ID가 `0x2xx`이면 `can0`에 왼손이 연결되어 있고 전원이 켜진
상태입니다. frame이 없으면 전원과 배선을 확인하십시오.

## 2. Launch

`aidin_hand2.launch.py`를 실행하면 로봇 핸드에 연결하고 actuator를 enable합니다. 기본 config
`hand_bringup.yaml`은 양손을 `can0`·`can1`에 `auto_home=true`로 실행하므로, 첫 실행에서는 왼손만
homing 없이 실행하도록 인자로 덮습니다.

로봇 핸드의 model은 로봇 핸드를 전달할 때 함께 알려 줍니다. 기본값은 `gen2`이므로 Gen2는 그대로
실행합니다. Gen2B이면 아래 명령에 `left_hand_model:=gen2b` 인자를 추가하십시오.

> [!WARNING]
> launch를 실행하면 actuator가 enable되어 토크가 걸립니다.
> `auto_home:=false`는 자동 homing만 끄는 설정입니다. `auto_home:=true`이면 AIDIN Hand Gen2가
> 곧바로 hard stop까지 움직입니다. 주변을 비운 뒤 실행하십시오.

왼손만 `can0`에서 homing 없이 실행합니다.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

인자 전체는 [2.1 Argument list](05_launch_and_configuration.md#21-argument-list)에, config 파일과
우선순위는 [2.2 Config file](05_launch_and_configuration.md#22-config-file)에 있습니다.

## 3. Check the state

다른 터미널에서 확인합니다. hardware component와 controller의 뜻은 [Terms](../../README.ko.md#terms)에
있습니다.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

출력에서 다음을 확인합니다.

- hardware component `left_hand_control`이 `active` 상태입니다.
- `joint_state_broadcaster`, `left_hand_state_broadcaster`, `left_diagnostics_broadcaster`,
  `left_controller_config_broadcaster`, `left_joint_position_controller`가 `active` 상태이고,
  `left_actuator_position_controller`, `left_actuator_effort_controller`,
  `left_joint_impedance_controller`가 `inactive` 상태입니다.
- `hand_diagnostics` topic의 `lifecycle` 값이 `Running`, `homing_state` 값이 `NotRun`,
  `actuator_fault_name` 필드 16개가 모두 빈 문자열입니다. `lifecycle` 값의 뜻과 controller·hardware
  component의 `active`와의 차이는 [1.1 Lifecycle](06_hand_operation.md#11-lifecycle)에 있습니다.

`control_cycles` 값은 제어·통신 루프의 누적 cycle이므로 두 번 읽으면 증가해야 합니다.

결과가 다르면 launch 터미널의 오류 메시지로 [Troubleshooting](12_troubleshooting.md)에서 원인을 찾으십시오.

## 4. Home

homing은 각 finger를 hard stop까지 밀어 그 위치를 원점(encoder count `0`)으로 정하는 절차입니다.
`homing_state` 값이 `Succeeded`가 되기 전에는 wrapper가 command를 전송하지 않습니다.

> [!WARNING]
> finger가 완전히 펴지지 못하게 막혀 있으면 막힌 지점이 hard stop으로 인식되어 원점이 어긋난 채
> 성공으로 보고됩니다. homing 전에 주변을 비우고 완료까지 접촉하지 마십시오.

`~/home` service를 호출합니다.

```bash
ros2 service call /left_hand_control/home std_srvs/srv/Trigger
```

응답은 다음과 같습니다.

```text
response:
std_srvs.srv.Trigger_Response(success=True, message='homing started, watch homing_state in diagnostics')
```

이 응답은 시작 접수이고 완료가 아닙니다. `homing_state` 값을 계속 읽습니다.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

`Succeeded`가 출력되면 완료입니다. 관측 중에는 `InProgress`를 볼 수 있습니다. 이 echo 명령을 실행한
터미널에서 `Ctrl-C`로 관측을 끝냅니다. `Failed`가 출력되면 command를 보내지 마십시오. 제한 시간과
실패 처리는 [4. Homing](06_hand_operation.md#4-homing)에 있습니다.

## 5. Send a command

> [!IMPORTANT]
> SDK는 joint 목표를 finger별 도달 범위로 투영한 뒤 적용합니다. self-collision, 주변 물체, 속도는
> 검사하지 않으므로 충돌·속도·힘 제한은 상위 application이 따로 걸어야 합니다. 범위 모델은 SDK
> 문서의 [Workspace limits](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/14_workspace_limits.md)에
> 있습니다.

`sensor_msgs/JointState` 하나에 active joint 16개의 이름과 목표 각도[rad]를 모두 담아 전송합니다. 다음은
SDK 예제 `09_joint_position.cpp`의 grasp 자세를 왼손에 보내는 예입니다.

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

왼손이 grasp 자세로 굽습니다. 적용된 command는 `hand_state` topic의 `command_state` 필드로 확인합니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field command_state
```

`controller_input_mode` 필드가 `1`(joint position), `selected_source` 필드가 `1`(controller)이고
`controller_input` 필드에 도달 범위 보정 후의 목표값이 있습니다.
실제 joint 각도는 `joint_position` 필드에서 확인합니다. 필드의 뜻은 [3. Hand state](08_state.md#3-hand-state)에,
배열 순서는 [4. Joint and actuator order](08_state.md#4-joint-and-actuator-order)에, 전송값에 적용되는
effort 상한은 [8.1 Max effort](07_commands.md#81-max-effort)에 있습니다.

## 6. Stop

`~/stop` service로 actuator를 quick stop합니다. 응답이 `stopped`이면 `lifecycle` 값이 `Stopped`이고
actuator는 무토크입니다.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

응답의 `success`가 `False`이면 quick stop이 확인되지 않은 것이므로 로봇 핸드의 전원을 차단하십시오.

launch 터미널에서 `Ctrl-C`로 종료합니다. 종료 순서는 [5. Shutdown](06_hand_operation.md#5-shutdown)에,
정지로 쓰지 말아야 할 방법은 [3. Run and stop](06_hand_operation.md#3-run-and-stop)에 있습니다.

단독 실행은 여기까지입니다. 다음 문서에서 이어 갑니다.

- [Launch and configuration](05_launch_and_configuration.md) — launch 인자, 설정 파일, 양손 실행
- [Hand operation](06_hand_operation.md) — run·stop, homing, 종료, fault와 복구
- [Commands](07_commands.md) — controller 고르기와 전환, controller별 command와 설정
- [State](08_state.md) — topic, message 필드, joint·actuator 순서, tactile

기존 로봇에 로봇 핸드를 추가할 때는 [Add to your robot](10_add_to_your_robot.md)으로 진행하십시오.
