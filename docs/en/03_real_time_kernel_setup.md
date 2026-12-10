[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/03_real_time_kernel_setup.md)

# Real-time setup

For the SDK's 500 Hz control and communication loop, which the ROS 2 wrapper runs, not to fall behind other programs, a non-root
user needs permission to run at real-time priority (`SCHED_FIFO`) and lock memory. This document sets
that permission (section 1, required) and builds a `PREEMPT_RT` kernel from source on Ubuntu (x86_64 /
arm64), which cuts the delay further (section 2, optional).

## Contents

&nbsp;&nbsp;[**1. Real-time permission**](#1-real-time-permission)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Set up](#11-set-up)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Verify](#12-verify)<br>
&nbsp;&nbsp;[**2. Build the RT kernel**](#2-build-the-rt-kernel)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Install build dependencies](#21-install-build-dependencies)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Get the kernel source](#22-get-the-kernel-source)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Verify signatures](#23-verify-signatures)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 Apply the RT patch](#24-apply-the-rt-patch)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.5 Configure the kernel](#25-configure-the-kernel)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.6 Build & install](#26-build--install)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.7 Boot into the kernel](#27-boot-into-the-kernel)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.8 Verify the kernel](#28-verify-the-kernel)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.9 Remove the kernel](#29-remove-the-kernel)

## 1. Real-time permission

The real-time permission setup is **required** on a computer that controls the robot hand. The SDK runs its control and
communication loop at `SCHED_FIFO` priority 90 and locks the loop's memory, and a non-root user needs
the `rtprio` and `memlock` limits for both.

Without the `rtprio` and `memlock` limits the SDK runs at normal priority, with no error. At normal priority, when other programs use the CPU,
the loop wakes up late and sends the frames of the missed cycles in a row, so the frames pile up in the
queue of the CAN adapter. The processing time and the deadline misses do not show the loop delay.

### 1.1 Set up

A script in this repository creates the `realtime` group, adds the user to it and writes the limits
file. Run it from the repository root, in a terminal logged in as the user who runs the robot hand.

```bash
sudo scripts/setup_realtime.sh
```

The script does the same as these commands.

```bash
sudo groupadd -r realtime
sudo usermod -aG realtime "$USER"
sudo tee /etc/security/limits.d/99-realtime.conf >/dev/null <<'EOF'
@realtime   -   rtprio      99
@realtime   -   memlock     unlimited
EOF
```

- `rtprio`: the SDK sets the loop to priority 90, so it must be 90 or more.
- `memlock`: set it to `unlimited`.

> [!NOTE]
> The limits file applies at login. It does not apply to a program run as a systemd service, so add
> `LimitRTPRIO=99` and `LimitMEMLOCK=infinity` under `[Service]` in the service file.

### 1.2 Verify

Log out and back in. Opening a new terminal is not enough. After logging in again, check as the user
who runs the robot hand.

```bash
scripts/setup_realtime.sh --check
```

```text
OK    this session is in the realtime group
OK    rtprio limit 99
OK    memlock limit unlimited
OK    a process can take SCHED_FIFO 90
Ready: the SDK control loop will run at SCHED_FIFO 90
```

If a line reads `FAIL`, follow what it says. If it stays the same after logging in again, reboot.

Check whether the SDK applied the settings in two rows of the `Connection Info` block that the SDK
writes to the log when `ros2 launch` connects to the robot hand.

```text
scheduler   SCHED_FIFO 90
memory      locked
```

If the rows below appear instead, the `SCHED_FIFO` priority or the memory lock of the control and
communication loop is not applied. The robot hand keeps running, but the `deadline_misses` value of the
`loop_health` field can grow ([8.3.3 Control and communication loop](08_hand_operation.md#33-control-and-communication-loop)),
so check the group and the limits above again.

```text
scheduler   SCHED_OTHER
memory      not locked
```

If you set a CPU number that does not exist in the `{side}_hand_cpu_affinity` launch argument, the
requested CPU is not applied. That is the case when the number in the `affinity` row of `Connection Info`
differs from the value in the `cpu` row. Check the numbers with `nproc` and `lscpu --extended`, and
leave `-1` if you are not sure.

## 2. Build the RT kernel

With the real-time permission in section 1 the control loop already runs ahead of normal programs. Follow this section to
also cut the delay from the kernel's own work and make the control period more even.

### 2.1 Install build dependencies

```bash
sudo apt update
sudo apt install -y build-essential bc bison flex gawk \
  libssl-dev libelf-dev libncurses-dev dwarves \
  fakeroot rsync cpio kmod zstd gnupg dirmngr curl xz-utils
```

> [!NOTE]
> This list targets kernel 6.12. Build dependencies vary with the kernel version and `.config`,
> so for the version you install, check the required packages in the source tree's
> `Documentation/process/changes.rst`.


### 2.2 Get the kernel source

The example uses the LTS kernel 6.12 (6.12.100 / rt20). Check which kernels keep an RT patch at
[PREEMPT_RT versions](https://wiki.linuxfoundation.org/realtime/preempt_rt_versions), confirm that
[kernel source](https://cdn.kernel.org/pub/linux/kernel/v6.x/) has `linux-6.12.100.tar.xz` and
[RT patch](https://cdn.kernel.org/pub/linux/kernel/projects/rt/6.12/) has
`patch-6.12.100-rt20.patch.xz`, then set the variables below.

```bash
ver=6.12.100                   # ← set this: kernel version
rt=rt20                        # ← set this: RT revision for that ver (rtN)
major="${ver%%.*}"             # 6    (source directory v6.x)
base="${ver%.*}"               # 6.12 (RT patch directory major.minor)
kroot=https://cdn.kernel.org/pub/linux/kernel
```

Download the source and patch with their signatures.

```bash
curl -LO "${kroot}/v${major}.x/linux-${ver}.tar.xz"
curl -LO "${kroot}/v${major}.x/linux-${ver}.tar.sign"
curl -LO "${kroot}/projects/rt/${base}/patch-${ver}-${rt}.patch.xz"
curl -LO "${kroot}/projects/rt/${base}/patch-${ver}-${rt}.patch.sign"
```

### 2.3 Verify signatures

Run the check first without the key, and read the `RSA key <FINGERPRINT>` from the output. Since
you have not imported the key yet, `No public key` is normal here.

```bash
xz -cd "linux-${ver}.tar.xz" | gpg --verify "linux-${ver}.tar.sign" -
```

Match that `<FINGERPRINT>` against
[kernel.org signatures](https://www.kernel.org/signature.html) (stable = Greg KH or Sasha Levin,
mainline = Linus). If it matches, import that signer's key.

```bash
gpg --locate-keys gregkh@kernel.org       # stable: Greg KH
# gpg --locate-keys sashal@kernel.org     # stable: Sasha Levin
# gpg --locate-keys torvalds@kernel.org   # mainline: Linus
```

With the key imported, re-verify the source and patch signatures. It passes when `Good signature`
appears and the fingerprint matches the one above. Because you compared the fingerprint
directly, ignore the `WARNING: not certified` that follows.

```bash
xz -cd "linux-${ver}.tar.xz"         | gpg --verify "linux-${ver}.tar.sign" -
xz -cd "patch-${ver}-${rt}.patch.xz" | gpg --verify "patch-${ver}-${rt}.patch.sign" -
```

### 2.4 Apply the RT patch

Once the signatures verify, extract the source tarball and apply the RT patch.

```bash
tar xf "linux-${ver}.tar.xz"
cd "linux-${ver}"
xzcat "../patch-${ver}-${rt}.patch.xz" | patch -p1
```

### 2.5 Configure the kernel

Copy the config of the running kernel (`/boot/config-$(uname -r)`) as the baseline. The current
hardware setup, including the CAN driver, carries over. In the copied config, set `CONFIG_PREEMPT_RT`
to `y`, clear the Canonical signing-certificate paths that don't exist locally (leaving them set makes
the build fail on a missing file), and set new options to their defaults with `olddefconfig`.

> [!NOTE]
> `cp` copies the config of the kernel you are **currently booted into**. If you booted a kernel
> you built yourself, you inherit its config instead of Ubuntu's default. Make sure you start
> from the config you intend.

```bash
cp /boot/config-"$(uname -r)" .config
scripts/config --enable  CONFIG_PREEMPT_RT
scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""      # clear signing certificate paths
scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""
make olddefconfig                                          # apply the changes, default the new options
```

Confirm the CAN driver survived in the config.

```bash
grep -E 'CONFIG_CAN=|CONFIG_CAN_DEV|CONFIG_CAN_RAW|CONFIG_CAN_PEAK_USB|CONFIG_CAN_GS_USB' .config
```

If missing, enable the SocketCAN core and the adapter drivers, then re-run `olddefconfig`.
Enable the drivers of the two adapters that [CAN FD setup](04_can_fd_setup.md) covers: the PEAK
PCAN-USB FD (driver `peak_usb`) and the CANable 2.0 Pro (driver `gs_usb`).

```bash
scripts/config --module CONFIG_CAN
scripts/config --module CONFIG_CAN_DEV
scripts/config --module CONFIG_CAN_RAW
scripts/config --module CONFIG_CAN_PEAK_USB   # ← PCAN-USB FD
scripts/config --module CONFIG_CAN_GS_USB     # ← CANable 2.0 Pro
make olddefconfig
```

For a different USB to CAN adapter, add its driver line as well, for example `CONFIG_CAN_KVASER_USB` (Kvaser),
`CONFIG_CAN_8DEV_USB` (8devices) or `CONFIG_CAN_ESD_USB` (esd). The full list is in the
kernel source's `drivers/net/can/usb/Kconfig`. Built as modules (`--module`), unused drivers aren't
loaded, so if unsure you can enable several at once.

### 2.6 Build & install

```bash
make -j$(nproc) bindeb-pkg
sudo IGNORE_PREEMPT_RT_PRESENCE=1 dpkg -i ../linux-image-*.deb ../linux-headers-*.deb
```

`IGNORE_PREEMPT_RT_PRESENCE=1` bypasses the check where a DKMS module (for example the NVIDIA
driver) refuses to build once it detects an RT kernel. Without DKMS
modules, you do not need to set `IGNORE_PREEMPT_RT_PRESENCE=1`.

### 2.7 Boot into the kernel

The RT kernel you just installed may not be the default boot kernel. After rebooting, pick the
version you just built under GRUB's **Advanced options for Ubuntu**. Rebooting straight through
lands on the old kernel, which won't pass the next section's check.

```bash
sudo reboot
```

Once verified and you plan to keep this kernel, pin it as the default boot kernel so you don't
have to pick it in GRUB every time (set `GRUB_DEFAULT` in `/etc/default/grub`, then
`sudo update-grub`).

> [!WARNING]
> With Secure Boot enabled, the system refuses an unsigned self-built kernel at boot ("Invalid
> Signature"). Disable Secure Boot in the UEFI/BIOS menu and boot again.

### 2.8 Verify the kernel

After reboot, confirm the RT kernel is running:

```bash
uname -a                   # the version you built, marked PREEMPT_RT
cat /sys/kernel/realtime   # 1 on an RT kernel (absent if not RT)
```

### 2.9 Remove the kernel

To roll back, remove the installed kernel packages and reboot (find the version with `uname -r`
or `dpkg -l 'linux-image-*'`).

```bash
sudo dpkg -r linux-image-"${ver}"* linux-headers-"${ver}"*
sudo reboot
```

---

Next: bring up the interface in [CAN FD setup](04_can_fd_setup.md), then install the wrapper in
[Build and installation](05_installation.md).
