[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/10_state.md)

# State information

This document explains what you need to write a node that reads the state of the robot hand. It covers which field of which topic to read, the units, and
the settings applied in the SDK. Tactile values and the bias are in [11. Tactile sensors](11_tactile_sensors.md), and the `lifecycle` field and faults are in
[8. Operating state control](08_hand_operation.md).
First finish [6. First run](06_first_run.md). Terms such as controller and broadcaster are in the [ros2_control documentation](https://control.ros.org/humble/doc/getting_started/getting_started.html).

This document covers the packages [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md), [`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.md) and [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md).
The examples use the left hand and the default node names, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. Topics**](#1-topics)<br>
&nbsp;&nbsp;[**2. Joint state**](#2-joint-state)<br>
&nbsp;&nbsp;[**3. Hand state**](#3-hand-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Actuators and joints](#31-actuators-and-joints)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Commanded state](#32-commanded-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.1 Control source](#321-control-source-source)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.2 Command and setpoint](#322-command-and-setpoint-target-setpoint)<br>
&nbsp;&nbsp;[**4. Applied settings**](#4-applied-settings)

> [!IMPORTANT]
> The examples in this document assume the left hand is running with the following command. Keep `ros2 launch` running in this terminal, and run the
> other commands in another terminal with the ROS 2 and workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Topics

Each topic name is under the name of the broadcaster that publishes it. The standard `joint_state_broadcaster` exists once for the whole robot, and the
other broadcasters exist for each robot hand.

| Topic | Type | Publisher | Content | Rate |
|---|---|---|---|---|
| `/joint_states` | [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) | `joint_state_broadcaster` | Angle, velocity and effort of every joint of the whole robot. [10.2 Joint state](#2-joint-state) | 100 Hz |
| `/{side}_hand_state_broadcaster/hand_state` | [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) | `aidin_hand2_controllers/HandStateBroadcaster` | Joint, actuator and tactile observations and the command that controlled the robot hand. [10.3 Hand state](#3-hand-state) | 100 Hz |
| `/{side}_diagnostics_broadcaster/hand_diagnostics` | [`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) | `aidin_hand2_controllers/DiagnosticsBroadcaster` | `lifecycle`, homing and faults of the robot hand, and the state of the actuators, communication and the control loop. The fields and how to read them are in [8.3 Diagnostics](08_hand_operation.md#3-diagnostics) | 20 Hz |
| `/{side}_controller_config_broadcaster/controller_config` | [`aidin_hand2_msgs/ControllerConfig`](../../aidin_hand2_msgs/msg/ControllerConfig.msg) | `aidin_hand2_controllers/ControllerConfigBroadcaster` | Effort limit, controller settings and workspace clamp applied in the SDK. [10.4 Applied settings](#4-applied-settings) | 1 Hz, and at once when a value changes |

- The publishing rate of the topics other than `controller_config` is the `update_rate` value of the controller configuration file ([7.3.1 Setting list](07_launch_and_configuration.md#31-setting-list)).

## 2. Joint state

The `/joint_states` topic is a [`sensor_msgs/JointState`](https://docs.ros.org/en/humble/p/sensor_msgs/msg/JointState.html) message that the standard `joint_state_broadcaster` publishes.

```bash
ros2 topic echo /joint_states --once
```

| Field | Type | Value |
|---|---|---|
| `name` | `string[]` | Joint names. A robot hand has 21 per hand including the passive `joint4`, with `{side}_` in front, as in `left_thumb_joint0` |
| `position` | `float64[]` | Angle [rad] |
| `velocity` | `float64[]` | Angular velocity [rad/s] |
| `effort` | `float64[]` | Joint torque [N·m] |

- The array order is decided by `joint_state_broadcaster`, and joints of other robots may also be included. Read a value at the same index as its `name`.

> [!IMPORTANT]
> The `effort` field is estimated from the actuator current and does not include losses or friction. `joint4` is NaN.

## 3. Hand state

The [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) message of the `hand_state` topic
collects the observations of one robot hand in one message, and `HandStateBroadcaster` publishes it.

Read the joint, actuator and tactile observations once.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once
```

| Field | Type | Description |
|---|---|---|
| `header.stamp` | [`builtin_interfaces/Time`](https://docs.ros.org/en/humble/p/builtin_interfaces/msg/Time.html) | Time at which the SDK observed the robot hand |
| `actuators` | [`aidin_hand2_msgs/ActuatorState`](../../aidin_hand2_msgs/msg/ActuatorState.msg) | Position, velocity and current of each actuator ([10.3.1 Actuators and joints](#31-actuators-and-joints)) |
| `joints` | [`aidin_hand2_msgs/JointState`](../../aidin_hand2_msgs/msg/JointState.msg) | Angle, angular velocity and estimated torque of each joint ([10.3.1 Actuators and joints](#31-actuators-and-joints)) |
| `tactile_thumb`, `tactile_index`, `tactile_middle`, `tactile_ring`, `tactile_baby` | `int32[]` | Raw taxel values of each finger. Length 17 ([11. Tactile sensors](11_tactile_sensors.md)) |
| `tactile_palm` | `int32[]` | Raw taxel values of the palm. Length 58 |
| `commanded` | [`aidin_hand2_msgs/CommandedState`](../../aidin_hand2_msgs/msg/CommandedState.msg) | The command that controlled the robot hand in this cycle and the values sent to the actuators ([10.3.2 Commanded state](#32-commanded-state)) |

- If the `lifecycle` value is `Faulted`, there are no new observations, so the `header.stamp` field and the observation fields stay at the last observation. Check the state of the
  robot hand with the `lifecycle` field of [8.3 Diagnostics](08_hand_operation.md#3-diagnostics).

### 3.1 Actuators and joints

The `actuators` field holds the measured values of each actuator, and the `joints` field holds the actuator values that the kinematics moved into joint space.
The actuator arrays have 16 entries and the joint arrays have 21 entries including the passive `joint4`. Their order is in
[1.2 Joints and actuators](01_specification.md#2-joints-and-actuators).

| Field | Type | Unit |
|---|---|---|
| `actuators.position_count` | `int32[]` | encoder count |
| `actuators.velocity_rpm` | `int32[]` | rpm |
| `actuators.current_ma` | `int16[]` | mA |
| `joints.position_rad` | `float64[]` | rad |
| `joints.velocity_rad_s` | `float64[]` | rad/s |
| `joints.effort_nm` | `float64[]` | N·m |

> [!IMPORTANT]
> The `joints.effort_nm` field is the same estimate as the `effort` field of [10.2 Joint state](#2-joint-state). It does not include losses or
> friction, and `joint4` is NaN.

### 3.2 Commanded state

The `commanded` field contains the command that controlled the robot hand in this cycle and the values the SDK converted that command into and sent to the actuators.
The constant names are in the [`aidin_hand2_msgs/CommandedState`](../../aidin_hand2_msgs/msg/CommandedState.msg) message.

| Field | Type | Description |
|---|---|---|
| `command_mode` | `uint8` | Kind of the command that controlled the robot hand in this cycle ([9.1 Controller](09_commands.md#1-controller)) |
| `target` | `float64[]` | Target values of that command |
| `setpoint_mode` | `uint8` | Kind of the `setpoint` values |
| `setpoint` | `float64[]` | Values the command was converted into and sent to the actuators, in actuator order |
| `source` | `uint8` | What controlled the robot hand in this cycle |

#### 3.2.1 Control source (`source`)

The `source` field shows what controlled the robot hand in that cycle.

| `source` | Control source | Situation |
|---|---|---|
| `0` (`SOURCE_NONE`) | none | The `lifecycle` value is `Connected` or `Faulted` |
| `1` (`SOURCE_COMMAND`) | Received command | The `lifecycle` value is `Running`, homing has finished and a command has been received |
| `2` (`SOURCE_INTERNAL`) | SDK | A stop in progress, homing in progress, or holding the pose before homing |

In a cycle where the `source` value is not `1`, the `target` and `setpoint` fields are NaN.

#### 3.2.2 Command and setpoint (`target`, `setpoint`)

In a cycle where the `source` value is `1`, the following values are stored depending on the command controller that the command was published to.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/command/command_flow_dark.svg">
  <img src="../assets/command/command_flow.svg" alt="Kinds of target and setpoint for each command controller" width="900">
</picture>

| Command controller | `command_mode` | `target` | `setpoint_mode` | `setpoint` |
|---|---|---|---|---|
| joint position | `1` | Active joint angles projected into the [workspace limit](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/12_workspace_limits.md) [rad] | `1` actuator position | Actuator positions [encoder count] |
| joint impedance | `2` | Active joint angles projected into the workspace limit [rad] | `2` actuator effort | Actuator efforts [0.1% of the rated current] |
| actuator position | `3` | Actuator positions [encoder count] | `1` actuator position | Actuator positions [encoder count] |
| actuator effort | `4` | Actuator efforts [0.1% of the rated current] | `2` actuator effort | Actuator efforts [0.1% of the rated current] |
| idle | `0` | empty array | `2` actuator effort | all `0` |

- The `target` array follows the active joint order for a joint command and the actuator order otherwise.
- The rated current is 400 mA, and effort `1000` is 100%.

## 4. Applied settings

Check the effort limit, the controller settings and the workspace clamp applied in the SDK in the
[`aidin_hand2_msgs/ControllerConfig`](../../aidin_hand2_msgs/msg/ControllerConfig.msg) message that `ControllerConfigBroadcaster` publishes.

```bash
ros2 topic echo /left_controller_config_broadcaster/controller_config --once
```

- `ControllerConfigBroadcaster` publishes at 1 Hz, and at once when a setting value changes.
- The `header.stamp` field is the time of the cycle in which it was published.
- How to change the values is in [7.3 Controller settings](07_launch_and_configuration.md#3-controller-settings), and the array order is in
  [1.2 Joints and actuators](01_specification.md#2-joints-and-actuators).

| Field | Type | Description |
|---|---|---|
| `max_effort` | `float64[]` | Effort limit of each actuator, in units of 0.1% of the rated current (400 mA), in actuator order |
| `joint_position` | [`aidin_hand2_msgs/JointPositionConfig`](../../aidin_hand2_msgs/msg/JointPositionConfig.msg) | The `filter_enabled`, `cutoff_freq` [Hz] and `deadband` [rad] fields |
| `joint_impedance` | [`aidin_hand2_msgs/JointImpedanceConfig`](../../aidin_hand2_msgs/msg/JointImpedanceConfig.msg) | The `stiffness` (0 to 1) in active joint order, and the `filter_enabled` and `cutoff_freq` [Hz] fields |
| `workspace_clamp` | `uint8` | How a joint target outside the workspace limit is projected. `0` (`WORKSPACE_CLAMP_PRESERVE_FLEXION`), `1` (`WORKSPACE_CLAMP_NEAREST`) |
