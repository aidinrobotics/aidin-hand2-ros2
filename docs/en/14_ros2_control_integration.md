[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/14_ros2_control_integration.md)

# ros2_control integration

This document adds the robot hand to a robot that runs on ros2_control. You add the macros to the URDF of the robot and an include of the controller launch file
to the launch file that runs `ros2_control_node`, and then the controller_manager of the robot drives the robot hand as well. First
check the standalone operation of the robot hand in [6. First run](06_first_run.md).

This document covers the packages [`aidin_hand2_description`](../../aidin_hand2_description/README.md), [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md) and [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md).
The examples attach the left hand to the robot link `my_arm_left_tool0` and connect it on the CAN interface `can0`, and
`{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. Add a macro to the URDF**](#1-add-a-macro-to-the-urdf)<br>
&nbsp;&nbsp;[**2. Add an include to a launch file**](#2-add-an-include-to-a-launch-file)<br>
&nbsp;&nbsp;[**3. Run**](#3-run)<br>
&nbsp;&nbsp;[**4. Macro arguments**](#4-macro-arguments)

## 1. Add a macro to the URDF

You add the robot hand with two xacro macros of the `aidin_hand2_description` package. One is the model and the other is the control settings.

| Purpose | Macro name | Definition file |
|---|---|---|
| Left hand model | `aidin_hand2_left` | [xacro/aidin_hand2_left.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_left.urdf.xacro) |
| Right hand model | `aidin_hand2_right` | [xacro/aidin_hand2_right.urdf.xacro](../../aidin_hand2_description/xacro/aidin_hand2_right.urdf.xacro) |
| Control settings (both hands) | `aidin_hand2_ros2_control` | [ros2_control/aidin_hand2.ros2_control.xacro](../../aidin_hand2_description/ros2_control/aidin_hand2.ros2_control.xacro) |

Add the following inside the `<robot>` element of the URDF of your robot. If the `<robot>` element has no `xmlns:xacro`, add it too.

```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_left.urdf.xacro"/>
  <xacro:include filename="$(find aidin_hand2_description)/ros2_control/aidin_hand2.ros2_control.xacro"/>

  <!-- left hand model -->
  <xacro:aidin_hand2_left prefix="left_" parent="my_arm_left_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_left>

  <!-- left hand control settings -->
  <xacro:aidin_hand2_ros2_control
    name="left_hand_control" prefix="left_" hand_side="left" can_interface="can0"
    hand_model="gen2" auto_home="false"/>
```

Change the following values in the example to fit your robot.

- the `parent` argument: the name of the link to attach the robot hand to
- `<origin>`: the attachment position `xyz` [m] and rotation `rpy` [rad] relative to the `parent` link
- the `can_interface` argument: the name of the CAN interface the robot hand is connected to
- the `hand_model` argument: `gen2b` is announced separately when the robot hand is delivered. Otherwise `gen2`

Give the `prefix` argument the same value in the model macro and the control settings macro. The other arguments are in [14.4 Macro arguments](#4-macro-arguments).

> [!WARNING]
> If you leave out the `auto_home` argument, it becomes `true` and the robot hand moves to the hard stop right after the start. At first, keep it
> `"false"` as in the example, and start homing after you check the surroundings.

To attach both hands, add the include of the right hand model file and the two macro calls in the same way. Include the control settings file only
once.

```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_right.urdf.xacro"/>

  <xacro:aidin_hand2_right prefix="right_" parent="my_arm_right_tool0">
    <origin xyz="0 0 0" rpy="0 0 0"/>
  </xacro:aidin_hand2_right>

  <xacro:aidin_hand2_ros2_control
    name="right_hand_control" prefix="right_" hand_side="right" can_interface="can1"
    hand_model="gen2" auto_home="false"/>
