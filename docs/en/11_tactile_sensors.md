[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/11_tactile_sensors.md)

# Tactile sensors

This document explains how to read the tactile values of the robot hand and how to set the tactile bias.
First finish [6. First run](06_first_run.md).

This document covers the packages [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.md), [`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.md) and [`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.md).
The examples use the left hand and the default node names, and `{side}` is `left` or `right`.

## Contents

&nbsp;&nbsp;[**1. Tactile values**](#1-tactile-values)<br>
&nbsp;&nbsp;[**2. Bias**](#2-bias)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Set and reset the bias](#21-set-and-reset-the-bias)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Read the bias](#22-read-the-bias)

> [!IMPORTANT]
> The examples in this document assume the left hand is running with the following command. Keep `ros2 launch` running in this terminal, and run the
> other commands in another terminal with the ROS 2 and workspace environments applied ([5.4 Verify the installation](05_installation.md#4-verify-the-installation)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Tactile values

The tactile values are in the `tactile_*` fields of the [`hand_state` topic](10_state.md#3-hand-state). The following example reads the values of the index finger once.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

| Field | Type | Area |
|---|---|---|
| `tactile_thumb`, `tactile_index`, `tactile_middle`, `tactile_ring`, `tactile_baby` | `int32[]` | Taxels of each finger. Length 17 |
| `tactile_palm` | `int32[]` | Taxels of the palm. Length 58 |

- The tactile values are the raw values the sensor sends, with no unit and no normalization. If you set a bias, the difference from the bias is stored instead of the raw value
  ([11.2 Bias](#2-bias)).
- The tactile sensors send values at 100 Hz ([1.1 Key specifications](01_specification.md#1-key-specifications)).
- If the `connection_mode` launch argument is `tactile_excluded`, the tactile fields keep their length and every value is `0`.
- The figure and the table in [1.3 Tactile sensors](01_specification.md#3-tactile-sensors) show how the taxel positions map to the field indexes.

## 2. Bias

You set, reset and read the bias with 3 services of the hardware node. A service path is built like `/{side}_hand_control/set_tactile_bias`.

| Service | Type | State in which you can call it |
|---|---|---|
| `~/set_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | `Connected`, `Running` |
| `~/reset_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | `Connected`, `Running` |
| `~/get_tactile_bias` | [`aidin_hand2_msgs/srv/GetTactileBias`](../../aidin_hand2_msgs/srv/GetTactileBias.srv) | every state |

- If the `~/set_tactile_bias` or `~/reset_tactile_bias` service rejects the request, the `success` value is `False` and the `message` value
  ends with `the log has the reason`. The SDK logs the reason for the rejection with an error code in the `ros2 launch` terminal.
  If the `lifecycle` value is `Faulted`, both services reject the call ([16.1.3 Calls rejected in Faulted](16_error_messages.md#13-calls-rejected-in-faulted)).

### 2.1 Set and reset the bias

If you call the `~/set_tactile_bias` service while nothing touches the robot hand, the tactile raw values of the next cycle become the bias,
and from then on the tactile fields hold the difference from the bias.

```bash
ros2 service call /left_hand_control/set_tactile_bias std_srvs/srv/Trigger
```

If the `success` value of the response is `True`, the bias applies from the next cycle.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

To go back to the raw values, call the `~/reset_tactile_bias` service.

```bash
ros2 service call /left_hand_control/reset_tactile_bias std_srvs/srv/Trigger
```

The bias stays until you call the `~/reset_tactile_bias` service, and it also stays after the `~/stop` service and the `~/clear_fault` service.
When you run `ros2 launch` again, it starts without a bias.

### 2.2 Read the bias

Read the applied bias values with the `~/get_tactile_bias` service.

```bash
ros2 service call /left_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias
```

The tactile arrays of the response are the bias values set by `~/set_tactile_bias`, and they are all `0` if no bias is set or after you call the
`~/reset_tactile_bias` service. The length and the order of the arrays equal the tactile
fields of the `hand_state` topic.

| Field | Type | Description |
|---|---|---|
| `success` | `bool` | Whether the read succeeded |
| `message` | `string` | `tactile bias read` on success, the exception text of the SDK on failure |
| `tactile_thumb`, `tactile_index`, `tactile_middle`, `tactile_ring`, `tactile_baby` | `int32[]` | Bias of the taxels of each finger. Length 17 |
| `tactile_palm` | `int32[]` | Bias of the taxels of the palm. Length 58 |
