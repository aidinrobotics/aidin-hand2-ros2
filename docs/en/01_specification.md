[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/01_specification.md)

# Specifications

The hardware specifications of the AIDIN Hand Gen2.

## Contents

&nbsp;&nbsp;[**1. Key specifications**](#1-key-specifications)<br>
&nbsp;&nbsp;[**2. Joints and actuators**](#2-joints-and-actuators)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 All joints](#21-all-joints)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Active joints](#22-active-joints)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Actuators](#23-actuators)<br>
&nbsp;&nbsp;[**3. Tactile sensors**](#3-tactile-sensors)

## 1. Key specifications

The figure shows the external dimensions in front and side views. All dimensions are in mm.
The overall width is 243.5 mm with the thumb extended as shown.

<img src="../assets/specification/dimensions.png" alt="AIDIN Hand Gen2 front and side dimensions in mm" width="900">

| Item | Value |
|---|---|
| Degrees of freedom (hand) | 21 DoF (16 active, 5 passive) |
| Degrees of freedom (finger) | thumb 4 DoF, finger 3 DoF |
| Fingertip force | 23 N |
| Payload | 28 kg |
| Joint speed | 140°/s |
| Size | 220 × 95 × 75.5 mm |
| Weight | 1.25 kg |
| Tactile sensor | 143 taxels (finger 85, palm 58) |
| Tactile sampling rate | 100 Hz |
| Communication | CAN FD |
| Control rate | 500 Hz |
| Mount | ISO 9409-1-50-4-M6 |
| Model | `gen2`, `gen2b` |

`gen2b` is announced separately when the robot hand is delivered. Use `gen2` otherwise.

## 2. Joints and actuators

### 2.1 All joints

The robot hand has 21 joints, including the passive `joint4`. The figure shows the index of each joint and the positive
rotation directions of both hands with every joint at 0 rad. The rotation directions are drawn on the index finger
only, and the middle, ring and baby fingers match it.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/joint_index_dark.svg">
  <img src="../assets/specification/joint_index.svg" alt="AIDIN Hand Gen2 joint indexes and rotation directions">
</picture>

| Joint | Joint motion | Index |
|---|---|---|
| `thumb_joint0` | CMC rotation | 0 |
| `thumb_joint1` | CMC flexion/extension | 1 |
| `thumb_joint2` | CMC abduction/adduction | 2 |
| `thumb_joint3` | MCP flexion/extension | 3 |
| `thumb_joint4` | IP flexion/extension | 4 |
| `index_joint1` | MCP abduction/adduction | 5 |
| `index_joint2` | MCP flexion/extension | 6 |
| `index_joint3` | PIP flexion/extension | 7 |
| `index_joint4` | DIP flexion/extension | 8 |
| `middle_joint1` | MCP abduction/adduction | 9 |
| `middle_joint2` | MCP flexion/extension | 10 |
| `middle_joint3` | PIP flexion/extension | 11 |
| `middle_joint4` | DIP flexion/extension | 12 |
| `ring_joint1` | MCP abduction/adduction | 13 |
| `ring_joint2` | MCP flexion/extension | 14 |
| `ring_joint3` | PIP flexion/extension | 15 |
| `ring_joint4` | DIP flexion/extension | 16 |
| `baby_joint1` | MCP abduction/adduction | 17 |
| `baby_joint2` | MCP flexion/extension | 18 |
| `baby_joint3` | PIP flexion/extension | 19 |
| `baby_joint4` | DIP flexion/extension | 20 |

The CMC of the thumb has 3 axes, and `thumb_joint0`, `thumb_joint1` and `thumb_joint2` each drive a different axis.
Unlike the four fingers (index, middle, ring and baby), the thumb uses `joint1` for flexion and `joint2` for abduction.

The `joints` field of the [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) message follows this index order.

### 2.2 Active joints

The 16 active joints are the joints without the passive `joint4`. The figure shows the index of each active joint
in the same pose.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/active_joint_index_dark.svg">
  <img src="../assets/specification/active_joint_index.svg" alt="AIDIN Hand Gen2 active joint indexes and rotation directions">
</picture>

| Active joint | Index |
|---|---|
| `thumb_joint0` | 0 |
| `thumb_joint1` | 1 |
| `thumb_joint2` | 2 |
| `thumb_joint3` | 3 |
| `index_joint1` | 4 |
| `index_joint2` | 5 |
| `index_joint3` | 6 |
| `middle_joint1` | 7 |
| `middle_joint2` | 8 |
| `middle_joint3` | 9 |
| `ring_joint1` | 10 |
| `ring_joint2` | 11 |
| `ring_joint3` | 12 |
| `baby_joint1` | 13 |
| `baby_joint2` | 14 |
| `baby_joint3` | 15 |

The joint arrays of commands and controller settings follow this index order.

### 2.3 Actuators

There are 16 actuators, in the same finger order as the active joints.

| Actuator | Index |
|---|---|
| `thumb_actuator0` | 0 |
| `thumb_actuator1` | 1 |
| `thumb_actuator2` | 2 |
| `thumb_actuator3` | 3 |
| `index_actuator1` | 4 |
| `index_actuator2` | 5 |
| `index_actuator3` | 6 |
| `middle_actuator1` | 7 |
| `middle_actuator2` | 8 |
| `middle_actuator3` | 9 |
| `ring_actuator1` | 10 |
| `ring_actuator2` | 11 |
| `ring_actuator3` | 12 |
| `baby_actuator1` | 13 |
| `baby_actuator2` | 14 |
| `baby_actuator3` | 15 |

The actuators move the fingers through a linkage mechanism, so they do not map one to one to the joints.
The `actuators` field of the `HandState` message follows this index order.

## 3. Tactile sensors

Each number in the figure is one taxel. The figure shows both hands from the palm side.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/specification/tactile_area_dark.svg">
  <img src="../assets/specification/tactile_area.svg" alt="AIDIN Hand Gen2 taxel numbers by tactile area">
</picture>

The figure number is the index within the area, and each area counts from 0. The palm is one area of 58 taxels, and the bracket in the
figure spans the palm numbers 0~57.

The values of each area are in the following fields of the [`aidin_hand2_msgs/HandState`](../../aidin_hand2_msgs/msg/HandState.msg) message, which the `hand_state` topic publishes.

| Tactile area | Index | `HandState` field |
|---|---|---|
| Thumb | 0~16 | `tactile_thumb` |
| Index | 0~16 | `tactile_index` |
| Middle | 0~16 | `tactile_middle` |
| Ring | 0~16 | `tactile_ring` |
| Baby | 0~16 | `tactile_baby` |
| Palm | 0~57 | `tactile_palm` |

Taxel 7 of the index finger is `tactile_index[7]` of the `HandState` message. How to read the tactile values and set the bias is in
[11. Tactile sensors](11_tactile_sensors.md).
