[← AIDIN Hand Gen2 ROS 2](../../README.md) | English | [한국어](../ko/05_installation.md)

# Build and installation

This document installs the SDK and the wrapper on Ubuntu 22.04 and ROS 2 Humble. The installation needs neither a robot hand nor a CAN adapter.
Prepare the RT kernel and the CAN FD setup before you run the robot hand.

The example commands use `~/your_ws` as the workspace path. To use another path, replace `~/your_ws` in the commands.

## Contents

&nbsp;&nbsp;[**1. Prepare the workspace**](#1-prepare-the-workspace)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Check ROS 2 Humble](#11-check-ros-2-humble)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Get the source](#12-get-the-source)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Install the ROS dependencies](#13-install-the-ros-dependencies)<br>
&nbsp;&nbsp;[**2. Install the SDK**](#2-install-the-sdk)<br>
&nbsp;&nbsp;[**3. Build the wrapper**](#3-build-the-wrapper)<br>
&nbsp;&nbsp;[**4. Verify the installation**](#4-verify-the-installation)<br>
&nbsp;&nbsp;[**5. Use a self-built SDK**](#5-use-a-self-built-sdk)

## 1. Prepare the workspace

### 1.1 Check ROS 2 Humble

If ROS 2 is not installed, install it first with the
[official Humble installation guide](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html).
Apply the installed environment to the current terminal.

```bash
source /opt/ros/humble/setup.bash
printenv ROS_DISTRO
```

The output must be `humble`. If the first command cannot find the file, check the ROS 2 installation.

### 1.2 Get the source

Install the tools needed to clone and build the repository.

```bash
sudo apt update
sudo apt install -y git ros-dev-tools ros-humble-ros2controlcli
```

Clone the wrapper into a new workspace. If you have already cloned it, use the existing repository and skip this command.
The `sdk` folder of the repository contains a prebuilt SDK.

```bash
mkdir -p ~/your_ws/src
cd ~/your_ws/src
git clone https://github.com/aidinrobotics/aidin-hand2-ros2.git
```

### 1.3 Install the ROS dependencies

If this is the first time you use rosdep on this computer, initialize rosdep. If you have already initialized it, skip this command.

```bash
sudo rosdep init
```

Install the ROS packages that the `package.xml` of the wrapper declares.

```bash
cd ~/your_ws
rosdep update
rosdep install --from-paths src/aidin-hand2-ros2 --ignore-src --rosdistro humble -y
```

When `#All required rosdeps installed successfully` appears, go to the next step.

## 2. Install the SDK

Even if you run only the mock hardware component, you must install the SDK. The `sdk/install.sh` script in the repository
installs the SDK for the architecture of this computer (x86_64 or aarch64) in `/usr/local` and registers the libraries. If you have already built SDK 1.x yourself and
installed it in `/usr/local`, you can skip this chapter.

> [!IMPORTANT]
> If you installed the SDK in `~/.local` earlier, delete that SDK first, and also delete the
> `CMAKE_PREFIX_PATH` and `LD_LIBRARY_PATH` settings you added to `~/.bashrc` or similar files.
>
> ```bash
> rm -rf "$HOME/.local/lib/libaidin_hand2"* "$HOME/.local/lib/cmake/aidin_hand2" \
>        "$HOME/.local/include/aidin_hand2"
> ```

Run the installation script from the repository root.

```bash
cd ~/your_ws/src/aidin-hand2-ros2
sudo ./sdk/install.sh
```

If the last line reads as follows, the SDK is installed. If an SDK was installed before, the previous version follows at the end of the line, as in `(was 0.9.1)`.

```text
Installed AIDIN Hand2 SDK 1.0.0 in /usr/local
```

If `/usr/local` holds a newer SDK, the script changes nothing and stops as follows.

```text
SDK 1.2.0 in /usr/local is newer than 1.0.0. Run with --force to replace it.
```

If the installed version is 1.x, leave it and go to the next chapter. The wrapper works with every 1.x version.
With version 2.0 or later the wrapper cannot be built, so reinstall with `sudo ./sdk/install.sh --force`.

## 3. Build the wrapper

Build the wrapper packages from the workspace root.

```bash
cd ~/your_ws
source /opt/ros/humble/setup.bash
colcon build --base-paths src/aidin-hand2-ros2 --symlink-install \
  --cmake-args -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

The build succeeded if the output ends with `Summary: 6 packages finished`. If `aidin_hand2` is not found, see
[17.2 Build and installation](17_troubleshooting.md#2-build-and-installation).

## 4. Verify the installation

Apply the workspace environment and list the packages.

```bash
source ~/your_ws/install/setup.bash
ros2 pkg list | grep '^aidin_hand2_'
```

The following 6 packages must appear.

```text
aidin_hand2_bringup
aidin_hand2_controllers
aidin_hand2_description
aidin_hand2_examples
aidin_hand2_hardware
aidin_hand2_msgs
```

If you have finished [3. Real-time setup](03_real_time_kernel_setup.md) and [4. CAN FD setup](04_can_fd_setup.md),
run the robot hand in [6. First run](06_first_run.md). To check without a robot hand, follow
[12. Mock hardware](12_run_without_the_robot_hand.md).

## 5. Use a self-built SDK

The wrapper uses SDK 1.x installed in `/usr/local`. To use an SDK you built from the SDK repository, install it in `/usr/local` as in
section 3 a) of the SDK document
[Build and installation](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/en/05_sdk_build_and_install.md#3-install-and-link).
The wrapper cannot find the `~/.local` installation of b).

To test a modified SDK together with the wrapper, overwrite `/usr/local` in the same way. Run the commands in the SDK repository
root.

```bash
sudo cmake --install cpp/build
sudo ldconfig
```

After you change the SDK, rebuild the wrapper with the commands in [5.3 Build the wrapper](#3-build-the-wrapper).
When the test is over, restore the SDK in the repository from the root of the wrapper repository. If the version of the modified SDK is higher than the version of the SDK in the repository,
add `--force`.

```bash
sudo ./sdk/install.sh
```
