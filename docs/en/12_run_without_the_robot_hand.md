[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/12_run_without_the_robot_hand.md)

# Mock hardware

This document runs the wrapper with the mock hardware component without a robot hand, checks the controllers and publishes a command.
Use it to look at the wrapper before the robot hand arrives and to develop user controllers. First finish [5. Build and installation](05_installation.md). The RT kernel, the CAN setup and homing are
not needed.

This document covers the packages [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md), [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md) and [`aidin_hand2_description`](../../aidin_hand2_description/README.md).
The examples use the left hand, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. What it provides**](#1-what-it-provides)<br>
&nbsp;&nbsp;[**2. Run**](#2-run)<br>
&nbsp;&nbsp;[**3. Check the controllers**](#3-check-the-controllers)<br>
&nbsp;&nbsp;[**4. Publish a command**](#4-publish-a-command)

## 1. What it provides

The mock hardware component provides the following without a robot hand.

- [joint position](09_commands.md#4-joint-position) command: it takes commands on the `~/cmd` topic of `{side}_joint_position_controller`.
  The robot moves at once to the pose projected into the workspace limit, without homing.
- [joint impedance](09_commands.md#5-joint-impedance) command: it takes commands on the `~/cmd` topic of `{side}_joint_impedance_controller`.
  Like the joint position command, it moves at once to the pose projected into the workspace limit.
- [`/joint_states`](10_state.md#2-joint-state): the joint angles
- [state interfaces](15_user_controllers.md#3-interfaces): the joint angles, the actuator positions (`position_count`) and the tactile values (all 0).
  A user controller reads them.

It does not provide the command state, the diagnostics or the controller settings. `{side}_hand_state_broadcaster`,
`{side}_diagnostics_broadcaster` and `{side}_controller_config_broadcaster`, which read these values, cannot be activated with the mock hardware component, and
`aidin_hand2_mock.launch.py` does not run them. If you load them yourself, the activation fails with the following message and they stay `inactive`.
Check the `hand_state`, `hand_diagnostics` and `controller_config` topics with a robot hand.

```text
Can't activate controller 'left_hand_state_broadcaster': State interface with key 'left_commanded/command_mode' does not exist
```

You also cannot call the `~/run`, `~/stop` and `~/clear_fault` services and the `~/home` action when you run with the mock hardware component.

## 2. Run

Every time you open a new terminal, apply the ROS 2 and workspace environments.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
```

Run the mock hardware components of both hands and RViz.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py
```

Both hands appear in RViz.
`ros2 launch` keeps running in the terminal where you ran it, so run the following commands in another terminal.
The warnings `[Deprecated] Passing the robot description parameter ...` and
`Could not enable FIFO RT scheduling policy` in the output do not affect the run of `aidin_hand2_mock.launch.py`.

There are 3 arguments.

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | Creates the mock hardware component of the left hand |
| `use_right_hand` | `true` | Creates the mock hardware component of the right hand |
| `use_rviz` | `true` | Runs RViz. The config is `aidin_hand2_description/rviz/view_robot.rviz` |

The following example runs only the left hand without RViz.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_right_hand:=false use_rviz:=false
```

## 3. Check the controllers

Check the state of the hardware components and the controllers in another terminal.

```bash
ros2 control list_hardware_components
ros2 control list_controllers
```

Check the following in the output.

- The hardware components `left_hand_control` and `right_hand_control` are `active`, and the `plugin name` is
  `aidin_hand2_hardware/AidinHand2MockSystemInterface`. With a real robot hand it is
  `aidin_hand2_hardware/AidinHand2SystemInterface`.
- `joint_state_broadcaster`, `left_joint_position_controller` and `right_joint_position_controller` are
  `active`.

What the `active` state of a hardware component and a controller means is in the [ros2_control documentation](https://control.ros.org/humble/doc/getting_started/getting_started.html).

## 4. Publish a command

Publish a [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message to the `~/cmd` topic of `left_joint_position_controller`.
Include the names of all 16 active joints in the first command. The name and field rules are in
[9.3 Command message](09_commands.md#3-command-message).

The following example publishes a grasp pose to the left hand. The unit of the values is rad.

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

In RViz the left hand closes into the grasp pose. Check the commanded angles on the `/joint_states` topic.

```bash
ros2 topic echo /joint_states --once
```

After the first command, you may publish only the names and values of the joints you change. How to publish commands with the slider window of `joint_state_publisher_gui`
is in [9.8 Slider command](09_commands.md#8-slider-command).

To publish a joint impedance command, switch the command controller. `aidin_hand2_mock.launch.py` runs only the joint position
controller, so load the joint impedance controller as `inactive` and then switch.

```bash
ros2 control load_controller --set-state inactive left_joint_impedance_controller
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller
```

After you switch, publish the grasp pose message to `/left_joint_impedance_controller/cmd`. Include all 16 names in the first command again.
