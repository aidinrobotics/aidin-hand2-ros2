[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/17_troubleshooting.md)

# Troubleshooting

This document helps you find the cause from the messages that appear during build, run and control, and take action. Find a message with an error code such as `[E401]` in
[16. Error messages and actions](16_error_messages.md). Pick the symptom you see in the contents.

A symptom that appears without a message, such as the robot hand not moving when you publish commands, has several possible causes. Check the 3 conditions under which a command is applied
([9.3 Command message](09_commands.md#3-command-message)) and the values of the `hand_diagnostics` topic ([8.3 Diagnostics](08_hand_operation.md#3-diagnostics)).

The examples use the left hand and `can0`. Run the commands that query the running state in another terminal, not the terminal where you ran `ros2 launch`,
after you apply the ROS 2 and workspace environments ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).

## Contents

&nbsp;&nbsp;[**1. Log**](#1-log)<br>
&nbsp;&nbsp;[**2. Build and installation**](#2-build-and-installation)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 aidin_hand2 is not found](#21-aidin_hand2-is-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 sdk/install.sh stops](#22-sdkinstallsh-stops)<br>
&nbsp;&nbsp;[**3. Run**](#3-run)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 libaidin_hand2.so is not found](#31-libaidin_hand2so-is-not-found)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Hardware component does not become active](#32-hardware-component-does-not-become-active)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 robot_description deprecation warning](#33-robot_description-deprecation-warning)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.4 Topics keep publishing but the robot hand stops](#34-topics-keep-publishing-but-the-robot-hand-stops)

## 1. Log

Every time you run it, `ros2 launch` creates a folder named by the time under the `~/.ros/log` folder and saves the terminal output in the
`launch.log` file inside it. The SDK also writes a log file for each run in the `~/.aidin_hand/log` folder, and the file name
starts with `ros2_control_node_`. The Diagnostics table at the moment the robot hand became `Faulted` is also recorded in this file.

When you contact us, attach the `launch.log` file and the SDK log file from the time of the problem as they are. If you need a more detailed log, set the `log_level`
launch argument to `debug` and run again ([7.2.1 Argument list](07_launch_and_configuration.md#21-argument-list)).

## 2. Build and installation

### 2.1 aidin_hand2 is not found

```text
Could not find a package configuration file provided by "aidin_hand2"
```

```text
Could not find a configuration file for package "aidin_hand2" that is
compatible with requested version "1.0".
```

The first message means that there is no SDK in `/usr/local`, and the second message means that the installed SDK is not 1.x.
Check the version of the installed SDK.

```bash
grep '^set(PACKAGE_VERSION ' /usr/local/lib/cmake/aidin_hand2/aidin_hand2ConfigVersion.cmake
```

| Result | Action |
|---|---|
| `No such file or directory` | Run `sudo ./sdk/install.sh` as in [5.2 Install the SDK](05_installation.md#2-install-the-sdk) |
| A version that does not start with `1.` | In the wrapper repository root, install the SDK in the repository with `sudo ./sdk/install.sh --force` |

After you install it, run `colcon build` again.

### 2.2 sdk/install.sh stops

If `sudo ./sdk/install.sh` ends without installing, check the cause in the last line.

| Text | Action |
|---|---|
| `Run with sudo: sudo ./sdk/install.sh` | Run again with `sudo` |
| `SDK <installed> in /usr/local is newer than <bundled>. Run with --force to replace it.` | If the installed SDK is 1.x, use it as it is. If it is 2.0 or later, run again with `--force` |
| `No SDK for <arch> in <dir>, only for x86_64 and aarch64` | The repository has SDKs only for x86_64 and aarch64. Build and install the SDK as in [5.5 Use a self-built SDK](05_installation.md#5-use-a-self-built-sdk) |
| `Usage: sudo ./sdk/install.sh [--force]` | `sdk/install.sh` takes only the `--force` argument |

## 3. Run

### 3.1 libaidin_hand2.so is not found

```text
libaidin_hand2.so.1: cannot open shared object file: No such file or directory
```

This is the case where the build passed but the SDK library is not found at run time. Check the library registration.

```bash
ldconfig -p | grep aidin_hand2          # a line that starts with libaidin_hand2.so.1 must appear
```

If there is no line, run `sudo ./sdk/install.sh` again as in [5.2 Install the SDK](05_installation.md#2-install-the-sdk).
`sdk/install.sh` also registers the library.

Check the file the wrapper loads with `ldd`.

```bash
ldd ~/your_ws/install/aidin_hand2_hardware/lib/libaidin_hand2_hardware.so | grep aidin_hand2
```

If a path other than `/usr/local/lib/libaidin_hand2.so.1` appears, an old SDK path remains in `LD_LIBRARY_PATH`.
Delete the old SDK and the `LD_LIBRARY_PATH` setting as described in [5.2 Install the SDK](05_installation.md#2-install-the-sdk).

### 3.2 Hardware component does not become active

This is the case where the hardware component does not become `active` right after the start and a line with an error code stays as ERROR in the
`ros2 launch` terminal. The hardware component connects to the robot hand when it is configured and starts control when it is activated.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E305] cannot connect hand: CAN interface 'can0' is down
```

```bash
ros2 control list_hardware_components
```

The hundreds digit of the error code tells what to check.

| Error code | Meaning | Action |
|---|---|---|
| E3xx | The CAN interface could not be opened | Check the state of `can0` in the CAN check below |
| E4xx | Communication with the robot hand failed | Check that the robot hand is powered on and check the data reception in the CAN check below |
| Any other error code | Differs by error code | Find it in [16. Error messages and actions](16_error_messages.md) |

Check the CAN connection with the procedure of [4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link). `candump` ends after it receives
5 frames, and if no frame arrives, quit it with `Ctrl-C`.

```bash
ip -details -statistics link show can0
candump -n 5 can0
```

It is normal if `state` is `ERROR-ACTIVE`, `berr-counter` does not grow, and frames `0x2xx` (left hand)
or `0x1xx` (right hand) arrive while the robot hand is powered on. Otherwise act according to the following table.

| Symptom | Cause | Action |
|---|---|---|
| `can0` is missing, or it is `DOWN` and has no `<FD>` | You unplugged and replugged the USB to CAN FD adapter and the bitrate and CAN FD settings were lost | Run the commands of [4.1.3 Bring up that interface](04_can_fd_setup.md#13-bring-up-that-interface) again, and check the interface name and the left and right mapping again with [4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link) |
| `state` is `BUS-OFF` | Bus errors piled up and the CAN controller stopped transmitting and receiving | Check the CAN cable connection and the termination, and then run the commands of [4.1.3 Bring up that interface](04_can_fd_setup.md#13-bring-up-that-interface) again |
| `state` is `ERROR-PASSIVE` or `berr-counter` keeps growing | A problem with the CAN cable connection, the termination or the bitrate | Check the CAN cable connection, the termination and the bitrate |
| No frames arrive | The robot hand is powered off or the CAN cable is disconnected | Check the power and the CAN cable connection |
| IDs of the other side arrive (`0x1xx` for the left hand setting on `can0`) | The mapping between the interfaces and the robot hands is swapped | Give the mapping you confirmed as launch arguments, as in the example below |

The left hand must be connected to the interface you gave in the `left_hand_interface` launch argument, and the right hand to the interface you gave in the `right_hand_interface` launch argument.
The `left_hand_interface` argument defaults to `can0` and the `right_hand_interface` argument to `can1`. If the two robot hands are
connected the other way around, or the interface names changed because you reconnected the adapter or rebooted, the configure fails with the following text.

```text
[ros2_control_node-1] [ERROR] [<time>] [left_hand_control]: [left] [E401] cannot connect hand: no data received from can0 within 10 s
```

Run `candump -n 5` on `can0` and `can1` to check the IDs, and give the mapping you confirmed as launch arguments. The following example is for the case where the left hand is connected
to `can1` and the right hand to `can0`.

```bash
ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
  left_hand_interface:=can1 right_hand_interface:=can0 auto_home:=false
```

After you resolve the cause, run `ros2 launch` again if the configure failed, and call the
`~/clear_fault` service if the `lifecycle` field is `3` (`Faulted`). The `~/clear_fault` service reconnects with the interface name you gave when you ran. If you reconnected the adapter and the interface names or the left and right
mapping changed, quit `ros2 launch` and run it again with the changed names in the
`{side}_hand_interface` launch arguments. Check that frames arrive at 500 Hz each with the commands of
[4.1.4 Verify the link](04_can_fd_setup.md#14-verify-the-link).

### 3.3 robot_description deprecation warning

```text
[Deprecated] Passing the robot description parameter directly to the control_manager node is deprecated. Use '~/robot_description' topic from 'robot_state_publisher' instead.
```

If the hardware component and the controllers are configured and activated after the deprecation warning, the deprecation warning is not the cause of a failure,
so ignore it.

### 3.4 Topics keep publishing but the robot hand stops

A broadcaster repeats the last observation at the same rate, so even if topics keep arriving, the SDK may have stopped. Judge by the `lifecycle` field and the `cycles` value of the
`loop_health` field. Quit the `ros2 topic echo` command with `Ctrl-C`.

```bash
ros2 topic echo /left_diagnostics_broadcaster/hand_diagnostics
```

If the `lifecycle` value is `3` (`Faulted`), the robot hand stopped because of a communication error or an exception in the control and communication loop. Find the cause in the `error_code` field
and recover as in [8.5 Faulted and recovery](08_hand_operation.md#5-faulted-and-recovery). If the `cycles` value does not grow, the control and communication loop of the
SDK has stopped, so check the log in the `ros2 launch` terminal and contact us.
