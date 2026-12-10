[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/13_description.md)

# Robot model

This document explains how to view the robot hand model in RViz and the URDF to open in tools outside ROS 2. How to attach the robot hand to the URDF of your robot
is in [14.1 Add a macro to the URDF](14_ros2_control_integration.md#1-add-a-macro-to-the-urdf).

This document covers the [`aidin_hand2_description`](../../aidin_hand2_description/README.md) package. Run the commands in a terminal with the ROS 2 and
workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).

> [!NOTE]
> The link masses and inertias of the current model do not reflect the values of the real robot hand. The real values will be reflected.

## Contents

&nbsp;&nbsp;[**1. View the model**](#1-view-the-model)<br>
&nbsp;&nbsp;[**2. URDF for other tools**](#2-urdf-for-other-tools)

## 1. View the model

[`description.launch.py`](../../aidin_hand2_description/launch/description.launch.py) shows only the robot hand model in
RViz without hardware. This launch file also publishes the `/joint_states` topic and TF, so quit any `ros2 launch` that is running a robot hand or the mock hardware component
first.

```bash
ros2 launch aidin_hand2_description description.launch.py                        # both hands
ros2 launch aidin_hand2_description description.launch.py use_right_hand:=false  # left hand only
```

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | Shows the left hand |
| `use_right_hand` | `true` | Shows the right hand |
| `use_gui` | `true` | Moves the joints with the slider window of `joint_state_publisher_gui` |

## 2. URDF for other tools

The URDF in the [`urdf/`](../../aidin_hand2_description/urdf) directory is for tools that do not resolve `package://`.
