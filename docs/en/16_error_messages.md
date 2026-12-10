[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/16_error_messages.md)

# Error messages and actions

This document helps you find the cause and the action from the error code (such as `E401`) attached to service responses and logs. Build, run and controller
problems without an error code are in [17. Troubleshooting](17_troubleshooting.md). The calls allowed in each state and the recovery order are in
[8. Operating state control](08_hand_operation.md).

The examples use the left hand and the default node names, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. How to read the messages**](#1-how-to-read-the-messages)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Message format](#11-message-format)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Error code ranges](#12-error-code-ranges)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Calls rejected in Faulted](#13-calls-rejected-in-faulted)<br>
&nbsp;&nbsp;[**2. E1xx Arguments and settings**](#2-e1xx-arguments-and-settings)<br>
&nbsp;&nbsp;[**3. E2xx Call order**](#3-e2xx-call-order)<br>
&nbsp;&nbsp;[**4. E3xx CAN setup**](#4-e3xx-can-setup)<br>
&nbsp;&nbsp;[**5. E4xx Communication**](#5-e4xx-communication)<br>
&nbsp;&nbsp;[**6. E5xx Actuator**](#6-e5xx-actuator)<br>
&nbsp;&nbsp;[**7. E6xx Control and communication loop**](#7-e6xx-control-and-communication-loop)<br>
&nbsp;&nbsp;[**8. E9xx Unexpected errors**](#8-e9xx-unexpected-errors)<br>
&nbsp;&nbsp;[**9. Actuator error codes and issues**](#9-actuator-error-codes-and-issues)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[9.1 Actuator error code](#91-actuator-error-code)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[9.2 Actuator issue](#92-actuator-issue)

## 1. How to read the messages

### 1.1 Message format

A message with an error code has one of the following two shapes.

```text
[<side>] [E<code>] cannot <action>: <reason> (<detail>)    service response, ~/home result, log of a failed configure or activate
[E<code>] <event> (<detail>)                               line the SDK writes to the log
```

| Where it appears | Content |
|---|---|
| Response of the `~/run`, `~/stop`, `~/clear_fault` and `~/get_tactile_bias` services | The `success` value is `False` and the `message` value has the first shape |
| Result of the `~/home` action | The `success` value is `false`, the `message` value has the first shape, and the `error_code` value is the number of the error code |
| Response of the `~/set_tactile_bias` and `~/reset_tactile_bias` services | The `success` value is `False`. The cause is logged in the second shape |
| The `ros2 launch` terminal and the `/rosout` topic | A failed configure (connect) or activate (start of control) of the hardware component has the first shape, and a line the SDK writes has the second shape |
| The `error_code` field of the `hand_diagnostics` topic | The error code of the cause that put the robot hand in `Faulted`. `0` if not `Faulted` |

The logger name in the log is the name of the hardware component (`left_hand_control` or `right_hand_control`), so you can also tell which robot hand a line the SDK writes belongs to
by the logger name.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E305] cannot connect hand: CAN interface 'can0' is down
[ros2_control_node-1] [FATAL] [<time>] [left_hand_control]: [E403] communication lost (no <frames>)
```

- The messages for each error code below leave out `[<side>]` and start with the error code.
- Each error code lists the cause, the state and the action, and if they differ by call, they are split like "if the `~/stop` service fails".
- If the SDK repeats the same rejection, a line with the same error code is written only once every 10 s, and the number of lines not written in between is
  appended as `(<n> more since the last line)`.

### 1.2 Error code ranges

The hundreds digit shows where to look for the cause.

| Error code | Where to look |
|---|---|
| E1xx | An error in a launch argument or a command value |
| E2xx | Call order. A call that the current lifecycle does not allow |
| E3xx | CAN setup of the PC. Failure to open the CAN interface |
| E4xx | Communication. Receiving data from the robot hand stopped or transmission failed |
| E5xx | Actuator. No response, a reported error, or failure to reach the requested state |
| E6xx | Control and communication loop of the SDK |
| E9xx | Unexpected error. Internal SDK error |

If the action for an error code does not solve it or the same error repeats, attach the [17.1 Log](17_troubleshooting.md#1-log) and
contact us. For an error code marked as an internal SDK error and for an error code that is not in this document, contact us right away.

### 1.3 Calls rejected in Faulted

When the `lifecycle` field is `3` (`Faulted`), among the calls to the hardware node only the `~/clear_fault` service is accepted. The `~/run` and `~/stop`
services and the `~/home` action are rejected with the error code of the event that put the robot hand in `Faulted`. The `~/set_tactile_bias` and
`~/reset_tactile_bias` services are also rejected, and the same message is logged. The `~/get_tactile_bias` service responds even in the `Faulted`
state.

```text
[E<code>] cannot <action>: hand faulted (<event>)
```

- Cause: the error code and the text in parentheses are the event that put the robot hand in `Faulted`. The same error code is in the `error_code` field of the `hand_diagnostics` topic
- State: stays `Faulted`
- Action: follow the action for the `E<code>` error code, and then call the `~/clear_fault` service as in [8.5 Faulted and recovery](08_hand_operation.md#5-faulted-and-recovery)

| `<event>` | Error code |
|---|---|
| `another master commanding this hand` | [E307](#4-e3xx-can-setup) |
| `stop not confirmed` | [E402](#5-e4xx-communication) |
| `communication lost` | [E403](#5-e4xx-communication) |
| `CAN TX failed` | [E404](#5-e4xx-communication) |
| `stop timed out` | [E505](#6-e5xx-actuator) |
| `actuator errors not cleared: <list>` | [E506](#6-e5xx-actuator) |
| `actuator error limit reached: <list>` | [E507](#6-e5xx-actuator) |
| `control loop terminated` | [E602](#7-e6xx-control-and-communication-loop) |
| `fault clear failed` | The error code of the failed `~/clear_fault` service (E3xx, E401, E501 and so on) |

`<list>` is the actuator indexes and error names joined with commas, as in `2 OverCurrentError`. In a `Faulted` state whose cause was not
recorded, the call is rejected with E902 and `hand faulted` without parentheses. E902 is an internal SDK error.

> [!WARNING]
> In the `Faulted` state the `~/stop` service is also rejected. If the robot hand is moving, cut the power.

## 2. E1xx Arguments and settings

A call that fails with E1xx does not change the state. Fix the launch argument or the command value and run or call again.

---

```text
[E104] cannot run hand: connection mode is tactile only
[E104] cannot home hand: connection mode is tactile only
```

- Cause: you called the `~/run` service or the `~/home` action on a robot hand whose `connection_mode` launch argument is `tactile_only`
- Action: to control the actuators, set the `connection_mode` launch argument to `tactile_included` or `tactile_excluded` and run `ros2 launch` again ([7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list))

```text
[E111] cannot connect hand: hand_model is <configured>, the hand reports <reported>
```

- Cause: the model the robot hand reports differs from the `{side}_hand_model` launch argument
- State: the configure of the hardware component fails and the connection is closed
- Action: set the `{side}_hand_model` launch argument to the model of the robot hand (`gen2` or `gen2b`) and run `ros2 launch` again

```text
[E112] cannot set command: target contains NaN/Inf or a value out of range
```

- Cause: you published a command value outside the `int32` range to `{side}_actuator_position_controller`
- State: that command is not applied and the previous command keeps being sent. The `rejected_command_count` field of the `hand_diagnostics` topic grows by 1, and the log line is at warn level
- Action: publish command values within the `int32` range ([9.3 Command message](09_commands.md#3-command-message))

## 3. E2xx Call order

These are calls that you cannot make in the current state. A call that fails with E2xx does not change the state. Check the current lifecycle with the
`lifecycle` field of the `hand_diagnostics` topic, and see the table in
[8.2 Services and actions](08_hand_operation.md#2-services-and-actions) for the calls allowed in each state.

---

```text
[E206] cannot clear fault: running
```

- Cause: you called the `~/clear_fault` service in the `Running` state
- Action: call it after the `~/stop` service brings the robot hand to `Connected`

## 4. E3xx CAN setup

E3xx appears when the configure of the hardware component or the `~/clear_fault` service called in the `Faulted` state cannot open the CAN
interface. E307 also appears for the `~/run` service, the `~/home` action and while commands are being sent, and it is described separately in its own entry.

- If the configure fails: it is logged as ERROR in the `ros2 launch` terminal and the hardware component does not become `active`. Resolve the cause
  and run `ros2 launch` again ([17.3.2 Hardware component does not become active](17_troubleshooting.md#32-hardware-component-does-not-become-active)).
- If the `~/clear_fault` service fails: the robot hand stays in `Faulted` with this error code as the cause, and the message starts with `cannot clear fault`.
  Resolve the cause and call the `~/clear_fault` service again. The `~/clear_fault` service reconnects with the interface name you gave when you ran.

---

```text
[E301] cannot connect hand: CAN interface '<name>' not found
```

- Cause: there is no network interface named `<name>`. The name is wrong or the USB to CAN FD adapter is not connected
- Action: check the name with `ip link`, give that name in the `{side}_hand_interface` launch argument and run `ros2 launch` again. The same applies if the name changed because you reconnected the adapter ([17.3.2 Hardware component does not become active](17_troubleshooting.md#32-hardware-component-does-not-become-active))

```text
[E302] cannot connect hand: permission denied opening CAN socket on '<name>'
```

- Cause: the OS does not allow the CAN socket to be opened. Opening a CAN socket needs no root permission, so the environment that runs the process (a container or a security policy such as AppArmor or SELinux) blocks it
- Action: check that the run environment allows CAN sockets

```text
[E303] cannot connect hand: CAN not supported by the kernel
```

- Cause: the CAN modules of the kernel (`can`, `can_raw`) could not be loaded
- Action: run `sudo modprobe can can_raw`. For a self-built kernel, check `CONFIG_CAN` and `CONFIG_CAN_RAW` in [3.2.5 Configure the kernel](03_real_time_kernel_setup.md#25-configure-the-kernel)

```text
[E304] cannot connect hand: kernel or interface '<name>' is not configured for CAN-FD (CAN_RAW_FD_FRAMES)
```

- Cause: the kernel does not allow the CAN FD option of the CAN socket (`CAN_RAW_FD_FRAMES`)
- Action: check with the commands of [4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link) that the interface is set to CAN FD (`<FD>`)

```text
[E305] cannot connect hand: CAN interface '<name>' is down
```

- Cause: the interface is in the DOWN state
- Action: bring the interface to the `up` state with the procedure of [4.1.3 Bring up that interface](04_can_fd_setup.md#13-bring-up-that-interface)

```text
[E306] cannot connect hand: CAN interface '<name>' could not be opened (<reason>)
```

- Cause: the interface could not be opened for a reason other than E301 to E305. `<reason>` is the error description the OS returned
- Action: bring the interface to the `up` state again with the procedure of [4.1.3 Bring up that interface](04_can_fd_setup.md#13-bring-up-that-interface)

```text
[E307] cannot connect hand: another master is commanding this hand on <name>
[E307] cannot run hand: another master is commanding this hand on <name>
[E307] cannot home hand: another master is commanding this hand on <name>
```

- Cause: another program is sending commands to this robot hand. It may be a program on the same computer or another computer on the same CAN bus. The `~/run` service and the `~/home` action are rejected if a command from another program arrived within the last 150 ms
- State: the `lifecycle` value stays as it was before the call
- Action: quit the other program and run `ros2 launch` again or repeat the failed call

```text
[E307] hand faulted (another master commanding this hand)
```

- Cause: a command from another program arrived while the SDK was sending commands to this robot hand (in the `Running` state, during homing, during a stop or while clearing a fault). This line is the FATAL line the SDK writes to the log at that moment
- State: the robot hand becomes `Faulted` and the `error_code` field value is `307`. The `~/home`, `~/stop` and `~/clear_fault` calls that were waiting for a result return a message that starts with the name of their own operation, such as `cannot home hand: hand faulted (another master commanding this hand)`
- Action: quit the other program and call the `~/clear_fault` service

## 5. E4xx Communication

E4xx means that the communication between the PC and the robot hand was lost. First check the following.

1. The robot hand is powered on
2. The CAN cable is connected
3. With the commands of [4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link), the interface is set to CAN FD (`<FD>`). If not, bring it to the `up` state again as in [4.1.3 Bring up that interface](04_can_fd_setup.md#13-bring-up-that-interface)
4. The robot hand of that side is connected to the interface you set with the `{side}_hand_interface` launch argument. The SDK receives only the data of the side that the `hand_side` field of the hardware component sets ([17.3.2 Hardware component does not become active](17_troubleshooting.md#32-hardware-component-does-not-become-active))

After you recover the communication, repeat the call listed for each error code. The procedure for checking is in
[17.3.2 Hardware component does not become active](17_troubleshooting.md#32-hardware-component-does-not-become-active).

> [!WARNING]
> While communication is lost, the SDK cannot send a stop, so if the robot hand is powered on, the actuators keep the last
> command they received.

---

```text
[E401] cannot connect hand: no data received from <name> within 10 s
[E401] cannot connect hand: no <frames> frames from <name> within 10 s
```

- Cause: the configure of the hardware component did not receive the required data within 10 s. The first line is the case where no data of this robot hand arrived, the second line is the case where only part of it arrived, and `<frames>` is the kind name and CAN ID of the data that did not arrive. The required data depends on the values of the `connection_mode` and `tactile_safety_policy` launch arguments
- If the configure fails: resolve the cause and run `ros2 launch` again
- If the `~/clear_fault` service fails: the message starts with `cannot clear fault`, and the `lifecycle` value stays `Faulted` with this error code as the cause. Call the `~/clear_fault` service again
- A robot hand without tactile sensors or with them turned off: run with `connection_mode:=tactile_excluded`, or leave `tactile_safety_policy` at the default `loose_safe` ([8.4 Safety policy](08_hand_operation.md#4-safety-policy))

```text
[E402] cannot stop hand: stop not confirmed (CAN communication failed)
[E402] hand faulted (stop not confirmed)
```

- Cause: the SDK sent a stop, but communication failed and it could not confirm within 1000 ms. The second line is the FATAL line the SDK writes to the log at the same moment
- State: the robot hand becomes `Faulted` and the `error_code` field value is `402`. The `issue` of the actuator that was not confirmed is `4` (`ISSUE_STOP_UNCONFIRMED`)
- If the `~/stop` service fails: the `message` value of the response is the message above. After you recover the communication, call the `~/clear_fault` service, and if you cannot recover right away, turn off the power of the robot hand
- If it fails when you quit `ros2 launch`: the same message starting with `cannot stop hand` or `cannot disconnect hand` stays in the log. Turn off the power of the robot hand
- If the `~/run` service or the `~/home` action failed and the SDK could not confirm the stop it sent: `, then stop not confirmed (CAN communication failed)` is appended to the original failure message, and the error code is E402

```text
[E403] communication lost (no <frames>)
```

- Cause: the control and communication loop did not receive one kind of actuator data for 100 ms and changed the `lifecycle` value to `Faulted`. It happens in both `Connected` and `Running`. `<frames>` is the kind name and CAN ID of the data whose reception stopped. If the `tactile_safety_policy` launch argument is `strict_safe`, the SDK writes the same line when the reception of tactile data stops in `Running`
- State: `Faulted`, and the `error_code` field value is `403`
- Action: after you recover the communication, call the `~/clear_fault` service

If `, last RX error: conflicting command` follows `no <frames>` in the log line, another program has sent commands to the same
robot hand since you connected. Quit that program and call the `~/clear_fault` service.

```text
[E403] cannot <action>: tactile frames lost (<frames>)
```

- Cause: you called the `~/run` service or the `~/home` action while the `connection_mode` launch argument is `tactile_included` and the `tactile_safety_policy` launch argument is `safe` or `strict_safe`, and the reception of tactile data is lost
- State: the call does not change the state and the lifecycle stays `Connected`
- Action: check the tactile sensor connection and call again. To run without tactile data, leave `tactile_safety_policy` at the default `loose_safe`

```text
[E404] CAN TX failed (errno <number>: <text>)
```

- Cause: transmission failed and the control and communication loop changed the `lifecycle` value to `Faulted`. `(errno …)` is the error the OS returned and may be absent
- State: `Faulted`, and the `error_code` field value is `404`. After this the SDK sends nothing to the robot hand
- Action: after you recover the communication, call the `~/clear_fault` service

## 6. E5xx Actuator

E5xx appears when the communication is normal but an actuator does not respond, reports an error or could not finish a request.
Check the `issue` and `actuator_error_code` of each actuator in the `actuator_health` field of the `hand_diagnostics` topic
([16.9 Actuator error codes and issues](#9-actuator-error-codes-and-issues)), and repeat the call listed for each error code.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics --once --field actuator_health
```

If the activate of the hardware component fails with E5xx right after the start, the hardware component does not become `active`. Resolve the cause
and run `ros2 launch` again.

---

```text
[E501] cannot <action>: actuators not responding (<list>)
```

- Cause: you called the `~/run` or `~/clear_fault` service or the `~/home` action, and an actuator has sent no data even once for 1 s after the connection. `<list>` is the index of that actuator, and its `issue` is `1` (`ISSUE_NO_RESPONSE`)
- State: the call does not change the state. If the `~/clear_fault` service fails in `Faulted`, the robot hand stays `Faulted` with this error code as the cause
- Action: if the robot hand has just been powered on, call again after a moment. To use the robot hand without the broken actuator, give its actuator index in the `{side}_hand_disabled_actuators` launch argument and run `ros2 launch` again

```text
[E502] cannot <action>: actuator errors (<list>)
```

- Cause: you called the `~/run` service or the `~/home` action, and an actuator reported an error that the `actuator_safety_policy` launch argument does not allow ([8.4 Safety policy](08_hand_operation.md#4-safety-policy)). `<list>` is the actuator indexes and error names
- State: the call does not change the state and the lifecycle stays `Connected`
- Action: resolve the cause, clear the errors with the `~/clear_fault` service and call again

```text
[E503] cannot run hand: actuators did not reach operation enabled within 4000 ms
```

- Cause: the actuators without errors were not all enabled within 4000 ms. The `issue` of an actuator that is not enabled is `2` (`ISSUE_ENABLE_TIMEOUT`)
- State: the robot hand becomes `Connected` after the SDK confirms the stop
- Action: call the `~/run` service again

```text
[E504] homing failed at (<k>/6) <step>: <reason> (actuators <list>)
[E504] cannot home hand: homing failed at (<k>/6) <step> (actuators <list>)
```

- Cause: homing could not finish a step. The first line is a warn-level log line, and the second line is the message in the result of the `~/home` action and in the response of the `~/run` service. `<list>` is the indexes of the failed actuators, and the failed step stays in the `issue` of those actuators (table below)
- State: the `homing_state` value becomes `3` (`Failed`), and the robot hand becomes `Connected` after the SDK confirms the stop
- Action: resolve the cause and call the `~/home` action again. Give an actuator that does not respond in the `{side}_hand_disabled_actuators` launch argument and run `ros2 launch` again

| `<step>` | `<reason>` | `issue` |
|---|---|---|
| `(1/6) Enable` | `actuators did not reach operation enabled` | `5` (`ISSUE_HOMING_ENABLE_TIMEOUT`) |
| `(2/6) Disable` | `actuators did not leave operation enabled` | `6` (`ISSUE_HOMING_DISABLE_TIMEOUT`) |
| `(3/6) ReEnable` | `actuators did not re-enable with the homing flag cleared` | `7` (`ISSUE_HOMING_RE_ENABLE_TIMEOUT`) |
| `(6/6) SetHome` | `actuators reported a homing error` | `8` (`ISSUE_HOMING_SET_HOME_ERROR`) |
| `(6/6) SetHome` | `actuators did not finish setting home` | `9` (`ISSUE_HOMING_SET_HOME_TIMEOUT`) |

```text
[E505] cannot stop hand: actuators did not stop within 1000 ms
[E505] hand faulted (stop timed out)
```

- Cause: the communication is normal, but the actuators did not reach the stop state within 1000 ms. The second line is the FATAL line the SDK writes to the log at the same moment
- State: the robot hand becomes `Faulted` and the `error_code` field value is `505`. The `issue` of the actuator that was not confirmed is `4` (`ISSUE_STOP_UNCONFIRMED`)
- If the `~/stop` service fails: the `message` value of the response is the message above. Call the `~/clear_fault` service or turn off the power of the robot hand
- If it fails when you quit `ros2 launch`: the same message starting with `cannot stop hand` or `cannot disconnect hand` stays in the log. Turn off the power of the robot hand
- If the `~/run` service or the `~/home` action failed and the SDK sent a stop but the actuators did not reach the stop state within 1000 ms: `, then actuators did not stop within 1000 ms` is appended to the original failure message, and the error code is E505

> [!WARNING]
> If it ends without confirming the stop, the robot hand may keep the last command.

```text
[E506] actuator errors not cleared in time, <n> actuator(s):
actuator <index> <error> for <ms> ms
```

- Cause: in the `Running` state an actuator reported an error or lost its enable without an error, and the error was not cleared and the actuator was not enabled again within the time limit. The time limit is 100 ms, and only the `UnderVoltageError` with the `actuator_safety_policy` launch argument at `safe` has 1000 ms. One line for each actuator whose error was not cleared follows the FATAL line
- State: `Faulted`, and the `error_code` field value is `506`. The `issue` of those actuators is `10` (`ISSUE_ERROR_CLEAR_FAILED`)
- Action: resolve the cause and call the `~/clear_fault` service

```text
[E506] cannot clear fault: actuator errors not cleared (<list>)
```

- Cause: the `~/clear_fault` service could not clear the actuator errors within 1 s. If only errors that the `actuator_safety_policy` launch argument allows remain, it logs a warn line and succeeds
- State: if you called it in `Connected`, the robot hand stays `Connected`, and if you called it in `Faulted`, it stays `Faulted` with this error code as the cause. The `issue` of the remaining actuators is `10` (`ISSUE_ERROR_CLEAR_FAILED`)
- Action: resolve the cause of the error and call the `~/clear_fault` service again

```text
[E507] actuator error limit reached (3 of 3), <n> actuator(s) in error:
actuator <index> <error>
```

- Cause: the count of actuator errors in the `Running` state reached 3 in this run. A newly reported error and a lost enable without an error (`EnableLost`) each count as 1. If the `actuator_safety_policy` launch argument is `safe`, `UnderVoltageError` is not counted
- State: `Faulted`, and the `error_code` field value is `507`. The `issue` of the actuators that were in an error state at the moment of the 3rd error is `3` (`ISSUE_ERROR_LIMIT_REACHED`)
- Action: resolve the cause and call the `~/clear_fault` service. The count starts from 0 every time you start operation with the `~/run` service or the `~/home` action

## 7. E6xx Control and communication loop

```text
[E601] cannot connect hand: failed to start SDK threads (<reason>)
```

- Cause: the SDK threads could not be created. `<reason>` is the error the OS returned
- If the configure fails: check the thread and memory limits of the process and run `ros2 launch` again
- If the `~/clear_fault` service fails: the message starts with `cannot clear fault`, and the `lifecycle` value stays `Faulted` with this error code as the cause. Check the thread and memory limits of the process and call the `~/clear_fault` service again

```text
[E602] control loop terminated, stop sent without confirmation (<reason>)
```

- Cause: the control and communication loop ended with an exception. This is an internal SDK error
- State: `Faulted`, and the `error_code` field value is `602`. The SDK sends a stop but cannot confirm it
- Action: call the `~/clear_fault` service

## 8. E9xx Unexpected errors

```text
[E901] cannot <action>: unexpected failure (<detail>)
```

- Cause: an unclassified exception. This is an internal SDK error. `<action>` is the failed call and `<detail>` is the content of the exception. If the content is unknown, it reads `unknown exception`
- State: the `~/set_tactile_bias` and `~/reset_tactile_bias` services return the `success` value `False` and log this message at warn level

```text
[E902] cannot <action>: <reason>
```

- Cause: the internal state of the SDK differs from what was expected. This is an internal SDK error. In a `Faulted` state whose cause was not recorded, `<reason>` is `hand faulted` without parentheses

## 9. Actuator error codes and issues

The `actuator_health` field of the `hand_diagnostics` topic has the `issue` and `actuator_error_code` fields for each actuator.
The array order is the same as the actuator indexes of [1.2.3 Actuators](01_specification.md#23-actuators).

### 9.1 Actuator error code

The `actuator_error_code` field is the code of the error the actuator reports now, and `0` means the actuator has no error. When an error
occurs, the SDK writes an `actuator <index> <name> (0x<code>)` warn line. `ros2 topic echo` prints this value in decimal.

| Name | Code | `ros2 topic echo` output |
|---|---|---|
| `OverCurrentError` | `0x2310` | `8976` |
| `OverVoltageError` | `0x3210` | `12816` |
| `UnderVoltageError` | `0x3220` | `12832` |
| `OverTemperatureError` | `0x4210` | `16912` |
| `CurrentDetectionError` | `0x5210` | `21008` |
| `SpeedError` | `0x7310` | `29456` |
| `CommunicationError` | `0x7500` | `29952` |
| `FollowingError` | `0x8611` | `34321` |
| `HallSensorError` | `0xFF01` | `65281` |
| `OverLoadError` | `0xFF02` | `65282` |
| `PositiveLimitSwitchError` | `0xFF03` | `65283` |
| `NegativeLimitSwitchError` | `0xFF04` | `65284` |
| `EmergencySwitchError` | `0xFF05` | `65285` |
| `Sto1Error` | `0xFF06` | `65286` |
| `Sto2Error` | `0xFF07` | `65287` |
| `SerialEncoderChannelAError` | `0xFF24` | `65316` |
| `SerialEncoderChannelADisconnectedError` | `0xFF25` | `65317` |
| `SerialEncoderChannelBError` | `0xFF26` | `65318` |
| `SerialEncoderChannelBDisconnectedError` | `0xFF27` | `65319` |

A value that is not in the table is the code exactly as the actuator sent it, and the log line records it as `Unknown (0x<code>)`.

### 9.2 Actuator issue

The `issue` field is the problem the SDK recorded for that actuator, and its values are the `ISSUE_*` constants of the
[`aidin_hand2_msgs/ActuatorHealth`](../../aidin_hand2_msgs/msg/ActuatorHealth.msg) message.
`0` (`ISSUE_NONE`) means no problem was recorded.

| Value | When it is recorded | Error code |
|---|---|---|
| `1` (`ISSUE_NO_RESPONSE`) | The actuator sent no data even once within 1 s after the connection | [E501](#6-e5xx-actuator) |
| `2` (`ISSUE_ENABLE_TIMEOUT`) | `~/run` could not enable it within 4 s | [E503](#6-e5xx-actuator) |
| `3` (`ISSUE_ERROR_LIMIT_REACHED`) | It was in an error state at the moment the error count during operation reached the limit | [E507](#6-e5xx-actuator) |
| `4` (`ISSUE_STOP_UNCONFIRMED`) | It did not confirm the stop | [E402](#5-e4xx-communication), [E505](#6-e5xx-actuator) |
| `5`, `6`, `7` (`ISSUE_HOMING_ENABLE_TIMEOUT`, `ISSUE_HOMING_DISABLE_TIMEOUT`, `ISSUE_HOMING_RE_ENABLE_TIMEOUT`) | Steps 1 to 3 of homing did not finish within the time limit | [E504](#6-e5xx-actuator) |
| `8`, `9` (`ISSUE_HOMING_SET_HOME_ERROR`, `ISSUE_HOMING_SET_HOME_TIMEOUT`) | In step 6 of homing it reported an error or did not finish within the time limit | [E504](#6-e5xx-actuator) |
| `10` (`ISSUE_ERROR_CLEAR_FAILED`) | The error was not cleared within the time limit during operation, or by `~/clear_fault` | [E506](#6-e5xx-actuator) |
