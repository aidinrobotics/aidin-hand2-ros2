[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/02_hardware_setup.md)

# Hardware setup

Mount the robot hand and connect the power and CAN FD cables. After this document, continue with
[3. Real-time setup](03_real_time_kernel_setup.md) and [4. CAN FD setup](04_can_fd_setup.md).

## Contents

&nbsp;&nbsp;[**1. Package contents**](#1-package-contents)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Additional required items](#11-additional-required-items)<br>
&nbsp;&nbsp;[**2. Mounting**](#2-mounting)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Mounting adapter](#21-mounting-adapter)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Mounting procedure](#22-mounting-procedure)<br>
&nbsp;&nbsp;[**3. Power and cable connection**](#3-power-and-cable-connection)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 Connection procedure](#31-connection-procedure)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 Cable drawings](#32-cable-drawings)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 USB to CAN FD adapter](#33-usb-to-can-fd-adapter)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.1 PEAK PCAN-USB FD](#331-peak-pcan-usb-fd)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.2 Makerbase CANable 2.0 Pro](#332-makerbase-canable-20-pro)

## 1. Package contents

Each robot hand comes with the following parts.

| Figure | Part | Specification | Qty |
|---|---|---|---|
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_hand_dark.png"><img src="../assets/hardware_setup/kit/kit_hand.png" alt="Robot hand with its captive cable" width="240"></picture> | Robot hand | With the 300 mm captive cable attached | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_extension_cable_dark.png"><img src="../assets/hardware_setup/kit/kit_extension_cable.png" alt="Connector end of the extension cable" width="240"></picture> | Extension cable | 3000 mm, `MR30-FB` and `204532-0201` connectors | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_adapter_dark.png"><img src="../assets/hardware_setup/kit/kit_adapter.png" alt="Mounting adapter" width="240"></picture> | Mounting adapter | Ø63 × 8.9 mm | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_pin_dark.png"><img src="../assets/hardware_setup/kit/kit_pin.png" alt="Dowel pin" width="240"></picture> | Dowel pin | Ø6 (+0/−0.01) × 8 mm | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_m6_screw_dark.png"><img src="../assets/hardware_setup/kit/kit_m6_screw.png" alt="M6 flat head screw" width="240"></picture> | Flat head socket cap screw | M6 × 12 | 4 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_m3_screw_dark.png"><img src="../assets/hardware_setup/kit/kit_m3_screw.png" alt="M3 flat head screw" width="240"></picture> | Flat head socket cap screw | M3 × 6 | 8 |

### 1.1 Additional required items

| Item | Specification | Used in |
|---|---|---|
| Robot flange | ISO 9409-1-50-4-M6 with a Ø6 pin hole | [2.2 Mounting](#2-mounting) |
| Power supply | 12 V DC. The connection diagram shows a 10 A unit as an example | [2.3 Power and cable connection](#3-power-and-cable-connection) |
| USB to CAN FD adapter | One per hand. The products are in [2.3.3 USB to CAN FD adapter](#33-usb-to-can-fd-adapter) | [2.3 Power and cable connection](#3-power-and-cable-connection) |
| Termination resistor | 120 Ω, one per hand | [2.3.1 Connection procedure](#31-connection-procedure) |
| PC | Ubuntu 22.04 | [3. Real-time setup](03_real_time_kernel_setup.md) |

## 2. Mounting

The robot hand mounts on the robot flange through the mounting adapter. The adapter's robot-side
interface is **ISO 9409-1-50-4-M6**. The external dimensions are in [1.1 Specification](01_specification.md#1-key-specifications).

<img src="../assets/hardware_setup/mount/mount_parts.png" alt="Exploded view of the robot hand, wrist, M6 flat head screws, mounting adapter, dowel pin and M3 flat head screws" width="800">

### 2.1 Mounting adapter

Dimensions are in mm.

<img src="../assets/hardware_setup/mount/mounting_adapter.png" alt="Mounting adapter drawing, 63 mm outer diameter, 50 mm bolt circle" width="1000">

| Item | Specification |
|---|---|
| Outer diameter × thickness | Ø63 × 8.9 mm |
| Robot flange holes | Ø6.6 through, countersunk Ø12.6 × 90°, PCD Ø50, 4 |
| Pin hole | Ø6 (+0.03/0), 4.5 mm deep |
| Wrist tapped holes | M3 on the side, 6 mm deep, 8 |

The adapter's 3D model is available as a [STEP file](../assets/hardware_setup/mount/mounting_adapter.step).

### 2.2 Mounting procedure

1. Lay out the parts.

   <img src="../assets/hardware_setup/mount/mount_step1.png" alt="Robot hand, screws, mounting adapter, dowel pin and robot flange laid out before mounting" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

2. Insert the dowel pin into the robot flange's pin hole.

   <img src="../assets/hardware_setup/mount/mount_step2.png" alt="Dowel pin inserted into the robot flange" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

3. Seat the adapter on the robot flange over the dowel pin.

   <img src="../assets/hardware_setup/mount/mount_step3.png" alt="Adapter seated on the robot flange over the dowel pin" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

4. Fasten the adapter with the four M6 × 12 screws.

   <img src="../assets/hardware_setup/mount/mount_step4.png" alt="Four M6 screws fastening the adapter" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

5. Fit the robot hand's wrist over the adapter.

   <img src="../assets/hardware_setup/mount/mount_step5.png" alt="Robot hand's wrist fitted over the adapter" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

6. Fasten the side of the wrist with the eight M3 × 6 screws.

   <img src="../assets/hardware_setup/mount/mount_step6.png" alt="M3 screws fastened at the side of the wrist" width="450">

## 3. Power and cable connection

Join the captive cable on the robot hand to the extension cable, then connect the power wires at the end
of the extension cable to the power supply and the CAN FD signal wires to the USB to CAN FD adapter. In the
figure, yellow outlines mark the connectors on the robot hand side and orange outlines those on the
extension cable side.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/hardware_setup_dark.png">
  <img src="../assets/hardware_setup/connection/hardware_setup.png" alt="Robot hand connected to the power supply and the USB to CAN FD adapter through the captive and extension cables" width="900">
</picture>

### 3.1 Connection procedure

1. Start with the power supply output off.
2. Connect the captive cable's `MR30-M` connector to the extension cable's `MR30-FB` connector.
3. Connect the captive cable's `214525-2021` connector to the extension cable's `204532-0201` connector.
4. Connect the stripped ends of the extension cable by wire color.

   | Signal | Wire color | Connect to |
   |---|---|---|
   | `V+` | Red | `+` terminal of the power supply |
   | `FG` | White | Frame ground terminal of the power supply or the equipment |
   | `V-` | Black | `-` terminal of the power supply |
   | `CANH` | Yellow | `CAN_H` terminal of the USB to CAN FD adapter |
   | `CANL` | Green | `CAN_L` terminal of the USB to CAN FD adapter |

   The `FG` wire and the `V-` wire are separate wires. For the USB to CAN FD adapter's terminal layout, follow the
   manufacturer's material.

5. The robot hand has a 120 Ω termination resistor inside, so connect another 120 Ω termination resistor between `CAN_H`
   and `CAN_L` at the other end of the bus, on the USB to CAN FD adapter side.
6. Before powering on, measure the resistance between the `CANH` wire and the `CANL` wire and check that it is about 60 Ω.
   About 40 Ω means one more terminator is on the bus: turn off the adapter's built-in termination if it is on, so that only
   one 120 Ω terminator remains at the robot hand and one on the adapter side.
7. Plug the USB to CAN FD adapter into a USB port of the PC.
8. Check the supply voltage and the wiring polarity, then turn the power supply output on.
9. Bring up the interface and check the received frames in [4. CAN FD setup](04_can_fd_setup.md).

With both hands, connect the left and right hands to separate USB to CAN FD adapters.

### 3.2 Cable drawings

Dimensions are in mm.

**Captive cable (300 mm)**

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/cable_captive_dark.png">
  <img src="../assets/hardware_setup/connection/cable_captive.png" alt="Drawing of the 300 mm captive cable" width="1000">
</picture>

External connector specifications: [`MR30-M` connector](https://www.china-amass.com/biao/165.html), [`214525-2021` connector](https://www.molex.com/en-us/products/part-detail/2145252021)

**Extension cable (3000 mm)**

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/cable_extension_dark.png">
  <img src="../assets/hardware_setup/connection/cable_extension.png" alt="Drawing of the 3000 mm extension cable" width="1000">
</picture>

Robot hand side connector specifications: [`MR30-FB` connector](https://www.china-amass.com/biao/165.html), [`204532-0201` connector](https://www.molex.com/en-us/products/part-detail/2045320201)

### 3.3 USB to CAN FD adapter

[4. CAN FD setup](04_can_fd_setup.md) covers the following two adapters.

#### 3.3.1 PEAK PCAN-USB FD

- The recommended product. It works as connected.
- Linux driver: `peak_usb`
- Manufacturer's material: [Product page and manual](https://www.peak-system.com/products/hardware/external-pc-interfaces/pcan-usb-fd/)

#### 3.3.2 Makerbase CANable 2.0 Pro

- Needs its firmware installed once.
- This guide is for the model with a USB Type-A plug.
- Linux driver: `gs_usb`. Needs kernel 5.18 or later.
- Manufacturer's material: [Product page](https://makerbase3d.com/product/makerbase-canable-2-0-usb-to-can-adapter-analyzer-canfd-slcan-socketcan-candlelight-klipper/)
