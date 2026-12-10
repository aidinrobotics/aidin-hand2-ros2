[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/08_hand_operation.md)

# Operating state control

This document explains how to check the state of a running robot hand, start and stop control, home it, and recover from a fault.
First finish [6. First run](06_first_run.md).

This document covers the packages [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md), [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md) and [`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.md).
The examples use the left hand and the default node names, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. Lifecycle**](#1-lifecycle)<br>
&nbsp;&nbsp;[**2. Services and actions**](#2-services-and-actions)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Run](#21-run)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Stop](#22-stop)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Home](#23-home)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 Clear fault](#24-clear-fault)<br>
&nbsp;&nbsp;[**3. Diagnostics**](#3-diagnostics)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Actuator state](#31-actuator-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Communication state](#32-communication-state)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 Control and communication loop](#33-control-and-communication-loop)<br>
&nbsp;&nbsp;[**4. Safety policy**](#4-safety-policy)<br>
&nbsp;&nbsp;[**5. Faulted and recovery**](#5-faulted-and-recovery)

> [!IMPORTANT]
> The examples in this document assume the left hand is running with the following command. Keep `ros2 launch` running in this terminal, and run the
> other commands in another terminal with the ROS 2 and workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Lifecycle

The `lifecycle` field of the `hand_diagnostics` topic is the value with which the SDK reports the current state of the robot hand. The values are the `LIFECYCLE_*` constants
of the [`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) message.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/lifecycle/lifecycle_dark.svg">
  <img src="../assets/lifecycle/lifecycle.svg" alt="AIDIN Hand Gen2 ROS 2 lifecycle">
</picture>

