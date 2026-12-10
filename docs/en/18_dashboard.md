[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/18_dashboard.md)

# Web dashboard

This document runs the web dashboard and sets the address that the browser connects to.
First finish [6. First run](06_first_run.md) and keep the terminal where you ran the robot hand.

This document covers the following packages.

- [`aidin_hand2_dashboard`](../../aidin_hand2_dashboard/README.md): the web screen and the controls
- [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.md): the launch files that run the dashboard together

## Contents

&nbsp;&nbsp;[**1. Run**](#1-run)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Run standalone](#11-run-standalone)<br>
&nbsp;&nbsp;[**2. Connect from another PC**](#2-connect-from-another-pc)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 SSH tunnel](#21-ssh-tunnel)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Direct access on the internal network](#22-direct-access-on-the-internal-network)

## 1. Run

When you run [`aidin_hand2.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2.launch.py) or
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py),
the dashboard starts as well. Open `http://127.0.0.1:48762` in the browser of the robot PC.

Set whether the dashboard runs and which address it listens on with the following launch arguments.

| Argument | Default | Description |
|---|---|---|
| `dashboard` | `true` | Whether to run the dashboard. With `false`, it is disabled |
| `dashboard_address` | `127.0.0.1` | IPv4 address on which the dashboard listens for connections |
| `dashboard_port` | `48762` | Port the browser connects to |

### 1.1 Run standalone

If you ran the robot hand with your own launch file or with `dashboard:=false`, run
[`dashboard.launch.py`](../../aidin_hand2_dashboard/launch/dashboard.launch.py) in a separate terminal.
Replace `~/your_ws` with the path of the workspace you installed.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
ros2 launch aidin_hand2_dashboard dashboard.launch.py
```

When the server is ready, the default browser of the PC where you ran it opens. In an environment without a GUI, only the server runs.
To turn off the automatic opening, add the `open_browser:=false` argument. If you press Ctrl-C in the terminal where you ran it standalone, the dashboard
exits. The process that runs the robot hand keeps running.

The standalone run uses the following arguments.

| Argument | Default | Description |
|---|---|---|
| `address` | `127.0.0.1` | IPv4 address on which the dashboard listens for connections |
| `port` | `48762` | Port the browser connects to |
| `open_browser` | `true` | Automatic opening of the default browser of the PC where you ran it |
| `controller_manager` | `/controller_manager` | Path of the controller manager node to connect to |

The dashboard uses the hand control nodes and controllers whose names start with `left_` and `right_`.
If the path of the controller manager differs, set it with the `controller_manager` argument.

## 2. Connect from another PC

### 2.1 SSH tunnel

If you can reach the robot PC over SSH, you can keep the default address of the dashboard and connect through an SSH tunnel.
Run the following command in a terminal of the other PC. Replace `USER` with the SSH account of the robot PC and `ROBOT_PC` with the address of the robot PC.

```bash
ssh -N -o ExitOnForwardFailure=yes -L 127.0.0.1:48762:127.0.0.1:48762 USER@ROBOT_PC
```

Keep the terminal where you ran the SSH command, and open `http://127.0.0.1:48762` in the browser of the same PC.
SSH authenticates the connection and encrypts the traffic. To close the tunnel, press Ctrl-C in the terminal where you ran the SSH command.

### 2.2 Direct access on the internal network

> [!WARNING]
> Direct access on the internal network uses HTTP without authentication of the user. Any PC that can reach the dashboard port
> can control the robot hand, so use it only on an internal network where you control who can connect.

When you run [`aidin_hand2.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2.launch.py) or
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py),
add the argument `dashboard_address:=0.0.0.0` to the existing command.

If a dashboard is already running, quit it first. To run the dashboard standalone, set the `address` argument with the following command.

```bash
ros2 launch aidin_hand2_dashboard dashboard.launch.py address:=0.0.0.0
```

Open `http://ROBOT_PC:48762` in the browser of the other PC. Replace `ROBOT_PC` with the IP address of the robot PC.
If you changed the port with the `dashboard_port` argument or the `port` argument, replace `48762` in the browser address with the changed port.
