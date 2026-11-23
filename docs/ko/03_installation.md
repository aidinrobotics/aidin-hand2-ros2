[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# Installation

Ubuntu 22.04와 ROS 2 Humble에서 SDK와 wrapper를 설치합니다. 설치에는 로봇 핸드와 CAN adapter가 필요하지
않습니다. RT kernel과 CAN-FD 설정은 로봇 핸드를 실행하기 전에 준비합니다.

아래 예제의 workspace는 `~/your_ws`입니다.

## Contents

&nbsp;&nbsp;[**1. Prepare the workspace**](#1-prepare-the-workspace)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Check ROS 2 Humble](#11-check-ros-2-humble)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Get the source](#12-get-the-source)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Install ROS dependencies](#13-install-ros-dependencies)<br>
&nbsp;&nbsp;[**2. Install the SDK**](#2-install-the-sdk)<br>
&nbsp;&nbsp;[**3. Build the wrapper**](#3-build-the-wrapper)<br>
&nbsp;&nbsp;[**4. Verify**](#4-verify)<br>
&nbsp;&nbsp;[**5. Use an SDK you built**](#5-use-an-sdk-you-built)

## 1. Prepare the workspace

### 1.1 Check ROS 2 Humble

ROS 2가 없다면 [공식 Humble 설치 절차](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html)로
먼저 설치하십시오. 설치된 환경을 현재 터미널에 적용합니다.

```bash
source /opt/ros/humble/setup.bash
printenv ROS_DISTRO
```

출력이 `humble`이어야 합니다. 첫 명령에서 파일을 찾지 못하면 ROS 2 설치를 확인하십시오.

### 1.2 Get the source

저장소를 받고 빌드하는 데 필요한 도구를 설치합니다.

```bash
sudo apt update
sudo apt install -y git ros-dev-tools ros-humble-ros2controlcli
```

새 workspace에 wrapper를 받습니다. 이미 clone했다면 기존 저장소를 사용하고 이 명령은 건너뜁니다.
저장소의 `sdk` 폴더에 미리 빌드한 SDK가 함께 들어 있습니다.

```bash
mkdir -p ~/your_ws/src
cd ~/your_ws/src
git clone https://github.com/aidinrobotics/aidin-hand2-ros2.git
```

### 1.3 Install ROS dependencies

rosdep을 처음 쓰는 컴퓨터라면 초기화합니다. 이미 초기화했다면 이 명령은 건너뜁니다.

```bash
sudo rosdep init
```

wrapper의 `package.xml`이 선언한 ROS package를 설치합니다.

```bash
cd ~/your_ws
rosdep update
rosdep install --from-paths src/aidin-hand2-ros2 --ignore-src --rosdistro humble -y
```

`#All required rosdeps installed successfully`가 출력되면 다음 단계로 진행합니다.

## 2. Install the SDK

mock도 SDK의 kinematics를 사용하므로 SDK 설치가 필요합니다. 저장소의 `sdk/install.sh`가 이 컴퓨터에
맞는 SDK를 `/usr/local`에 설치하고 라이브러리를 등록합니다. SDK 0.9.x를 직접 빌드해 `/usr/local`에 이미
설치했다면 이 장을 건너뛰어도 됩니다.

> [!IMPORTANT]
> 예전에 SDK를 `~/.local`에 설치했다면 먼저 그 SDK를 지우고, `~/.bashrc` 등에 추가했던
> `CMAKE_PREFIX_PATH`·`LD_LIBRARY_PATH` 설정도 지우십시오. `LD_LIBRARY_PATH`에 남은 경로는 `/usr/local`보다
> 먼저 적재되므로 옛 SDK가 실행됩니다.
>
> ```bash
> rm -rf "$HOME/.local/lib/libaidin_hand2"* "$HOME/.local/lib/cmake/aidin_hand2" \
>        "$HOME/.local/include/aidin_hand2"
> ```

저장소 root에서 설치 스크립트를 실행합니다.

```bash
cd ~/your_ws/src/aidin-hand2-ros2
sudo ./sdk/install.sh
```

마지막 줄이 다음과 같으면 설치된 것입니다. 이전에 설치한 SDK가 있었다면 줄 끝에 `(was 0.9.0)`처럼
이전 버전이 붙습니다.

```text
Installed AIDIN Hand2 SDK 0.9.1 in /usr/local
```

`/usr/local`에 더 새 SDK가 있으면 스크립트는 아무것도 바꾸지 않고 다음처럼 멈춥니다.

```text
SDK 0.9.5 in /usr/local is newer than 0.9.1. Run with --force to replace it.
```

설치된 버전이 0.9.x이면 그대로 두고 다음 장으로 진행합니다. wrapper는 0.9.x를 모두 사용할 수 있습니다.
0.10 이상이면 wrapper를 빌드할 수 없으므로 `sudo ./sdk/install.sh --force`로 다시 설치합니다.

## 3. Build the wrapper

workspace root에서 wrapper package를 빌드합니다.

```bash
cd ~/your_ws
source /opt/ros/humble/setup.bash
colcon build --base-paths src/aidin-hand2-ros2 --symlink-install \
  --cmake-args -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

`Summary: 6 packages finished`로 끝나면 됩니다. `aidin_hand2`를 찾지 못하면
[2.2 aidin_hand2 not found](12_troubleshooting.md#22-aidin_hand2-not-found)를 확인하십시오.

## 4. Verify

workspace 환경을 적용하고 package 목록을 확인합니다.

```bash
source ~/your_ws/install/setup.bash
ros2 pkg list | grep '^aidin_hand2_'
```

다음 6개가 출력되어야 합니다.

```text
aidin_hand2_bringup
aidin_hand2_controllers
aidin_hand2_description
aidin_hand2_examples
aidin_hand2_hardware
aidin_hand2_msgs
```

[Real-time kernel setup](01_real_time_kernel_setup.md)과 [CAN-FD setup](02_can_fd_setup.md)을 마쳤다면
[First run](04_first_run.md)에서 로봇 핸드를 실행합니다. 로봇 핸드 없이 확인하려면
[Run without the robot hand](09_run_without_the_robot_hand.md)를 따르십시오.

## 5. Use an SDK you built

wrapper는 `/usr/local`에 설치된 SDK 0.9.x를 사용합니다. SDK 저장소에서 직접 빌드한 SDK를 쓰려면 SDK 문서의
[SDK build & install](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/06_sdk_build_and_install.md#3-install-and-link)
3장 a)대로 `/usr/local`에 설치합니다. b)의 `~/.local` 설치는 wrapper가 찾지 못합니다.

SDK를 고쳐 wrapper와 함께 시험할 때도 같은 방법으로 `/usr/local`에 덮어씁니다. SDK 저장소 root에서
실행합니다.

```bash
sudo cmake --install cpp/build
sudo ldconfig
```

SDK를 바꾼 뒤에는 [3. Build the wrapper](#3-build-the-wrapper)의 명령으로 wrapper를 다시 빌드합니다.
시험을 마치면 wrapper 저장소 root에서 저장소에 담긴 SDK로 되돌립니다. 고친 SDK의 버전이 담긴 SDK보다
높으면 `--force`를 붙입니다.

```bash
sudo ./sdk/install.sh
```