| Value | State | Meaning | Next action |
|---|---|---|---|
| `0` | `Disconnected` | Not connected | Check the connection result in the `ros2 launch` terminal ([17.3 Run](17_troubleshooting.md#3-run)) |
| `1` | `Connected` | The SDK only receives data from the robot hand and sends nothing, and the actuators have no torque | Call the `~/run` service ([8.2.1 Run](#21-run)) |
| `2` | `Running` | The SDK has confirmed that the actuators are enabled and sends commands | Publish a command after homing finishes |
| `3` | `Faulted` | The SDK stopped communication and control because of an error | Recover as in [8.5 Faulted and recovery](#5-faulted-and-recovery) |

When you run `aidin_hand2.launch.py`, the hardware component connects to the robot hand when it is configured and enters the `Connected` state,
and it starts control when it is activated and enters the `Running` state. If the `auto_home` launch argument is `true`, homing starts next
([8.2.3 Home](#23-home)). The `active` state that the `ros2 control` commands show differs from the `lifecycle` value. The hardware component starts control
when it becomes `active` and stays `active` even if control stops later because of `~/stop` or a fault, so check whether the robot hand is under control with the
`lifecycle` value. The conditions under which you can publish a command are in [9.3 Command message](09_commands.md#3-command-message).

## 2. Services and actions

| Name | Kind | State in which you can call it | State after success | Section |
|---|---|---|---|---|
| `/{side}_hand_control/run` | service | `Connected` | `Running` | [8.2.1 Run](#21-run) |
| `/{side}_hand_control/stop` | service | `Running` | `Connected` | [8.2.2 Stop](#22-stop) |
| `/{side}_hand_control/home` | action | `Connected`, `Running` | `Running` | [8.2.3 Home](#23-home) |
| `/{side}_hand_control/clear_fault` | service | `Connected`, `Faulted` | `Connected` | [8.2.4 Clear fault](#24-clear-fault) |

All services are of type [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html), and each responds after it
confirms the requested operation. If the `success` value of the response is `True`, the call succeeded. If it failed, the `message` value gives the reason with an error code, as in
`[left] [E206] cannot clear fault: running`. The action for each error code
is in [16. Error messages and actions](16_error_messages.md).

When the `lifecycle` value is `Faulted`, only the `~/clear_fault` service is accepted. The `~/run` and `~/stop` services and the `~/home` action are
rejected with the error code of the cause that put the robot hand in `Faulted` ([16.1.3 Calls rejected in Faulted](16_error_messages.md#13-calls-rejected-in-faulted)).

### 2.1 Run

Starts control. On success, the `lifecycle` value becomes `Running`. If the `lifecycle` value is already `Running`, the call
succeeds immediately without a state transition.

```bash
ros2 service call /left_hand_control/run std_srvs/srv/Trigger
```

If the `auto_home` launch argument is `true` and the `homing_state` value is not `Succeeded`, the `~/run` service also does the homing and
responds after homing ends.

### 2.2 Stop

Stops control and turns off the actuator torque. On success, the `lifecycle` value becomes `Connected`. If the `lifecycle` value is already
`Connected`, the call succeeds immediately without a state transition. If you call it during homing, it stops the homing.

```bash
ros2 service call /left_hand_control/stop std_srvs/srv/Trigger
```

If you call the `~/stop` service while the `~/run` service, the `~/home` action or the `~/clear_fault` service is waiting, the waiting
call fails. The service returns `success` with the value `False`, the action ends with `ABORTED`, and the `message` field starts like
`[left] cannot home hand: interrupted by a stop request`. It carries no error code. If the `~/run` service or the `~/home` action
is cut short, the `lifecycle` value becomes `Connected`, and if `~/clear_fault` is cut short, the state stays as it was when you called it (`Connected` or `Faulted`).
If necessary, make the same call again after the `~/stop` service finishes.

The following actions do not stop the robot hand. To stop it, call the `~/stop` service.

| Action | Result |
|---|---|
| Quit the publisher that was publishing commands | The robot hand keeps the last command |
| Deactivate all command controllers | The actuators stay enabled and receive effort `0` |
| Quit `ros2 launch` with `Ctrl-C` | The SDK requests a stop, but a failure appears only in the log |
| `SIGKILL`, closing the terminal, network disconnection | The stop is not confirmed |

> [!WARNING]
> If the `~/stop` service cannot confirm the stop, the `message` value of the response contains E402 or E505, and the `lifecycle` value becomes `Faulted`.
> The robot hand may keep the last command, so cut the power of the robot hand in this case
> ([16.5 E4xx Communication](16_error_messages.md#5-e4xx-communication)).

### 2.3 Home

Starts homing and waits until it ends. Homing pushes each finger to its hard stop and sets that position as the origin.
No command is applied until the `homing_state` value becomes `Succeeded`. If you call it in the `Connected` state,
homing enables the actuators and the robot hand enters the `Running` state, and once homing succeeds commands are applied without calling the `~/run` service.

> [!WARNING]
> If a finger is blocked and cannot extend fully, the SDK recognizes the blocked point as the hard stop, and the `homing_state` value
> becomes `Succeeded` with a shifted origin. Clear the surroundings before homing and do not touch the robot hand until it finishes.

The `~/home` action is of type [`aidin_hand2_msgs/action/Home`](../../aidin_hand2_msgs/action/Home.action). The following
command starts homing and prints the progress.

```bash
ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
```

During homing, the `homing_state` value `2` (`HOMING_IN_PROGRESS`) is printed in the feedback, and when it ends, the following line is printed
together with the result.

| Last line | Result | Next action |
|---|---|---|
| `Goal finished with status: SUCCEEDED` | `success: true` | Publish a command |
| `Goal finished with status: ABORTED` | `success: false`, the reason for the failure in `message` and `error_code` | Follow the action for E504 in [16.6 E5xx Actuator](16_error_messages.md#6-e5xx-actuator), then call it again |

A goal you request while another `~/home` goal is in progress is rejected. A cancel request of the action is also rejected, so to stop homing, call the `~/stop`
service ([8.2.2 Stop](#22-stop)). The goal of the stopped homing ends with `ABORTED`.

If the `auto_home` launch argument is `true` (the default), homing starts automatically when you run without finished homing or call the `~/run` service.
Check the progress in this case with the `homing_state` field.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --field homing_state
```

| Value | State | Next action |
|---|---|---|
| `0` | `NotRun` | Call the `~/home` action |
| `1` | `Succeeded` | Publish a command |
| `2` | `InProgress` | Wait |
| `3` | `Failed` | Check the failed step in the `[E504]` line of the `ros2 launch` terminal, follow the action in [16.6 E5xx Actuator](16_error_messages.md#6-e5xx-actuator), then home again |

### 2.4 Clear fault

If you call it in the `Faulted` state, it reconnects communication and clears the actuator errors. On success, the `lifecycle` value becomes
`Connected` and the `homing_state` value becomes `NotRun`, so to control again, call the `~/run` service and home again
([8.5 Faulted and recovery](#5-faulted-and-recovery)).

```bash
ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger
```

If you call it in the `Connected` state, it clears only the actuator errors and keeps the connection, and it does not change the `homing_state` value.
Clear the actuator errors this way when the `~/run` service was rejected with `E502`.

## 3. Diagnostics

Read the state and the fault cause of the robot hand from the [`aidin_hand2_msgs/Diagnostics`](../../aidin_hand2_msgs/msg/Diagnostics.msg) message of the
`hand_diagnostics` topic. `left_diagnostics_broadcaster` publishes it at 20 Hz.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once
```

While control works normally, each field has the value in the expected value column. If a value differs, see the section in the right column.

| Field | Type | Meaning | Expected value | Where to look if it differs |
|---|---|---|---|---|
| `alert` | `uint8` | Summary of the fields below by the SDK. `0` (`ALERT_NONE`), `1` (`ALERT_WARN`), `2` (`ALERT_ERROR`) | `0` | the rows below |
| `lifecycle` | `uint8` | State of the robot hand | `2` (`Running`) | [8.1 Lifecycle](#1-lifecycle) |
| `homing_state` | `uint8` | Homing progress | `1` (`Succeeded`) | [8.2.3 Home](#23-home) |
| `error_code` | `uint16` | Error code of the cause that put the robot hand in `Faulted`. `0` if not `Faulted` | `0` | [8.5 Faulted and recovery](#5-faulted-and-recovery) |
| `actuator_health` | `ActuatorHealth[]` | State of each actuator | `issue` and `actuator_error_code` both `0` | [8.3.1 Actuator state](#31-actuator-state) |
| `comms_health` | `CommsHealth` | Receive and transmit state of each frame | all `1` (`COMMS_OK`) | [8.3.2 Communication state](#32-communication-state) |
| `loop_health` | `LoopHealth` | State of the control and communication loop | `period_ms` near 2 ms | [8.3.3 Control and communication loop](#33-control-and-communication-loop) |
| `rejected_command_count` | `uint64` | Number of commands rejected because the target has NaN, Inf or an out-of-range value | not increasing | [16.2 E1xx Arguments and settings](16_error_messages.md#2-e1xx-arguments-and-settings) |

The `alert` value is not `0` in the following cases.

- `1` (`ALERT_WARN`): an actuator reports an error without an `issue`, tactile frames are lost, or the control and communication loop
  misses the control period
- `2` (`ALERT_ERROR`): the `lifecycle` value is `Faulted`, an actuator has an `issue`, actuator frames or transmission are
  lost, or an actuator is not enabled in the `Running` state

### 3.1 Actuator state

The `actuator_health` field contains one [`aidin_hand2_msgs/ActuatorHealth`](../../aidin_hand2_msgs/msg/ActuatorHealth.msg) for each actuator,
in the same order as the actuator array of [1.2.3 Actuators](01_specification.md#23-actuators).

| Field | Type | Meaning |
|---|---|---|
| `enabled` | `bool` | Whether the actuator is enabled. `false` is normal unless the robot hand is `Running` |
| `issue` | `uint8` | The problem the SDK recorded for that actuator. The values are the `ISSUE_*` constants ([16.9.2 Actuator issue](16_error_messages.md#92-actuator-issue)) |
| `actuator_error_code` | `uint16` | Code of the error the actuator reports now. `0` if there is no error ([16.9.1 Actuator error code](16_error_messages.md#91-actuator-error-code)) |

An actuator that reports an error or is not enabled is excluded from applying commands. The SDK sends that actuator its measured position as the position and
`0` as the effort. When the robot hand enters `Faulted` depends on the `actuator_safety_policy` launch argument
([8.4 Safety policy](#4-safety-policy)).

### 3.2 Communication state

The `comms_health` field ([`aidin_hand2_msgs/CommsHealth`](../../aidin_hand2_msgs/msg/CommsHealth.msg)) contains the state and the interval
of each frame received from the robot hand and each frame transmitted to it. The arrays follow this frame order.

| Array | Index | Frame |
|---|---|---|
| `receive_*` | 0~3 | actuator `position`, `velocity`, `current`, `status` |
| `receive_*` | 4~8 | finger tactile `thumb`, `index`, `middle`, `ring`, `baby` |
| `receive_*` | 9~11 | palm tactile `palm1_upper`, `palm1_lower`, `palm2` |
| `transmit_*` | 0 | actuator command `command` |

| Field | Type | Meaning |
|---|---|---|
| `receive_status` | `uint8[]` | State of each receive frame |
| `receive_interval_ms` | `float32[]` | Interval between the last two receptions [ms]. NaN if the state is not `1` (`COMMS_OK`) |
| `transmit_status` | `uint8[]` | State of each transmit frame |
| `transmit_interval_ms` | `float32[]` | Interval between the last two transmissions [ms]. NaN if the state is not `1` (`COMMS_OK`) |

| Value | State | Meaning |
|---|---|---|
| `0` | `COMMS_INACTIVE` | A frame not received since the connection, or a frame not transmitted because the robot hand is not `Running` |
| `1` | `COMMS_OK` | Normal |
| `2` | `COMMS_LOST` | A receive frame has not arrived for more than 100 ms |
| `3` | `COMMS_FAILED` | Transmission failed and the robot hand entered `Faulted` (E404) |

When normal, the interval is near 2 ms for actuator frames and near 10 ms for tactile frames. If actuator frames do not arrive for 100 ms,
the `lifecycle` value becomes `Faulted`. If tactile frames are lost, the SDK logs a warning, and if the `tactile_safety_policy` launch argument is `strict_safe` and the robot hand is `Running`,
the `lifecycle` value becomes `Faulted`.

### 3.3 Control and communication loop

The `loop_health` field ([`aidin_hand2_msgs/LoopHealth`](../../aidin_hand2_msgs/msg/LoopHealth.msg)) is the state of the control and communication loop of the
SDK.

| Field | Type | Meaning |
|---|---|---|
| `cycles` | `uint64` | Number of cycles the control and communication loop has run |
| `deadline_misses` | `uint64` | Number of cycles whose computation time exceeded the control period (2 ms) |
| `period_ms` | `float64` | Average interval between cycle starts over the last 1 s [ms] |
| `compute_ms` | `float64` | Computation time of the last cycle [ms] |

If the `deadline_misses` value keeps growing, check [3. Real-time setup](03_real_time_kernel_setup.md) and the `rt_cpu_affinity` launch
argument ([7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list)).

## 4. Safety policy

The `actuator_safety_policy` launch argument sets the safety policy for actuator errors, and the `tactile_safety_policy` launch argument sets the safety policy for
lost tactile frames. Both arguments apply to both hands. The default is `safe` for `actuator_safety_policy` and `loose_safe` for
`tactile_safety_policy`, and the results for each value are as follows.

| Value | `actuator_safety_policy` | `tactile_safety_policy` |
|---|---|---|
| `safe` | Rejects `~/run` and `~/home` if an actuator has an error, and switches to `Faulted` if an actuator error occurs for the 3rd time in `Running` or is not cleared within 100 ms. `UnderVoltageError` is excluded from the count | Rejects `~/run` and `~/home` while tactile frames are lost |
| `strict_safe` | Same as `safe`, and `UnderVoltageError` is also counted | Same as `safe`, and switches to `Faulted` if tactile frames are lost in `Running` |
| `loose_safe` | Keeps running even with an actuator error | Does not wait for tactile frames |

> [!WARNING]
> If `actuator_safety_policy` is `loose_safe`, the robot hand does not stop even if actuator errors repeat. Use it only for development and hardware
> checks. The SDK logs a warning when it connects.

The following example runs a left hand so that `~/run` and `~/home` are rejected while tactile frames are lost.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  use_right_hand:=false left_hand_interface:=can0 auto_home:=false \
  tactile_safety_policy:=safe
```

If you do not use the tactile values, you can also run with `connection_mode:=tactile_excluded` ([7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list)).

## 5. Faulted and recovery

When the SDK detects lost communication, a failed stop or repeated actuator errors, the `lifecycle` value becomes `Faulted` and the SDK stops control.
The SDK does not clear the `Faulted` state by itself.

> [!WARNING]
> If a communication error puts the robot hand in `Faulted`, the SDK cannot send a stop, so the robot hand may keep the last command.

Recover in the following order.

1. Check the error code of the cause. Read the `error_code` field.

   ```bash
   ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field error_code
   ```

   `403` means E403. The `ros2 launch` terminal also keeps a line with the error code in the following form.

   ```text
   [ros2_control_node-1] [FATAL] [<time>] [left_hand_control]: [E403] communication lost (no <frames>)
   ```

   Follow the action for the error code you found in [16. Error messages and actions](16_error_messages.md).

2. Clear the fault ([8.2.4 Clear fault](#24-clear-fault)).

   ```bash
   ros2 service call /left_hand_control/clear_fault std_srvs/srv/Trigger
   ```

3. Start control. If the `auto_home` launch argument is `true`, homing starts next, so check the surroundings before you call it.

   ```bash
   ros2 service call /left_hand_control/run std_srvs/srv/Trigger
   ```

4. If the `auto_home` launch argument is `false`, home with the `~/home` action ([8.2.3 Home](#23-home)).

   ```bash
   ros2 action send_goal --feedback /left_hand_control/home aidin_hand2_msgs/action/Home "{}"
   ```

If the `~/clear_fault` service fails, the error code of the failure becomes the new `error_code` value and the robot hand stays in `Faulted`. Resolve the cause
and call it again. `max_effort`, the controller settings and the tactile bias stay after recovery.
