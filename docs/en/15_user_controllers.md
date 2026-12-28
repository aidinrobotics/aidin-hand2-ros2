[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/15_user_controllers.md)

# Write a user controller

This document is for developers who want to run their own control algorithm inside the cycle of the controller_manager. A user controller
reads the state of the robot hand through state interfaces and writes targets to the reference interfaces of a command controller.
It covers running the provided skeletons with the mock hardware component to check the connection, and then writing a user controller in your own package.

Start after you have finished [5. Build and installation](05_installation.md). The skeletons run with the mock hardware component, so no robot hand or
CAN adapter is needed. ros2_control terms are in the [ros2_control documentation](https://control.ros.org/jazzy/doc/getting_started/getting_started.html), and chained mode and reference interfaces are in [Controller Chaining](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/controller_chaining.html).
If a general node only publishes targets, use the `~/cmd` topic of the command controller without a user controller.
The method is in [9.3 Command message](09_commands.md#3-command-message).

This document covers the packages [`aidin_hand2_examples`](../../aidin_hand2_examples/README.md) and [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md).
`~/your_ws` is the workspace path you used in [5. Build and installation](05_installation.md), and run the commands in a terminal with the ROS 2 and
workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).

## Contents

&nbsp;&nbsp;[**1. Command paths**](#1-command-paths)<br>
&nbsp;&nbsp;[**2. Provided skeletons**](#2-provided-skeletons)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Files](#21-files)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Settings](#22-settings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Structure of the update function](#23-structure-of-the-update-function)<br>
&nbsp;&nbsp;[**3. Interfaces**](#3-interfaces)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Reference interfaces](#31-reference-interfaces)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 State interfaces](#32-state-interfaces)<br>
&nbsp;&nbsp;[**4. Run the skeleton**](#4-run-the-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.1 Run the mock](#41-run-the-mock)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.2 Activate the skeleton](#42-activate-the-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.3 Publish a command](#43-publish-a-command)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[4.4 Run on the robot hand](#44-run-on-the-robot-hand)<br>
&nbsp;&nbsp;[**5. Write your own**](#5-write-your-own)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.1 Start from a skeleton](#51-start-from-a-skeleton)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.2 Implementation checklist](#52-implementation-checklist)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.3 Build with the SDK](#53-build-with-the-sdk)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[5.4 Load your controller](#54-load-your-controller)<br>
&nbsp;&nbsp;[**6. Release the command controller**](#6-release-the-command-controller)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.1 Release](#61-release)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[6.2 Switch the mode](#62-switch-the-mode)

## 1. Command paths

A user node can publish commands by 2 paths.

- Publish a [`sensor_msgs/JointState`](https://docs.ros.org/en/jazzy/p/sensor_msgs/msg/JointState.html) message directly to the `~/cmd` topic of the command controller. The name matching rules and
  the fields and units that are read are in [9.3 Command message](09_commands.md#3-command-message).
- Write a user controller and publish with a topic and message you define yourself. The user controller calculates targets from the command
  and writes them to the reference interfaces of the command controller, and meanwhile the command controller is in chained
  mode and does not read the `~/cmd` topic.

With either path, only one command controller is active for a hand.

```text
your algorithm or JTC
  → reference interfaces of the command controller
  → command controller
  → robot hand or mock hardware component
```

A user controller works inside the controller_manager, so it can read states such as actuator positions, joint angles and tactile values through state interfaces in the same cycle,
not through topics.

The input topic and the message type of a user controller are defined by the user controller.

A target that a user controller writes is applied under the same conditions as a command published to a topic. On a robot hand, the
`lifecycle` field must be `Running`, the `homing_state` field must be `Succeeded`, and both the user controller and the command controller must be
`active`. How to check each condition is in [9.3 Command message](09_commands.md#3-command-message).

## 2. Provided skeletons

The `aidin_hand2_examples` package provides 4 user controller skeletons, one for each command controller.
A skeleton is a frame that marks where the algorithm goes.
A skeleton can also run with the mock hardware component.

### 2.1 Files

Select the skeleton with the same control mode as the command controller you use.

| Command controller | Plugin class | Source | Settings |
|---|---|---|---|
| `aidin_hand2_controllers/JointPositionController` | `aidin_hand2_examples/JointPositionUpperController` | [joint_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_position_upper_controller.cpp) | [joint_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_position_upper.yaml) |
| `aidin_hand2_controllers/JointImpedanceController` | `aidin_hand2_examples/JointImpedanceUpperController` | [joint_impedance_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/joint_impedance_upper_controller.cpp) | [joint_impedance_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/joint_impedance_upper.yaml) |
| `aidin_hand2_controllers/ActuatorPositionController` | `aidin_hand2_examples/ActuatorPositionUpperController` | [actuator_position_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_position_upper_controller.cpp) | [actuator_position_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_position_upper.yaml) |
| `aidin_hand2_controllers/ActuatorEffortController` | `aidin_hand2_examples/ActuatorEffortUpperController` | [actuator_effort_upper_controller.cpp](../../aidin_hand2_examples/src/upper_controllers/actuator_effort_upper_controller.cpp) | [actuator_effort_upper.yaml](../../aidin_hand2_examples/config/upper_controllers/actuator_effort_upper.yaml) |

Each skeleton claims the 16 references of the command controller that the `target_controller` parameter points to as its command
interfaces, and provides references of the same form under the name of the skeleton. For example, `left_joint_position_upper` provides
`left_joint_position_upper/left_thumb_joint0/position`. The form is in
[15.3.1 Reference interfaces](#31-reference-interfaces).

A skeleton receives a [`sensor_msgs/JointState`](https://docs.ros.org/en/jazzy/p/sensor_msgs/msg/JointState.html) message on its `~/cmd` topic and applies the same name
matching rules as the command controller. The actuator effort skeleton reads the `effort` field, and the other 3 read the `position` field. It reads the state of the robot hand
through state interfaces in the same cycle, without a topic.

### 2.2 Settings

In the selected YAML you set which command controller the user controller connects to and whether it reads tactile values.
The following is the provided joint position setting of the left hand.

```yaml
left_joint_position_upper:
  ros__parameters:
    type: aidin_hand2_examples/JointPositionUpperController
    hand_side: left
    hand_model: gen2
    target_controller: left_joint_position_controller
```

| Parameter | Type | Default | Description |
|---|---|---|---|
| `type` | `string` | required | Plugin class of the user controller. It is in the table of [15.2.1 Files](#21-files) |
| `hand_side` | `string` | required | `left` or `right` |
| `hand_model` | `string` | `gen2` | Model of the robot hand. Set the same value as the `{side}_hand_model` launch argument |
| `target_controller` | `string` | required | Name of the command controller to connect to |

For the right hand, use `hand_side: right` and the name of the command controller of the right hand.

### 2.3 Structure of the update function

A skeleton is a template that shows the structure, not an example algorithm. The `update_and_write_commands()` function is divided into three blocks
marked by comments.

- **READ**: `read_state()` updates the state members. The members are in [15.3.2 State interfaces](#32-state-interfaces).
- **WRITE**: the place for your algorithm. The template multiplies the input of `reference_interfaces_` by 0, so whatever command you
  publish, the target becomes 0. Replace the WRITE block.
- **FORWARD**: passes a command to the command controller only when all 16 values are finite. A command with only some finite values is dropped with a
  warning. In a cycle without input, nothing is written and the last command stays.

The input reaches `reference_interfaces_` from the `~/cmd` topic of the skeleton itself (standalone) or from a controller chained above the skeleton.

## 3. Interfaces

### 3.1 Reference interfaces

A user controller writes targets to the 16 reference interfaces that the command controller provides.
If you set `target_controller` to `left_joint_position_controller`, the full name is
`left_joint_position_controller/left_thumb_joint0/position`.

| Command controller | Reference name | Unit |
|---|---|---|
| `JointPositionController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `JointImpedanceController` | `{target_controller}/{side}_{joint}/position` ×16 | rad |
| `ActuatorPositionController` | `{target_controller}/{side}_{actuator}/position_cnt` ×16 | encoder count |
| `ActuatorEffortController` | `{target_controller}/{side}_{actuator}/effort_pct` ×16 | 0.1% of the rated current (400 mA). `1000` is 400 mA |

`{side}` is `left` or `right`. `{joint}` is one of the 16 active joints, and the number in the name is 0 to 3 for the thumb and 1 to 3 for the other
fingers. `{actuator}` is one of the 16 actuators under the same rule. The names and the array order are in
[1.2 Joints and actuators](01_specification.md#2-joints-and-actuators).

The command controller applies a value written to a reference under the same rules as a value received on the `~/cmd` topic.

- An axis with NaN is replaced by the value of the previous command. If an axis that has never received a command is NaN, the command of that cycle
  is skipped.
- An axis with Inf is also replaced by the value of the previous command like a NaN axis, and a warning such as `JointPosition reference ignored: it has an Inf value` appears.
- If you write no value in a cycle, the last command stays.

The behavior right after a switch and the lifetime of a command are in [9.3 Command message](09_commands.md#3-command-message).

### 3.2 State interfaces

A user controller reads the state of the robot hand through state interfaces. A skeleton reads the state interface values into the following
members. The members are in one comment block at the end of each file, and their order follows the model order of the `hand_model` parameter.

| Member | Size | Unit | State interface |
|---|---|---|---|
| `joint_position_rad_` | 21 | rad | `{side}_{joint}/position`, including the passive `joint4` |
| `actuator_position_cnt_` | 16 | encoder count | `{side}_{actuator}/position_count` |
| `actuator_velocity_rpm_` | 16 | rpm | `{side}_{actuator}/velocity_rpm` |
| `actuator_current_ma_` | 16 | mA | `{side}_{actuator}/current_ma` |
| `tactile_` | 6 areas. 17 for each finger area, 58 for the palm | raw value | `{side}_{area}_sensor/tactile_0` to `tactile_{n-1}` |

`{area}` is one of `thumb`, `index`, `middle`, `ring`, `baby` and `palm`, and `tactile_[0]` is the thumb and `tactile_[5]` is the palm.
`{n}` is the number of taxels of the area. The tactile index equals the number in the figure of [1.3 Tactile sensors](01_specification.md#3-tactile-sensors). If you set a
tactile bias, the tactile value becomes the difference from the bias. The bias is in [11.2 Bias](11_tactile_sensors.md#2-bias).

You can read the joint state interfaces that the skeleton does not claim in the same way.
`{side}_{joint}/velocity` is the velocity [rad/s] of the 21 joints including the passive `joint4`, and
`{side}_{joint}/effort` is the estimated torque [N·m] of the 16 active joints. The estimation is described in
[10.2 Joint state](10_state.md#2-joint-state).

## 4. Run the skeleton

Run the joint position skeleton with the mock hardware component, and check that the command controller switches to chained mode and that the output of the skeleton
reaches the mock hardware component. Use 2 terminals.

### 4.1 Run the mock

In terminal 1, run `aidin_hand2_mock.launch.py`. The joint position command controller becomes `active`.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2_mock.launch.py use_rviz:=false
```

What the mock hardware component provides is in
[12.1 What it provides](12_run_without_the_robot_hand.md#1-what-it-provides).

### 4.2 Activate the skeleton

In terminal 2, first publish a command to the command controller to move the mock hardware component to a nonzero pose. This lets you tell it from the 0 pose that the skeleton
makes in 4.3.

```bash
ros2 topic pub --once /left_joint_position_controller/cmd sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25, 0.08, 0.45, 0.30, 0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50, -0.08, 0.75, 0.60]}"
```

Load and activate the skeleton.

```bash
EXAMPLE_SHARE="$(ros2 pkg prefix aidin_hand2_examples)/share/aidin_hand2_examples"

ros2 run controller_manager spawner left_joint_position_upper \
  --inactive \
  --controller-manager /controller_manager \
  --param-file "$EXAMPLE_SHARE/config/upper_controllers/joint_position_upper.yaml"

ros2 control switch_controllers --strict \
  --activate left_joint_position_upper

ros2 control list_controllers
```

If `left_joint_position_upper` and `left_joint_position_controller` are both `active` in the list, the skeleton is
connected to the command controller.

```text
left_joint_position_upper       aidin_hand2_examples/JointPositionUpperController  active
left_joint_position_controller  aidin_hand2_controllers/JointPositionController    active
```

### 4.3 Publish a command

Publish the command to the `~/cmd` topic of the skeleton. The template multiplies the input by 0, so the mock hardware
component moves to the 0 pose whatever the values are. You must publish all 16 names. If you publish only some names, the warning
`JointPosition upper target dropped: not all 16 values are finite` appears and the command is not applied.

```bash
ros2 topic pub --once /left_joint_position_upper/cmd sensor_msgs/msg/JointState \
  "{name: [left_thumb_joint0, left_thumb_joint1, left_thumb_joint2, left_thumb_joint3,
           left_index_joint1, left_index_joint2, left_index_joint3,
           left_middle_joint1, left_middle_joint2, left_middle_joint3,
           left_ring_joint1, left_ring_joint2, left_ring_joint3,
           left_baby_joint1, left_baby_joint2, left_baby_joint3],
    position: [0.20, 0.35, 0.10, 0.25, 0.08, 0.45, 0.30, 0.04, 0.55, 0.40,
               -0.04, 0.65, 0.50, -0.08, 0.75, 0.60]}"
```

If the `position` of every joint that starts with `left_` on the `/joint_states` topic is near 0, the output of the skeleton reached the mock
hardware component.

```bash
ros2 topic echo /joint_states --once
```

How to deactivate the skeleton and return to the topic input of the command controller is in
[15.6 Release the command controller](#6-release-the-command-controller). Quit the mock run with
`Ctrl-C` in terminal 1.

### 4.4 Run on the robot hand

On the robot hand you use the same controller and settings file. The differences are as follows.

- Targets are applied after homing ends and the `homing_state` field becomes `Succeeded`. Homing is in
  [8.2.3 Home](08_hand_operation.md#23-home).
- `aidin_hand2.launch.py` loads all 4 command controllers, so skip the command that loads a command controller in [15.6.2 Switch the mode](#62-switch-the-mode).

> [!WARNING]
> If you publish a command to an unmodified skeleton, the robot hand moves to the 0 pose whatever the values are.

## 5. Write your own

### 5.1 Start from a skeleton

Start by copying one skeleton source with the same mode as the command controller you use into your own package. A skeleton source is a template that builds from
a single file. After you copy it, change the namespace, the class name and the `PLUGINLIB_EXPORT_CLASS` at the end of the file to
your new names.

Write the algorithm in the `WRITE` block. The input is in `reference_interfaces_[0..15]`, and its unit is the same as in the table of
[15.3.1 Reference interfaces](#31-reference-interfaces). If you put the calculated target in the `target` array, the
FORWARD block passes it to the command controller. Read the state from the members of [15.3.2 State interfaces](#32-state-interfaces). The copied source declares the same
`hand_side`, `hand_model` and `target_controller` parameters as the skeleton, so the settings file also follows the format of
[15.2.2 Settings](#22-settings).

### 5.2 Implementation checklist

- In the `command_interface_configuration()` function, claim exactly the reference names of the command controller.
- If you provide references of the same form, you can chain one more controller above the user controller.
- In the subscriber callback, resolve the [`sensor_msgs/JointState`](https://docs.ros.org/en/jazzy/p/sensor_msgs/msg/JointState.html) message
  by name, and pass a fixed-size array to the update.
- Reject NaN and Inf in the update.
- Set the references to NaN when you activate.
- Deactivate the user controller before you switch the command controller.
- Use the same controller and settings on the robot hand and on the mock hardware component.

### 5.3 Build with the SDK

A skeleton reads the names and counts of joints, actuators and tactile areas from the model of the `hand_model` parameter with the `get_description()` function of the SDK
(`<aidin_hand2/types/description.hpp>`). To use the SDK in your own package, find the SDK in `CMakeLists.txt` and link it to the target. The SDK is the one that
`sdk/install.sh` installed in `/usr/local` in [5.2 Install the SDK](05_installation.md#2-install-the-sdk). The package
name `my_hand_controllers` is an example.

```cmake
cmake_minimum_required(VERSION 3.8)
project(my_hand_controllers)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(controller_interface REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(pluginlib REQUIRED)
find_package(realtime_tools REQUIRED)
find_package(aidin_hand2 1.0 REQUIRED)

add_library(my_hand_controllers SHARED
  src/my_hand_controller.cpp
)
target_compile_features(my_hand_controllers PUBLIC cxx_std_17)
target_link_libraries(my_hand_controllers aidin_hand2::aidin_hand2)
ament_target_dependencies(my_hand_controllers
  controller_interface
  pluginlib
  rclcpp
  realtime_tools
  sensor_msgs
)
install(TARGETS my_hand_controllers
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

pluginlib_export_plugin_description_file(
  controller_interface plugin/my_hand_controllers_plugins.xml)

ament_package()
```

`find_package(aidin_hand2 1.0 REQUIRED)` finds only SDK 1.x. In `package.xml`, add `rclcpp`, `controller_interface`,
`sensor_msgs`, `pluginlib` and `realtime_tools` as `<depend>`. Do not add `aidin_hand2` as a `<depend>`.

The `library path` of the plugin description file must equal the library name in CMake, and the `type` attribute must equal the class of `PLUGINLIB_EXPORT_CLASS`.

```xml
<class_libraries>
<library path="my_hand_controllers">
  <class
    name="my_hand_controllers/MyHandController"
    type="my_hand_controllers::MyHandController"
    base_class_type="controller_interface::ChainableControllerInterface">
    <description>Joint position user controller.</description>
  </class>
</library>
</class_libraries>
```

To convert between joint angles and actuator encoder counts, you can use the `fk_actuator_to_joint()` and `ik_joint_to_actuator()` functions of the SDK.
Both functions take the model of the robot hand as an argument, so pass the same model as the `{side}_hand_model` launch argument. The `{side}_hand_model` argument is in
[7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list), and how to use the functions is in
[6. Kinematics](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/06_cpp_usage_guide.md#6-kinematics) of the SDK
documentation.

### 5.4 Load your controller

Build the package from the workspace root and apply the environment again.

```bash
cd ~/your_ws
colcon build --packages-select my_hand_controllers
source ~/your_ws/install/setup.bash
```

In the `type` parameter of the settings file, set the value of the `name` attribute in the plugin description file, `my_hand_controllers/MyHandController`.
In the spawner and `switch_controllers` commands of [15.4.2 Activate the skeleton](#42-activate-the-skeleton), change only the controller name
and `--param-file` to your controller and run them. If you leave out `--inactive`, the spawner also activates it.

A user controller can be activated only when the command controller it connects to is `active`. You can also activate it together with the command controller in the same
`switch_controllers` request. In your launch file, make the spawner of the user controller run after the spawner of the command controller ends. The launch file structure is in [14.2 Add an include to a launch file](14_ros2_control_integration.md#2-add-an-include-to-a-launch-file).

You can test the user controller you wrote with the mock hardware component first.
What the mock hardware component provides is in [12.1 What it provides](12_run_without_the_robot_hand.md#1-what-it-provides).

## 6. Release the command controller

While a user controller is active, you cannot deactivate the command controller or switch to another command controller.
Always deactivate the user controller first.

### 6.1 Release

Deactivate the user controller and unload it from the controller_manager.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_upper
ros2 control unload_controller left_joint_position_upper
```

When you deactivate the user controller, the command controller leaves chained mode and receives the message of the `~/cmd` topic again.

### 6.2 Switch the mode

To use the skeleton of another control mode, deactivate the current user controller first, switch the 2 command controllers at once,
and activate the new user controller last. The following example switches to joint impedance after [15.6.1 Release](#61-release).

`aidin_hand2_mock.launch.py` runs only the joint position command controller, so load the joint impedance command controller
first. On the robot hand, `aidin_hand2.launch.py` has already loaded it, so skip the command that loads the joint impedance command controller.

```bash
ros2 run controller_manager spawner left_joint_impedance_controller \
  --inactive \
  --controller-manager /controller_manager
```

Switch the command controllers and run the joint impedance skeleton.

```bash
ros2 control switch_controllers --strict \
  --deactivate left_joint_position_controller \
  --activate left_joint_impedance_controller

EXAMPLE_SHARE="$(ros2 pkg prefix aidin_hand2_examples)/share/aidin_hand2_examples"

ros2 run controller_manager spawner left_joint_impedance_upper \
  --inactive \
  --controller-manager /controller_manager \
  --param-file "$EXAMPLE_SHARE/config/upper_controllers/joint_impedance_upper.yaml"

ros2 control switch_controllers --strict \
  --activate left_joint_impedance_upper
```

If `left_joint_impedance_upper` and `left_joint_impedance_controller` are `active` and
`left_joint_position_controller` is `inactive` in `ros2 control list_controllers`, the switch to joint impedance is done. How to switch is in
[9.2 Switch controllers](09_commands.md#2-switch-controllers).