```

## 2. Add an include to a launch file

In the launch file that runs `ros2_control_node`, include
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py) and
add the returned `hand_controllers` to the launch description. Do not declare the controllers of the robot hand in the controller configuration YAML
of your robot.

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

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | Spawns the controllers of the left hand |
| `use_right_hand` | `true` | Spawns the controllers of the right hand |
| `controller_manager` | `/controller_manager` | Name of the target controller_manager node |
| `controllers_file` | the installed [`controllers.yaml`](../../aidin_hand2_bringup/config/controllers.yaml) | YAML that sets `type`, `hand_side`, `hand_model` and `update_rate` of each controller. For Gen2B, copy the file, change the `hand_model` values to `"gen2b"`, and then set it |

- It does not spawn `joint_state_broadcaster`. The `joint_state_broadcaster` of your robot also publishes the joints of the robot hand.
- The SDK controls the robot hand at 500 Hz. If the `update_rate` parameter of the controller_manager is lower than 500 Hz, commands reach the robot hand
  as step inputs.
- If you read the URDF from the install path, rebuild the package that contains the URDF.

To set initial values for the effort limit, the controller settings and the workspace clamp, add a block named after the hardware component
to the controller configuration YAML of your robot. The following example lists the default values, and each value is in
[7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list).

```yaml
left_hand_control:                      # the name value of the macro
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

## 3. Run

> [!WARNING]
> When you run the launch file, the actuators are enabled and apply torque. Clear the surroundings before you run it.

After you run the launch file of your robot, check the controllers of the robot hand in another terminal.

```bash
ros2 control list_controllers
```

`left_joint_position_controller` and the 3 broadcasters are `active`, and the other 3 command controllers are `inactive`.
The role of each controller is in [9.1 Controller](09_commands.md#1-controller), and the topics that the broadcasters publish are in
[10.1 Topics](10_state.md#1-topics). If the controller states differ from the above, check the error messages in the terminal where you ran the launch file.
Find the cause of a message with an error code in [16. Error messages and actions](16_error_messages.md), and the cause of a message without an error code in
[17. Troubleshooting](17_troubleshooting.md).

The next steps are as follows.

- Homing and the first command: use the commands of [6.4 Homing](06_first_run.md#4-homing) and [6.5 Publish a command](06_first_run.md#5-publish-a-command).
  A command is applied after homing finishes.
- Stop: [8.2.2 Stop](08_hand_operation.md#22-stop)
- Write commands from a user controller: [15. Write a user controller](15_user_controllers.md)

## 4. Macro arguments

The following call lists every argument of the `aidin_hand2_ros2_control` macro. The arguments other than the required ones have their default values.
A changed value applies when you run the launch file again.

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

| Argument | Default | Description |
|---|---|---|
| `name` | required | Name of the hardware component. It must differ for each hand. The commands in the other documents use `{side}_hand_control` |
| `prefix` | required | Prefix of the joint, actuator and interface names. The `hand_side` value plus `_`, that is `left_` or `right_` |
| `hand_side` | required | `left` or `right` |
| `can_interface` | required | CAN interface the robot hand is connected to |
| `hand_model` | `gen2` | `gen2` or `gen2b` |
| `auto_home` | `true` | Starts homing when you run without finished homing or call the `~/run` service. [8.2.3 Home](08_hand_operation.md#23-home) |
| `rt_cpu_affinity` | `-1` | CPU affinity of the control and communication loop. `-1` leaves it unset |
| `disabled_actuators` | `""` | [Actuator indexes](01_specification.md#23-actuators) not to use. Separate them with commas without spaces, as in `7,8,9` |
| `connection_mode` | `tactile_included` | CAN frames the SDK uses, one of `tactile_included`, `tactile_excluded` and `tactile_only`. [7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list) |
| `actuator_safety_policy` | `safe` | Safety policy for actuator errors, one of `loose_safe`, `safe` and `strict_safe`. [8.4 Safety policy](08_hand_operation.md#4-safety-policy) |
| `tactile_safety_policy` | `loose_safe` | Safety policy for lost tactile frames, one of `loose_safe`, `safe` and `strict_safe`. [8.4 Safety policy](08_hand_operation.md#4-safety-policy) |
| `use_mock` | `false` | Uses the mock hardware component instead of the robot hand. What it provides is in [12.1 What it provides](12_run_without_the_robot_hand.md#1-what-it-provides) |
