[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_description

The xacro, URDF and meshes of the robot hand and its `ros2_control` macro. The guides are in
Korean.

## Macros

| Macro | File | Role | Guide |
|---|---|---|---|
| `aidin_hand2_left`, `aidin_hand2_right` | `xacro/aidin_hand2_left.urdf.xacro`, `xacro/aidin_hand2_right.urdf.xacro` | Links, joints and meshes of the left and right hand | [Add the macros to the URDF](../docs/en/14_ros2_control_integration.md#1-add-a-macro-to-the-urdf) |
| `aidin_hand2_ros2_control` | `ros2_control/aidin_hand2.ros2_control.xacro` | Declares the hardware component and its interfaces | [Macro arguments](../docs/en/14_ros2_control_integration.md#4-macro-arguments) |

## Files

| File | Role | Guide |
|---|---|---|
| `xacro/aidin_hand2.urdf.xacro` | Top-level xacro of the standalone launch files (`aidin_hand2.launch.py`, `aidin_hand2_mock.launch.py`, `description.launch.py`) | [Launch files](../docs/en/07_launch_and_configuration.md#1-launch-files) |
| `urdf/aidin_hand2_left.urdf`, `urdf/aidin_hand2_right.urdf` | URDF for tools that do not resolve `package://` | [URDF for other tools](../docs/en/13_description.md#2-urdf-for-other-tools) |
| `launch/description.launch.py` | Shows the model in RViz | [View the model](../docs/en/13_description.md#1-view-the-model) |

## Guides

- [Robot model](../docs/en/13_description.md): viewing the model in RViz, a URDF for other tools
- [ros2_control integration](../docs/en/14_ros2_control_integration.md): adding the robot hand to your robot's URDF
