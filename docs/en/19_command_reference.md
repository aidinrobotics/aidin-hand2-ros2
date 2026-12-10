[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/19_command_reference.md)

# Command reference

This is a lookup page that collects the commands you use with the wrapper, split into left hand and right hand. The link in each row and block goes to the section that explains
the conditions and the result of the command, so read that section first for a command you run for the first time.
First finish [6. First run](06_first_run.md).

The examples use `left` and the CAN interface `can0` for the left hand, and `right` and the CAN interface `can1` for the right hand. Run the commands in a terminal with the ROS 2 and
workspace environments applied, and keep `ros2 launch` running in one terminal.

This document covers the commands of the packages [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md), [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md) and [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md).

## Contents

&nbsp;&nbsp;[**1. Apply the environment**](#1-apply-the-environment)<br>
&nbsp;&nbsp;[**2. Run**](#2-run)<br>
&nbsp;&nbsp;[**3. Check the state**](#3-check-the-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Both hands](#31-both-hands)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Each hand](#32-each-hand)<br>
&nbsp;&nbsp;[**4. Start, stop and recover control**](#4-start-stop-and-recover-control)<br>
&nbsp;&nbsp;[**5. Switch controllers**](#5-switch-controllers)<br>
&nbsp;&nbsp;[**6. Publish a command**](#6-publish-a-command)<br>
&nbsp;&nbsp;[**7. Change the settings**](#7-change-the-settings)<br>
&nbsp;&nbsp;[**8. Tactile bias**](#8-tactile-bias)<br>
&nbsp;&nbsp;[**9. Slider command**](#9-slider-command)

## 1. Apply the environment

Every time you open a new terminal, apply the ROS 2 and workspace environments ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

## 2. Run

> [!WARNING]
> When you run `aidin_hand2.launch.py`, the actuators are enabled and apply torque. With `auto_home:=true`, the robot hand moves to the hard stop right after the start,
> so clear the surroundings before you run it.

Run both hands on `can0` and `can1` without homing ([7.2 Arguments](07_launch_and_configuration.md#2-arguments)).

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can0 right_hand_interface:=can1 auto_home:=false
```

Run only the left hand on `can0` without homing.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

Run only the right hand on `can1` without homing.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_left_hand:=false right_hand_interface:=can1 auto_home:=false
```

Run the mock hardware components of both hands and RViz without a robot hand ([12.2 Run](12_run_without_the_robot_hand.md#2-run)).

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py
```

## 3. Check the state

### 3.1 Both hands

| Task | Command | Section |
|---|---|---|
| State of the hardware components | `ros2 control list_hardware_components` | [6.3 Check the state](06_first_run.md#3-check-the-state) |
| State of the controllers | `ros2 control list_controllers` | [6.3 Check the state](06_first_run.md#3-check-the-state) |
| Angle, velocity and effort of all joints | `ros2 topic echo /joint_states --once` | [10.2 Joint state](10_state.md#2-joint-state) |

### 3.2 Each hand

| Task | Left hand | Right hand | Section |
|---|---|---|---|
| Read the diagnostics once | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --once` | [8.3 Diagnostics](08_hand_operation.md#3-diagnostics) |
| Homing progress | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --field homing_state` | [8.2.3 Home](08_hand_operation.md#23-home) |
| Error code of the cause of `Faulted` | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field error_code` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --once --field error_code` | [8.5 Faulted and recovery](08_hand_operation.md#5-faulted-and-recovery) |
| Cycle count of the control and communication loop | `ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field loop_health.cycles` | `ros2 topic echo /right_diagnostics_broadcaster/hand_diagnostics --field loop_health.cycles` | [6.3 Check the state](06_first_run.md#3-check-the-state) |
| Read the hand state once | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once` | [10.3 Hand state](10_state.md#3-hand-state) |
| The command that controlled the robot hand | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field commanded --flow-style` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field commanded --flow-style` | [10.3.2 Commanded state](10_state.md#32-commanded-state) |
| Joint angles | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field joints.position_rad` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field joints.position_rad` | [10.3.1 Actuators and joints](10_state.md#31-actuators-and-joints) |
| Actuator positions | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.position_count` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field actuators.position_count` | [10.3.1 Actuators and joints](10_state.md#31-actuators-and-joints) |
| Actuator currents | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field actuators.current_ma` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field actuators.current_ma` | [9.7.2 Publish a command](09_commands.md#72-publish-a-command) |
| Applied settings | `ros2 topic echo /left_controller_config_broadcaster/controller_config --once` | `ros2 topic echo /right_controller_config_broadcaster/controller_config --once` | [10.4 Applied settings](10_state.md#4-applied-settings) |

## 4. Start, stop and recover control

| Task | Left hand | Right hand | Section |
|---|---|---|---|
| Start control | `ros2 service call /left_hand_control/run std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/run std_srvs/srv/Trigger` | [8.2.1 Run](08_hand_operation.md#21-run) |
| Stop | `ros2 service call /left_hand_control/stop std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/stop std_srvs/srv/Trigger` | [8.2.2 Stop](08_hand_operation.md#22-stop) |
| Homing | `ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"` | `ros2 action send_goal --feedback /right_hand_control/home aidin_hand2_msgs/action/Home "{}"` | [8.2.3 Home](08_hand_operation.md#23-home) |
| Clear a fault | `ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/clear_fault std_srvs/srv/Trigger` | [8.2.4 Clear fault](08_hand_operation.md#24-clear-fault) |

The recovery order is in [8.5 Faulted and recovery](08_hand_operation.md#5-faulted-and-recovery).

## 5. Switch controllers

Only one command controller can be active for a hand. The following commands are one per switch direction, so run only the one line you need
([9.2 Switch controllers](09_commands.md#2-switch-controllers)). The following is for the left hand.

```bash
# joint position → joint impedance
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_joint_impedance_controller
# joint impedance → joint position
ros2 control switch_controllers --strict --deactivate left_joint_impedance_controller --activate left_joint_position_controller
# joint position → actuator position
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_actuator_position_controller
# joint position → actuator effort
ros2 control switch_controllers --strict --deactivate left_joint_position_controller --activate left_actuator_effort_controller
```

The following is for the right hand.

```bash
# joint position → joint impedance
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_joint_impedance_controller
# joint impedance → joint position
ros2 control switch_controllers --strict --deactivate right_joint_impedance_controller --activate right_joint_position_controller
# joint position → actuator position
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_actuator_position_controller
# joint position → actuator effort
ros2 control switch_controllers --strict --deactivate right_joint_position_controller --activate right_actuator_effort_controller
```

## 6. Publish a command

Publish a command to the `~/cmd` topic of the active command controller. The conditions and the name matching rules are in [9.3 Command message](09_commands.md#3-command-message),
and a command is applied only when the `lifecycle` value is `Running` and the `homing_state` value is `Succeeded`.

The following example publishes a grasp pose to the left hand with the joint position controller ([9.4.2 Publish a command](09_commands.md#42-publish-a-command)).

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

The following example publishes a grasp pose to the right hand with the joint position controller.

```bash
ros2 topic pub --once \
  /right_joint_position_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [right_thumb_joint0, right_thumb_joint1, right_thumb_joint2, right_thumb_joint3,
           right_index_joint1, right_index_joint2, right_index_joint3,
           right_middle_joint1, right_middle_joint2, right_middle_joint3,
           right_ring_joint1, right_ring_joint2, right_ring_joint3,
           right_baby_joint1, right_baby_joint2, right_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25,
               0.08, 0.45, 0.30,
               0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50,
               -0.08, 0.75, 0.60]}"
```

For the joint impedance controller, change the topic to `/left_joint_impedance_controller/cmd` or `/right_joint_impedance_controller/cmd` and publish the same message ([9.5.2 Publish a command](09_commands.md#52-publish-a-command)).

You can also publish only the names and values of the joints you change. The following example changes only joint2 of the index finger to 0.90 rad.

| Left hand | Right hand |
|---|---|
| `ros2 topic pub --once /left_joint_position_controller/cmd sensor_msgs/msg/JointState "{name: [left_index_joint2], position: [0.90]}"` | `ros2 topic pub --once /right_joint_position_controller/cmd sensor_msgs/msg/JointState "{name: [right_index_joint2], position: [0.90]}"` |

The following example publishes only actuator2 of the index finger with the actuator position controller. Start from the current value ([9.6.2 Publish a command](09_commands.md#62-publish-a-command)).

| Left hand | Right hand |
|---|---|
| `ros2 topic pub --once /left_actuator_position_controller/cmd sensor_msgs/msg/JointState "{name: [left_index_actuator2], position: [9192.0]}"` | `ros2 topic pub --once /right_actuator_position_controller/cmd sensor_msgs/msg/JointState "{name: [right_index_actuator2], position: [9192.0]}"` |

The following example publishes effort `300` to all 16 actuators of the left hand with the actuator effort controller. Include all 16 names in the first message after you switch ([9.7.2 Publish a command](09_commands.md#72-publish-a-command)).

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

The following example publishes the same command to all 16 actuators of the right hand.

```bash
ros2 topic pub --once \
  /right_actuator_effort_controller/cmd \
  sensor_msgs/msg/JointState \
  "{name: [right_thumb_actuator0, right_thumb_actuator1, right_thumb_actuator2, right_thumb_actuator3,
           right_index_actuator1, right_index_actuator2, right_index_actuator3,
           right_middle_actuator1, right_middle_actuator2, right_middle_actuator3,
           right_ring_actuator1, right_ring_actuator2, right_ring_actuator3,
           right_baby_actuator1, right_baby_actuator2, right_baby_actuator3],
    effort: [300.0, 300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0,
             300.0, 300.0, 300.0]}"
```

## 7. Change the settings

Change the parameters of the hardware node at run time. The format and the allowed values are in [7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list), and how to change them is in
[7.3.2 How to set the settings](07_launch_and_configuration.md#32-how-to-set-the-settings).

| Parameter | Left hand | Right hand |
|---|---|---|
| `max_effort` | `ros2 param set /left_hand_control max_effort "[800.0]"` | `ros2 param set /right_hand_control max_effort "[800.0]"` |
| `joint_position.filter_enabled` | `ros2 param set /left_hand_control joint_position.filter_enabled false` | `ros2 param set /right_hand_control joint_position.filter_enabled false` |
| `joint_position.cutoff_freq` | `ros2 param set /left_hand_control joint_position.cutoff_freq 5.0` | `ros2 param set /right_hand_control joint_position.cutoff_freq 5.0` |
| `joint_position.deadband` | `ros2 param set /left_hand_control joint_position.deadband 0.001` | `ros2 param set /right_hand_control joint_position.deadband 0.001` |
| `joint_impedance.stiffness` | `ros2 param set /left_hand_control joint_impedance.stiffness "[0.5]"` | `ros2 param set /right_hand_control joint_impedance.stiffness "[0.5]"` |
| `joint_impedance.filter_enabled` | `ros2 param set /left_hand_control joint_impedance.filter_enabled false` | `ros2 param set /right_hand_control joint_impedance.filter_enabled false` |
| `joint_impedance.cutoff_freq` | `ros2 param set /left_hand_control joint_impedance.cutoff_freq 5.0` | `ros2 param set /right_hand_control joint_impedance.cutoff_freq 5.0` |
| `workspace_clamp` | `ros2 param set /left_hand_control workspace_clamp preserve_flexion` | `ros2 param set /right_hand_control workspace_clamp preserve_flexion` |
| Read the current `max_effort` | `ros2 param get /left_hand_control max_effort` | `ros2 param get /right_hand_control max_effort` |

## 8. Tactile bias

Set it while nothing touches the robot hand ([11.2 Bias](11_tactile_sensors.md#2-bias)).

| Task | Left hand | Right hand |
|---|---|---|
| Set the bias | `ros2 service call /left_hand_control/set_tactile_bias std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/set_tactile_bias std_srvs/srv/Trigger` |
| Reset the bias | `ros2 service call /left_hand_control/reset_tactile_bias std_srvs/srv/Trigger` | `ros2 service call /right_hand_control/reset_tactile_bias std_srvs/srv/Trigger` |
| Read the bias | `ros2 service call /left_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias` | `ros2 service call /right_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias` |
| Read the tactile values of the index finger | `ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index` | `ros2 topic echo /right_hand_state_broadcaster/hand_state --once --field tactile_index` |

## 9. Slider command

Publish commands to the joint position controller with the sliders of `joint_state_publisher_gui`. The window publishes the pose with every joint at `0` as soon as it opens, so
read the warning first ([9.8 Slider command](09_commands.md#8-slider-command)). The following is for the left hand.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/left_joint_position_controller/cmd -r __node:=left_cmd_slider -p rate:=120
```

The following is for the right hand.

```bash
ros2 run joint_state_publisher_gui joint_state_publisher_gui \
  --ros-args -r /joint_states:=/right_joint_position_controller/cmd -r __node:=right_cmd_slider -p rate:=120
```
