[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/07_launch_and_configuration.md)

# Launch files and configuration

This document covers the arguments of the launch file that runs the robot hand and the controller settings. You set which hand runs on which CAN interface, the model,
the actuators not to use, the CPU affinity, automatic homing, the connection mode, the safety policies and the log level, and you save frequently used values in a file.
The controller configuration file is also covered here. First finish [6. First run](06_first_run.md).

This document covers the [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md) package. The examples use the left hand and
the CAN interface `can0`, and `{side}` is `left` or `right`. Keep `ros2 launch` running in one terminal, and run the
other commands in another terminal with the ROS 2 and workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).

## Contents

&nbsp;&nbsp;[**1. Launch files**](#1-launch-files)<br>
&nbsp;&nbsp;[**2. Arguments**](#2-arguments)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Argument list](#21-argument-list)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 How to set the arguments](#22-how-to-set-the-arguments)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.1 Command line](#221-command-line)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2.2 Argument file](#222-argument-file)<br>
&nbsp;&nbsp;[**3. Controller settings**](#3-controller-settings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Setting list](#31-setting-list)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 How to set the settings](#32-how-to-set-the-settings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.1 Controller file](#321-controller-file)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2.2 Change at run time](#322-change-at-run-time)

## 1. Launch files

The `aidin_hand2_bringup` package provides the following launch files.

| Launch file | Purpose | Documentation |
|---|---|---|
| `aidin_hand2.launch.py` | Runs the robot hand and the controllers | [7.2 Arguments](#2-arguments) |
| `aidin_hand2_mock.launch.py` | Runs with the mock hardware component and no robot hand | [12.2 Run](12_run_without_the_robot_hand.md#2-run) |
| `aidin_hand2_controllers.launch.py` | Spawns only the controllers into a controller_manager that is already running | [14.2 Add an include to a launch file](14_ros2_control_integration.md#2-add-an-include-to-a-launch-file) |

`aidin_hand2.launch.py` and `aidin_hand2_mock.launch.py` use the same node and controller names, so do not run them
together. Quit one before you run the other.

How to run the dashboard and which address it listens on are in [18.1 Run](18_dashboard.md#1-run).

## 2. Arguments

### 2.1 Argument list

An argument whose name contains `left` or `right` applies only to that hand, and the other arguments apply to both hands.

| Argument | Default | Description |
|---|---|---|
| `use_left_hand` | `true` | Runs the left hand. The hardware component is named `left_hand_control` |
| `use_right_hand` | `true` | Runs the right hand. The hardware component is named `right_hand_control` |
| `left_hand_interface` | `can0` | CAN interface of the left hand |
| `right_hand_interface` | `can1` | CAN interface of the right hand |
| `left_hand_model` | `gen2` | Model of the left hand, `gen2` or `gen2b` |
| `right_hand_model` | `gen2` | Model of the right hand, `gen2` or `gen2b` |
| `left_hand_disabled_actuators` | `""` | [Actuator indexes](01_specification.md#23-actuators) the left hand does not use. Separate them with commas without spaces, as in `7,8,9` |
| `right_hand_disabled_actuators` | `""` | [Actuator indexes](01_specification.md#23-actuators) the right hand does not use. Separate them with commas without spaces, as in `7,8,9` |
| `left_hand_cpu_affinity` | `-1` | CPU affinity of the control and communication loop of the left hand. `-1` leaves it unset |
| `right_hand_cpu_affinity` | `-1` | CPU affinity of the control and communication loop of the right hand. `-1` leaves it unset |
| `auto_home` | `true` | Starts homing when you run without finished homing or call the `~/run` service. [8.2.3 Home](08_hand_operation.md#23-home) |
| `connection_mode` | `tactile_included` | CAN frames the SDK uses. Set `tactile_included` for a robot hand with tactile sensors, `tactile_excluded` for a robot hand without tactile sensors or when you do not use the tactile values, and `tactile_only` to read only the tactile values without actuators |
| `actuator_safety_policy` | `safe` | Safety policy for actuator errors, one of `loose_safe`, `safe` and `strict_safe`. [8.4 Safety policy](08_hand_operation.md#4-safety-policy) |
| `tactile_safety_policy` | `loose_safe` | Safety policy for lost tactile frames, one of `loose_safe`, `safe` and `strict_safe`. [8.4 Safety policy](08_hand_operation.md#4-safety-policy) |
| `log_level` | `info` | Log level of `ros2_control_node` and the SDK, one of `debug`, `info`, `warn`, `error` and `fatal`. To change only one hand, put the hardware component name in front, as in `left_hand_control:=debug` |
| `controllers_file` | `""` | Path of the controller configuration file. If empty, the installed `controllers.yaml` is read. [7.3.2.1 Controller file](#321-controller-file) |
| `config` | `hand_bringup.yaml` | Path of the file that stores argument values. [7.2.2.2 Argument file](#222-argument-file) |

`ros2 launch --show-args` shows only the `config` argument, so see the table above for all arguments.

### 2.2 How to set the arguments

Append the arguments to the command as `key:=value`. You can write the values one by one, or set a file that collects the values with the `config` argument.
Set the controller configuration file with the `controllers_file` argument ([7.3.2.1 Controller file](#321-controller-file)). The arguments apply once when you run `aidin_hand2.launch.py`, so to
change a value, quit and run again.

If you give the same argument in several places, the place further left in the following order takes priority.

```text
key:=value in the command  ▸  argument file  ▸  default in the table of 2.1
```

#### 2.2.1 Command line

The following command lists every argument with its default value. Copy the command, change the values and run it.

> [!WARNING]
> When you run `aidin_hand2.launch.py`, the actuators are enabled and apply torque. The command below contains the default `auto_home:=true`,
> so if you run it as it is, the AIDIN Hand Gen2 moves to the hard stop right after the start. Clear the surroundings before you run it.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_left_hand:=true use_right_hand:=true \
  left_hand_interface:=can0 right_hand_interface:=can1 \
  left_hand_model:=gen2 right_hand_model:=gen2 \
  left_hand_disabled_actuators:="" right_hand_disabled_actuators:="" \
  left_hand_cpu_affinity:=-1 right_hand_cpu_affinity:=-1 \
  auto_home:=true \
  connection_mode:=tactile_included \
  actuator_safety_policy:=safe tactile_safety_policy:=loose_safe \
  log_level:=info \
  controllers_file:=""
```

Decide the following values yourself according to the connected robot hand and computer.

- `use_left_hand` and `use_right_hand`: set the hand that is not connected to `false`.
- `left_hand_interface` and `right_hand_interface`: the interface names and which hand is connected differ from computer to computer.
  Set them as you confirmed with `candump` in [4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link).
- `left_hand_model` and `right_hand_model`: `gen2b` is announced separately when the robot hand is delivered. Otherwise set `gen2`.
- `auto_home`: with `true`, the robot hand moves right after the start. To home it yourself, leave `false` and call the `~/home` action
  ([8.2.3 Home](08_hand_operation.md#23-home)).

Change the arguments that are not in the list above only when you need to. You can leave out an argument that equals its default, so the actual command contains only the changed values.
The following example runs only the left hand on `can0` without homing.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false
```

#### 2.2.2 Argument file

Write frequently used argument values in a file and set it with the `config` argument.

- If you do not give the `config` argument, `config/hand_bringup.yaml` of the `aidin_hand2_bringup` package is read. The values of the `hand_bringup.yaml` file
  equal the defaults in the table of [7.2.1 Argument list](#21-argument-list).
- A user file needs only the keys you change, and the defaults apply to the keys you leave out.

The following argument file runs only the left hand on `can0` without homing. The key names equal the argument names, and
you can choose the file name and location freely. This example saves it as `my_hand.yaml` in the home directory.

```yaml
use_right_hand: false
left_hand_interface: can0
auto_home: false
```

> [!WARNING]
> In the following cases `aidin_hand2.launch.py` runs without an error and ignores the values of the argument file. The default runs both hands with `auto_home=true`, so
> the robot hand may move right after the start.
>
> - If no file exists at the `config` path, the whole file is ignored. Write the path as an absolute path, and use `$HOME` because the shell does not
>   expand `~`.
> - If a key name differs from the argument names, that key is ignored.

Run with `my_hand.yaml`.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py config:=$HOME/my_hand.yaml
```

List the hardware components in another terminal.

```bash
ros2 control list_hardware_components
```

If only `left_hand_control` appears, the argument file is applied. If `right_hand_control` also appears, the file was not
read, so check the path.

## 3. Controller settings

The controller settings are in the controller file, and the controller_manager reads them when it starts. Among them, the parameters of the hardware node can
also be changed at run time.

### 3.1 Setting list

These are the blocks and keys of the controller file. The default file is
[aidin_hand2_bringup/config/controllers.yaml](../../aidin_hand2_bringup/config/controllers.yaml).

You cannot change the following values at run time.

| Block | Key | Type | Default | Description |
|---|---|---|---|---|
| `controller_manager` | `update_rate` | `int` | `500` | Rate of the controller_manager [Hz]. If it is lower than the control rate of the robot hand (500 Hz), commands reach the robot hand as step inputs |
| `controller_manager` | `lock_memory` | `bool` | commented out | Memory lock. To use it, remove the comment |
| `controller_manager` | `cpu_affinity` | `int` | commented out | CPU affinity. To use it, remove the comment and set a CPU different from the `{side}_hand_cpu_affinity` arguments |
| `joint_state_broadcaster` | `update_rate` | `int` | `100` | Publishing rate of the `/joint_states` topic [Hz] |
| `{side}_hand_state_broadcaster` | `update_rate` | `int` | `100` | Publishing rate of the `hand_state` topic [Hz] |
| `{side}_diagnostics_broadcaster` | `update_rate` | `int` | `20` | Publishing rate of the `hand_diagnostics` topic [Hz] |
| `{side}_*_controller` and `{side}_*_broadcaster` | `hand_model` | `string` | `"gen2"` | Model of the robot hand. Set the same value as the `{side}_hand_model` argument |

The following values are parameters of the hardware node `/{side}_hand_control`, which is in the `{side}_hand_control` block, and
you can change them at run time.

| Parameter | Type | Default | Allowed values | Description |
|---|---|---|---|---|
| `max_effort` | `double[]` | `1000.0` × 16 | `[0, 2000]` | Actuator effort limit, in units of 0.1% of the rated current (400 mA), so `1000` is 400 mA. It applies to every command controller |
| `joint_position.filter_enabled` | `bool` | `true` | `true`, `false` | With `false`, the filter and deadband of the command are skipped |
| `joint_position.cutoff_freq` | `double` | `10.0` | `0` or more | Cutoff frequency of the command filter [Hz]. With `0`, the filter is skipped |
| `joint_position.deadband` | `double` | `0.000873` | `0` or more | Target deadband [rad]. With `0`, it is skipped |
| `joint_impedance.stiffness` | `double[]` | `0.8` × 16 | `[0, 1]` | Stiffness of each active joint. `1` is the maximum |
| `joint_impedance.filter_enabled` | `bool` | `true` | `true`, `false` | With `false`, the filter of the command is skipped |
| `joint_impedance.cutoff_freq` | `double` | `10.0` | `0` or more | Cutoff frequency of the command filter [Hz]. With `0`, the filter is skipped |
| `workspace_clamp` | `string` | `nearest` | `nearest`, `preserve_flexion` | How a joint target outside the workspace limit is projected into the limit. `nearest` projects to the nearest boundary point, and `preserve_flexion` keeps the commanded flexion angle and reduces the abduction angle to the boundary. It applies to the joint position and joint impedance controllers |

- An array parameter with 1 value applies the same value to all 16 entries, and one with 16 values applies a different value to each entry. The `max_effort` parameter follows the
  actuator order, and the `stiffness` parameter follows the active joint order ([1.2 Joints and actuators](01_specification.md#2-joints-and-actuators)).
- Write a decimal point in a `double` value (`1000.0` instead of `1000`). Only finite values are allowed.

### 3.2 How to set the settings

You set every value in the controller file, and you can also change the parameters of the hardware node at run time with `ros2 param set`.

#### 3.2.1 Controller file

Copy the default file, edit it and set it with the `controllers_file` argument. The following example copies it to `my_controllers.yaml` in the home directory.

```bash
cp $(ros2 pkg prefix --share aidin_hand2_bringup)/config/controllers.yaml $HOME/my_controllers.yaml
```

Set the path of the edited file with the `controllers_file` argument, and write it as an absolute path.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  controllers_file:=$HOME/my_controllers.yaml
```

When you write it in the argument file ([7.2.2.2 Argument file](#222-argument-file)), use the key of the same name. A YAML file cannot use `$HOME` or
`~`, so write the full path.

```yaml
controllers_file: /home/user/my_controllers.yaml
```

#### 3.2.2 Change at run time

Change the parameters of the hardware node with `ros2 param set`. The following examples change each parameter. Run only the lines you need.

```bash
ros2 param set /left_hand_control max_effort "[800.0]"
ros2 param set /left_hand_control joint_position.filter_enabled false
ros2 param set /left_hand_control joint_position.cutoff_freq 5.0
ros2 param set /left_hand_control joint_position.deadband 0.001
ros2 param set /left_hand_control joint_impedance.stiffness "[0.5]"
ros2 param set /left_hand_control joint_impedance.filter_enabled false
ros2 param set /left_hand_control joint_impedance.cutoff_freq 5.0
ros2 param set /left_hand_control workspace_clamp preserve_flexion
```

To give an array parameter a different value for each entry, write all 16. The following example keeps the 4 thumb actuators at `1000.0` and
lowers the rest to `800.0`.

```bash
ros2 param set /left_hand_control max_effort \
  "[1000.0, 1000.0, 1000.0, 1000.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0,
     800.0,  800.0,  800.0]"
```

Read the current value with `ros2 param get`.

```bash
ros2 param get /left_hand_control max_effort
```

- A changed value applies from the next control cycle. You can change it while the robot hand is stopped, it stays after `~/clear_fault`, and it returns to the value of the controller file when you
  run `ros2 launch` again.
- If the hardware node rejects a value, `ros2 param set` prints the reason after `Setting parameter failed:` and no value changes.
- Check the values applied in the SDK in [10.4 Applied settings](10_state.md#4-applied-settings).
