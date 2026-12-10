[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/06_first_run.md)

# First run

This document runs one robot hand with the installed wrapper for the first time. You check the host settings, run `aidin_hand2.launch.py`,
and then check the state, home the robot hand, send the first command and stop it. When you finish, you have confirmed that the robot hand moves as
commanded and stops. First finish [3. Real-time setup](03_real_time_kernel_setup.md),
[4. CAN FD setup](04_can_fd_setup.md) and [5. Build and installation](05_installation.md).

This document covers the packages [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md), [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md) and [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md).
The examples use the left hand and the CAN interface `can0`. For the right hand, swap `left` and `right` in the commands.

## Contents

&nbsp;&nbsp;[**1. Check the host**](#1-check-the-host)<br>
&nbsp;&nbsp;[**2. Run**](#2-run)<br>
&nbsp;&nbsp;[**3. Check the state**](#3-check-the-state)<br>
&nbsp;&nbsp;[**4. Homing**](#4-homing)<br>
&nbsp;&nbsp;[**5. Publish a command**](#5-publish-a-command)<br>
&nbsp;&nbsp;[**6. Stop**](#6-stop)

## 1. Check the host

Check the result of [3. Real-time setup](03_real_time_kernel_setup.md).

```bash
cat /sys/kernel/realtime        # 1
ulimit -r                       # 99
ulimit -l                       # unlimited
```

Check the result of [4. CAN FD setup](04_can_fd_setup.md).

```bash
ip -details link show can0 | grep -E '<FD>|bitrate'   # <FD> and two bitrate rows must appear
candump -n 5 can0                                     # 0x2xx → left hand, 0x1xx → right hand
```

If `candump` prints 5 frames and the IDs are `0x2xx`, the left hand is connected to `can0` and powered on.
If no frame appears, check that the robot hand is powered on and the CAN cable is connected.

## 2. Run

`aidin_hand2.launch.py` connects to the robot hand and enables the actuators. The default config
`hand_bringup.yaml` runs both hands on `can0` and `can1` with `auto_home=true`, so for the first run you give arguments in the command to run only the left hand
without homing.

`gen2b` is announced separately when the robot hand is delivered. Use `gen2` otherwise. The default is `gen2`, so for `gen2` you run without the
`left_hand_model` argument. If you were told `gen2b`, add the argument `left_hand_model:=gen2b` to the command below.

> [!WARNING]
> When you run `aidin_hand2.launch.py`, the actuators are enabled and apply torque.
> `auto_home:=false` only turns off automatic homing. With `auto_home:=true`, the AIDIN Hand Gen2
> moves to the hard stop immediately. Clear the surroundings before you run it. If the robot hand moves unexpectedly, cut the power of the
> robot hand first.

Keep `ros2 launch` running in one terminal and run the other commands in another terminal. Every time you open a new terminal,
apply the ROS 2 and workspace environments.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

Run only the left hand on `can0` without homing.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

All arguments are in [7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list), and the argument file and
its priority are in [7.2.2.2 Argument file](07_launch_and_configuration.md#222-argument-file).

## 3. Check the state

Check in another terminal. The meanings of hardware component and controller are in the
[ros2_control documentation](https://control.ros.org/humble/doc/getting_started/getting_started.html).

```bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

Check that the hardware component and the controllers are in the following states in the output.

- `active` state
  - hardware component `left_hand_control`
  - `joint_state_broadcaster`
  - `left_hand_state_broadcaster`
  - `left_diagnostics_broadcaster`
  - `left_controller_config_broadcaster`
  - `left_joint_position_controller`
- `inactive` state
  - `left_actuator_position_controller`
  - `left_actuator_effort_controller`
  - `left_joint_impedance_controller`

On the `hand_diagnostics` topic, check the following values. The names of the numeric values are in the constants of the
[`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) message.

| Field | Value |
|---|---|
| `alert` | `0` (`ALERT_NONE`) |
| `lifecycle` | `2` (`LIFECYCLE_RUNNING`) |
| `homing_state` | `0` (`HOMING_NOT_RUN`) |
| `issue` of `actuator_health` | `0` (`ISSUE_NONE`) for all 16 |

The meaning of the `lifecycle` values and the difference from the `active` state that `ros2 control` shows are in
[8.1 Lifecycle](08_hand_operation.md#1-lifecycle).

The `loop_health.cycles` field is the number of cycles the control and communication loop has run so far. Check that the value increases with the following command,
and quit with `Ctrl-C`.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field loop_health.cycles
```

If the state differs from the list and table above, or the `loop_health.cycles` value does not increase, check the error messages in the `ros2 launch` terminal.
Find the cause of a message with an error code such as `[E401]` in [16. Error messages and actions](16_error_messages.md),
and the cause of a message without an error code in [17. Troubleshooting](17_troubleshooting.md).

## 4. Homing

Homing pushes each finger to its hard stop and sets the hard stop position as the origin.
The wrapper sends no command until the `homing_state` value becomes `Succeeded`.

> [!WARNING]
> If a finger is blocked and cannot extend fully, the SDK recognizes the blocked point as the hard stop, and the `homing_state` value
> becomes `Succeeded` with a shifted origin. Clear the surroundings before homing and do not touch the robot hand until it finishes.

Call the `~/home` action. The command prints the progress until homing ends, prints the result, and exits.

```bash
ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
```

While homing runs, the `homing_state` value `2` (`HOMING_IN_PROGRESS`) is printed in the feedback. If the last line is
`Goal finished with status: SUCCEEDED`, homing has finished. If the last line is
`Goal finished with status: ABORTED`, do not publish a command. The `message` and `error_code` fields of the result give the reason for the failure,
and the action to take on a failure is in [8.2.3 Home](08_hand_operation.md#23-home).

## 5. Publish a command

> [!NOTE]
> The SDK projects the joint target into the workspace limit of each finger and then applies it. The limit model is in the SDK document
> [Joint workspace limits](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/12_workspace_limits.md).

Publish the names and the target angles [rad] of all 16 active joints in one
[`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message. The following example
publishes a grasp pose to the left hand.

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

The left hand closes into the grasp pose. Check the command that controlled the robot hand in the `commanded` field of the `hand_state` topic.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field commanded --flow-style
```

On Gen2, when the hand reaches the grasp pose, the output is as follows.

```text
command_mode: 1
target: [0.2, 0.35, 0.1, 0.25, 0.08, 0.45, 0.3, 0.04, 0.55, 0.4, -0.04, 0.65, 0.5, -0.08, 0.75, 0.6]
setpoint_mode: 1
setpoint: [26807.0, 85281.0, 104262.0, 26122.0, 53624.0, 46021.0, 17926.0, 64675.0, 60874.0, 26471.0, 74746.0, 78547.0, 36058.0, 87557.0, 95153.0, 46702.0]
source: 1
---
```

The `command_mode` value `1` is joint position, the `setpoint_mode` value `1` is the actuator position [encoder count], and the `source` value `1` is
the received command. The `target` field is the target projected into the workspace limit. All targets of the grasp pose are inside the workspace limit,
so they equal the published values. Check the actual joint angles in the `joints.position_rad` field. The meaning of the fields is in
[10.3 Hand state](10_state.md#3-hand-state), the array order is in [1.2.1 All joints](01_specification.md#21-all-joints),
and the effort limit applied to the sent values is in [9.1 Controller](09_commands.md#1-controller).

## 6. Stop

Stop the actuators with the `~/stop` service. If the `message` value of the response is `stopped`, the `lifecycle` value is `Connected` and
the actuator torque is off.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

If the `success` field of the response is `False`, act according to the error code in the `message` field as in the following table.

| Error code | Meaning | Action |
|---|---|---|
| `E402`, `E505` | The stop failed. The `lifecycle` value becomes `Faulted`, and the actuators may still hold the last command | Cut the power of the robot hand ([16.5 E4xx Communication](16_error_messages.md#5-e4xx-communication)) |
| Any other code | The call was made in `Faulted` | Follow [8.5 Faulted and recovery](08_hand_operation.md#5-faulted-and-recovery) |

Quit `ros2 launch` with `Ctrl-C` in the terminal where you ran it.

The standalone run ends here. Continue in the following documents.

- [7. Launch files and configuration](07_launch_and_configuration.md): launch arguments, configuration files, running both hands
- [8. Operating state control](08_hand_operation.md): run and stop, homing, shutdown, faults and recovery
- [9. Control modes and commands](09_commands.md): selecting and switching controllers, commands and settings of each controller
- [10. State information](10_state.md): topics, message fields, tactile

To add the robot hand to an existing robot, go to [14. ros2_control integration](14_ros2_control_integration.md).
