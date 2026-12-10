[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/09_commands.md)

# Control modes and commands

This document explains how to publish targets to a robot hand that has finished homing. You select and switch to the controller that matches the control mode,
publish commands, and adjust the settings of each controller and the effort limit. First finish [6. First run](06_first_run.md).

This document covers the packages [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md), [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md) and [`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.md).
The examples use the left hand and the default node names, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. Controller**](#1-controller)<br>
&nbsp;&nbsp;[**2. Switch controllers**](#2-switch-controllers)<br>
&nbsp;&nbsp;[**3. Command message**](#3-command-message)<br>
&nbsp;&nbsp;[**4. Joint position**](#4-joint-position)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Switch](#41-switch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Publish a command](#42-publish-a-command)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Settings](#43-settings)<br>
&nbsp;&nbsp;[**5. Joint impedance**](#5-joint-impedance)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Switch](#51-switch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 Publish a command](#52-publish-a-command)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 Settings](#53-settings)<br>
&nbsp;&nbsp;[**6. Actuator position**](#6-actuator-position)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 Switch](#61-switch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 Publish a command](#62-publish-a-command)<br>
&nbsp;&nbsp;[**7. Actuator effort**](#7-actuator-effort)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[7.1 Switch](#71-switch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[7.2 Publish a command](#72-publish-a-command)<br>
&nbsp;&nbsp;[**8. Slider command**](#8-slider-command)

> [!IMPORTANT]
> The examples in this document assume the left hand is running with the following command and has finished homing. Keep `ros2 launch` running in this terminal, and run the
> other commands in another terminal with the ROS 2 and workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```
>
> You must home again every time you run. Homing moves the fingers to the hard stop, so clear the surroundings,
> call the `~/home` action, and check that the last line is `Goal finished with status: SUCCEEDED` ([8.2.3 Home](08_hand_operation.md#23-home)).
>
> ```bash
> ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
> ```

## 1. Controller

Only one command controller can be active for each robot hand. `aidin_hand2.launch.py` loads all 4 command controllers and activates only
`{side}_joint_position_controller`.

| Controller | Input | Purpose |
|---|---|---|
| [`{side}_joint_position_controller`](#4-joint-position) | Target angles of the 16 active joints [rad] | Sets the pose by joint angles |
| [`{side}_joint_impedance_controller`](#5-joint-impedance) | Target angles of the 16 active joints [rad] | Follows the joint angle target softly. Use it to let the fingers yield to external force or to adjust the grip force |
| [`{side}_actuator_position_controller`](#6-actuator-position) | Target positions of the 16 actuators [encoder count] | Sets the actuator positions directly |
| [`{side}_actuator_effort_controller`](#7-actuator-effort) | Target efforts of the 16 actuators [0.1% of the rated current (400 mA)] | Sets the actuator efforts directly. The sign is the direction |

The actuator effort of every command controller is limited by the value of the `max_effort` parameter. The format and the default are in
[7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list), and you check the value applied in the SDK in
[10.4 Applied settings](10_state.md#4-applied-settings). The following example sets the same value for all actuators.

```bash
ros2 param set /left_hand_control max_effort "[800.0]"
```

## 2. Switch controllers

To change the control mode, deactivate the command controller that is `active` now and activate another command controller.
Request both with one `switch_controllers` command. The following example switches from joint position to joint impedance.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

With `--strict`, the command changes nothing if either of the 2 operations fails. If `left_joint_impedance_controller` is `active` in
`ros2 control list_controllers`, the switch is done. The commands for each controller are in the first section of chapters 4 to 7.

- A controller you switched to keeps the pose of the moment you switched until it receives its first command. The actuator effort controller is the exception
  ([9.7.1 Switch](#71-switch)).
- If you deactivate all command controllers, the actuators stay enabled and receive effort `0`. To end control, call the
  `~/stop` service ([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 3. Command message

Publish a [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message to the `~/cmd` topic of the active command controller. `~` is the controller
name, so the input topic of the left joint position controller is `/left_joint_position_controller/cmd`.
The field and the names that are read differ for each controller.

| Topic | Field read | Names | Unit |
|---|---|---|---|
| `/{side}_joint_position_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_joint_impedance_controller/cmd` | `position` | `{side}_thumb_joint0` … `{side}_baby_joint3` | rad |
| `/{side}_actuator_position_controller/cmd` | `position` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | encoder count, within the `int32` range |
| `/{side}_actuator_effort_controller/cmd` | `effort` | `{side}_thumb_actuator0` … `{side}_baby_actuator3` | 0.1% of the rated current (400 mA). The sign is the direction and `1000` is 400 mA |

The 16 names and the array order are in [1.2 Joints and actuators](01_specification.md#2-joints-and-actuators).
The command controller subscribes to the `~/cmd` topic with the default QoS of the RMW.

The command controller matches the `name` field against the names in the table above, and the order of the `name` field is free.
It ignores names that the controller does not use, such as the names of the other hand or the passive `joint4`. If you leave `name` empty, it takes the 16 values in array order. If `name` and the values differ in
length or a name repeats, the command controller logs a warning and drops the message.

You can publish only the names and values of the joints or actuators you want to change. A joint or actuator that is missing from the message or has the value NaN
keeps its current command value. If there is no value to keep, the whole message is not applied, so include all 16 names in the first message in the following cases.

- Right after you switch to the actuator effort controller
- Right after you resume control with the `~/run` service or finish homing again. The actuator position controller can still be given only some names
  at this point

When you run with the mock hardware component, include all 16 names in the first message
([12.4 Publish a command](12_run_without_the_robot_hand.md#4-publish-a-command)).

A command is applied when all 3 of the following conditions hold.

| State | Required value | Where to check |
|---|---|---|
| The command controller that receives the command | `active` | `ros2 control list_controllers` |
| `lifecycle` field | `2` (`Running`) | `hand_diagnostics` topic |
| `homing_state` field | `1` (`Succeeded`) | `hand_diagnostics` topic |

Check the three states with the following commands. Check the state of the command controller in the output of the first command, and the
`lifecycle` and `homing_state` values in the output of the second command.

```bash
ros2 control list_controllers
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

The wrapper drops a received command when the 3 conditions do not hold. Check the conditions before you publish.

When you run with the mock hardware component, you can publish to the same topic without homing ([12. Mock hardware](12_run_without_the_robot_hand.md)).

If the command controller does not apply a command although the conditions hold, the `ros2 launch` terminal shows one of the following warnings. In the text,
`JointPosition` changes to `JointImpedance`, `ActuatorPosition` or `ActuatorEffort` depending on the controller, and the text of the user controller
skeletons carries `upper`, as in `JointPosition upper command dropped`.

| Text | Cause | Action |
|---|---|---|
| `command skipped: some axes have never been commanded` | An axis that is missing from the message or is NaN has no previous command to keep | Include all 16 names with finite values in the first message |
| `JointPosition reference ignored: it has an Inf value` | An Inf value is replaced by the previous command value like a NaN value | Publish finite values |
| `JointPosition command dropped: name and position differ in length, or a name repeats` | The length of `name` and the value array differ, the same name appears twice, or `name` is empty and the number of values is not 16, so the whole message is dropped | Publish in the format of the table above. The actuator effort controller reads `effort` instead of `position` |
| `[left_hand_control]: [E112] cannot set command: target contains NaN/Inf or a value out of range` | The SDK rejects the command although the values are finite. An actuator position command outside the `int32` range is one such case | Publish command values within the `int32` range. If the rejection continues, this warning appears once every 10 s and the `rejected_command_count` field of the `hand_diagnostics` topic grows ([16.2 E1xx Arguments and settings](16_error_messages.md#2-e1xx-arguments-and-settings)) |

You do not need to keep publishing to hold the same command.

> [!IMPORTANT]
> The robot hand keeps the last command even if the publisher disconnects. To stop it, call the `~/stop` service
> ([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 4. Joint position

Sets the pose by the target angles of the 16 active joints. The joint target is projected into the
[workspace limit](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/12_workspace_limits.md) of each finger.
The movement speed is not limited, so to limit the speed, make targets over time in the upper-level application and publish them.

### 4.1 Switch

When you run with `aidin_hand2.launch.py`, the joint position controller is already `active`, so you do not need to switch. Switch when you come back from another controller. The following example comes back from
the joint impedance controller.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_impedance_controller \
  --activate left_joint_position_controller
```

### 4.2 Publish a command

The following example publishes a grasp pose.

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

You can also publish only the names and values of the joints you change ([9.3 Command message](#3-command-message)). The following example changes only joint2 of the index finger to 0.90 rad.

```bash
ros2 topic pub --once \
  /left_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_index_joint2], position: [0.90]}"
```

Check the current angles in the `joints.position_rad` field of the `hand_state` topic. The `joints.position_rad` field has 21 entries including the passive
`joint4`, so its order differs from the command ([1.2.1 All joints](01_specification.md#21-all-joints)).

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad
```

### 4.3 Settings

Change the filter and the deadband of the command with the `joint_position.*` parameters. The format and the defaults are in
[7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list).

```bash
ros2 param set /left_hand_control joint_position.filter_enabled false
ros2 param set /left_hand_control joint_position.cutoff_freq 5.0
ros2 param set /left_hand_control joint_position.deadband 0.001
```

## 5. Joint impedance

Follows the joint angle target softly. Use it to let the fingers yield to external force or to adjust the grip force. The joint target is
projected into the workspace limit of each finger, and the actuator effort does not exceed the `max_effort` value ([9.1 Controller](#1-controller)).

### 5.1 Switch

Switch from the joint position controller.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

Check in `ros2 control list_controllers` that `left_joint_impedance_controller` is `active`.

### 5.2 Publish a command

The following example publishes the same pose as [9.4.2 Publish a command](#42-publish-a-command).

```bash
ros2 topic pub --once \
  /left_joint_impedance_controller/cmd \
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

Check the current angles in the `joints.position_rad` field of the `hand_state` topic.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad
```

### 5.3 Settings

Change the stiffness and the filter of the command with the `joint_impedance.*` parameters. The format and the defaults are in
[7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list).

```bash
ros2 param set /left_hand_control joint_impedance.stiffness "[0.5]"
ros2 param set /left_hand_control joint_impedance.filter_enabled false
ros2 param set /left_hand_control joint_impedance.cutoff_freq 5.0
```

The following example lowers only joint3 of every finger to `0.5`. The array follows the [active joint order](01_specification.md#22-active-joints).

```bash
ros2 param set /left_hand_control joint_impedance.stiffness \
  "[0.8, 0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5,
    0.8, 0.8, 0.5]"
```

## 6. Actuator position

Sets the actuator positions directly in encoder counts. `0` is the hard stop position, and the value right after homing is near `1000`.
If a target is outside the `int32` range, the SDK rejects the command and the `rejected_command_count` field of the `hand_diagnostics` topic
grows.

> [!IMPORTANT]
> An actuator position command is not projected into the workspace limit. Start with targets near the current values you read from the
> `actuators.position_count` field of the `hand_state` topic.

### 6.1 Switch

Switch from the joint position controller.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_position_controller
```

Check in `ros2 control list_controllers` that `left_actuator_position_controller` is `active`.

### 6.2 Publish a command

Read the current values. The array has the same [actuator order](01_specification.md#23-actuators) as the command.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.position_count
```

Publish targets by changing the values you read a little at a time, and you can publish only the actuators you change. The following example publishes the actuator2 of the index finger at a position
`8192` counts larger than its current value.

```bash
ros2 topic pub --once \
  /left_actuator_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_index_actuator2], position: [9192.0]}"
```

Check the current positions in the same `actuators.position_count` field.

## 7. Actuator effort

Sets the actuator efforts directly. The unit is 0.1% of the rated current (400 mA), the sign is the direction, and `1000` is 400 mA.
The SDK limits the absolute value with the `max_effort` value of each actuator before it sends it ([9.1 Controller](#1-controller)).

> [!WARNING]
> Actuator effort can keep applying torque without a position limit. Use it only after you check the contact with objects and the mechanical limits and
> prepare a way to stop.

### 7.1 Switch

Switch from the joint position controller. After you switch, the last joint position command stays applied until the first
command arrives.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_actuator_effort_controller
```

### 7.2 Publish a command

After you switch, include all 16 names in the first message. The following example publishes `300`.

```bash
ros2 topic pub --once \
  /left_actuator_effort_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [left_thumb_actuator0, left_thumb_actuator1, left_thumb_actuator2, left_thumb_actuator3,
           left_index_actuator1, left_index_actuator2, left_index_actuator3,
           left_middle_actuator1, left_middle_actuator2, left_middle_actuator3,
           left_ring_actuator1, left_ring_actuator2, left_ring_actuator3,
           left_baby_actuator1, left_baby_actuator2, left_baby_actuator3],
    effort: [300.0, 300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0]}"
```

The effort that the SDK limited with the `max_effort` value and sent is in the `commanded.setpoint` field of the `hand_state` topic, and the measured current is in the
`actuators.current_ma` field [mA].

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.current_ma
```

> [!IMPORTANT]
> The last effort stays applied even after the publisher ends. To stop it, switch to a position controller to hold the pose of the moment you
> switched ([9.4.1 Switch](#41-switch)), or turn off the torque with the `~/stop` service ([8.2.2 Stop](08_hand_operation.md#22-stop)).

## 8. Slider command

The ROS 2 tool `joint_state_publisher_gui` opens a window with a slider for each joint that you drag to change the value, and it publishes the slider values
as a `sensor_msgs/JointState` message. If you publish this message to the `~/cmd` topic of the joint position controller or the joint impedance controller,
you can change the pose by moving the sliders. Use it to explore poses or to check the moving direction of each joint. The controller you publish to must be `active`
([9.4.1 Switch](#41-switch), [9.5.1 Switch](#51-switch)).

> [!WARNING]
> The slider window publishes the pose with every joint at `0` as soon as it opens, so the robot hand moves to that pose immediately.
> The pose with every joint at `0` is almost the same as the pose right after homing. If the robot hand holds an object in another pose, release it before you run this.
> The robot hand is under torque. If you move a slider a lot, the fingers move that fast.
> Do not use it where the robot hand can touch objects or people.

The following example publishes to the joint position controller of the left hand. To publish to the joint impedance controller, change the topic to
`/left_joint_impedance_controller/cmd`, and for the right hand, change `left` to `right` in the topic and the node name.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/left_joint_position_controller/cmd -r __node:=left_cmd_slider -p rate:=120
```

- The `rate` parameter is the rate at which slider values are published [Hz]. Raise it above the default `10` so that the robot hand
  follows the sliders smoothly.
- The sliders of the other hand and the slider of the passive `joint4` have no effect.
- The last command stays even if you close the window. Stop with the `~/stop` service in [8.2.2 Stop](08_hand_operation.md#22-stop).
