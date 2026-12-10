[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/04_can_fd_setup.md)

# CAN FD setup

The ROS 2 wrapper talks to the AIDIN Hand Gen2 over a USB to CAN FD adapter on Linux SocketCAN (1 Mbit/s
nominal, 5 Mbit/s data phase). This document covers two adapters, the **PEAK PCAN-USB FD** and the
**CANable 2.0 Pro**, which needs its firmware installed before use. Find the adapter you use, bring it up as CAN FD, and
configure the wrapper to use that interface.

## Contents

&nbsp;&nbsp;[**1. Bring up the interface**](#1-bring-up-the-interface)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Check the driver](#11-check-the-driver)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Find the interface](#12-find-the-interface)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Bring up that interface](#13-bring-up-that-interface)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.4 Verify the link](#14-verify-the-link)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.5 CAN IDs](#15-can-ids)<br>
&nbsp;&nbsp;[**2. Use the interface in the wrapper**](#2-use-the-interface-in-the-wrapper)

## 1. Bring up the interface

Check the adapter's kernel driver, find the interface the AIDIN Hand Gen2 is connected to, bring
it up as CAN FD, and tell which side each interface is from the frames coming in.

Install the tools this section uses.

```bash
sudo apt install -y can-utils ethtool gawk
```

### 1.1 Check the driver

Without the driver module, connecting the adapter registers no CAN network device.

```bash
modinfo peak_usb | head -2       # PEAK PCAN-USB FD
modinfo gs_usb   | head -2       # CANable 2.0 Pro
```

A `filename` line for the driver you use means it is present. The Ubuntu 22.04 and 24.04 kernels
include both drivers as modules and load them on connection, so no separate installation is
required. The `gs_usb` driver supports CAN FD from kernel 5.18, however, so the CANable 2.0 Pro does not work
on the stock Ubuntu 22.04 kernel (5.15). `Module ... not found` means that kernel lacks the driver: on a stock Ubuntu
kernel run `sudo apt install linux-modules-extra-$(uname -r)`, and on a kernel you built yourself
enable `CONFIG_CAN_PEAK_USB` and `CONFIG_CAN_GS_USB` per [3.2.5 Configure the
kernel](03_real_time_kernel_setup.md#25-configure-the-kernel). A kernel from a hardware maker,
such as NVIDIA Jetson Linux, also needs the `CONFIG_CAN_PEAK_USB` and `CONFIG_CAN_GS_USB` kernel
settings. Follow the hardware maker's documentation to rebuild that kernel.

### 1.2 Find the interface

Check the CAN interfaces and the driver behind each.

```bash
ip -brief link show type can
for i in $(ip -o link show type can | awk -F': ' '{print $2}'); do
  echo "=== $i ==="; ethtool -i "$i" | grep -E '^(driver|bus-info):'
done
```

A `driver` of `peak_usb` is the PCAN-USB FD; `gs_usb` is the CANable 2.0 Pro. If both the left and
right AIDIN Hand Gen2 are connected, two interfaces are listed. Note each interface name (for example
`can0`, `can1`).

### 1.3 Bring up that interface

Bring the interfaces found in [4.1.2 Find the interface](#12-find-the-interface) up as CAN FD at the AIDIN Hand Gen2's
bitrate. The side is not needed at this step. Bring up every interface you found, then determine
the side in [4.1.4 Verify the link](#14-verify-the-link). The example below has two, `can0` and `can1`.

`can0`:

```bash
sudo ip link set can0 down 2>/dev/null || true
sudo ip link set can0 type can \
  bitrate 1000000 sample-point 0.875 sjw 10 \
  dbitrate 5000000 dsample-point 0.875 dsjw 2 \
  fd on
sudo ip link set can0 up
sudo ip link set can0 txqueuelen 10
```

`can1`:

```bash
sudo ip link set can1 down 2>/dev/null || true
sudo ip link set can1 type can \
  bitrate 1000000 sample-point 0.875 sjw 10 \
  dbitrate 5000000 dsample-point 0.875 dsjw 2 \
  fd on
sudo ip link set can1 up
sudo ip link set can1 txqueuelen 10
```

### 1.4 Verify the link

Check one interface at a time. Set the interface to check (start with `can0`, then `can1`).

```bash
CAN=can0                       # interface to check
```

Check the link state.

```bash
ip -details -statistics link show "$CAN"
```

Confirm the lines and values below in the output.

```text
# <FD> = CAN FD, ERROR-ACTIVE = normal bus, berr-counter 0 = error not climbing
can <FD> state ERROR-ACTIVE (berr-counter tx 0 rx 0)
# nominal: bitrate 1 Mbit/s, sample-point 0.875
  bitrate 1000000 sample-point 0.875
# data phase: bitrate 5 Mbit/s, sample-point 0.875
  dbitrate 5000000 dsample-point 0.875
```

If `state` is `BUS-OFF`/`ERROR-PASSIVE`, or `berr-counter` keeps climbing, check the CAN cable connection,
termination, and bitrate.

When the AIDIN Hand Gen2 is connected and powered on, state frames come in periodically. Watch the
actual frames with `candump`.

```bash
candump "$CAN"
```

The first digit of the incoming IDs tells the side: **left starts with `0x2xx`** (`221` etc.),
**right with `0x1xx`** (`121` etc.).

If the AIDIN Hand Gen2 is not connected or is powered off, no frames arrive and the RX packet
count stays 0. Connect it, power on, and check again.

Each state frame comes in at 500 Hz. To watch the per-ID rate in real time, run the following
(Ctrl-C to quit).

```bash
candump -t a "$CAN" | gawk '
BEGIN { win = 1.0; refresh = 1/60 }
{
  ts = $1; gsub(/[()]/, "", ts)
  id = $3
  q[id, ++tail[id]] = ts
  if (ts - drawn < refresh) next
  printf "\033[H\033[J"
  m = asorti(tail, ids)
  for (i = 1; i <= m; i++) {
    k = ids[i]
    while (head[k] < tail[k] && ts - q[k, head[k]+1] > win) delete q[k, ++head[k]]
    printf "0x%s: %d Hz\n", k, tail[k] - head[k]
  }
  drawn = ts
}'
```

It is normal when the four state frames (left `0x221`–`0x224`, right `0x121`–`0x124`) each read
500 Hz. The script counts the frames received in the last second, so the value can move by 1 or 2 Hz.

> [!NOTE]
> Linux names the CAN interfaces (`can0`, `can1`) in the order it detects the adapters, so
> reconnecting an adapter or rebooting can change which side maps to which interface name. Once the mapping changes, check it again
> with `candump`.

### 1.5 CAN IDs

AIDIN Hand Gen2 uses the following standard CAN IDs (11-bit).

| Hand | CAN IDs |
|---|---|
| Left | `0x211`–`0x215`, `0x221`–`0x224`, `0x231`–`0x238` |
| Right | `0x111`–`0x115`, `0x121`–`0x124`, `0x131`–`0x138` |

## 2. Use the interface in the wrapper

Set the interface names you confirmed in section 1 with the launch arguments `left_hand_interface` and
`right_hand_interface`. The `left_hand_interface` argument defaults to `can0` and the `right_hand_interface`
argument to `can1`. How to set the arguments is in [7.2 Arguments](07_launch_and_configuration.md#2-arguments).

Next, install the wrapper in [Build and installation](05_installation.md).
