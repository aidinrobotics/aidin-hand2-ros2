[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 빌드와 설치

Ubuntu 22.04와 ROS 2 Humble에서 SDK와 wrapper를 설치합니다. 설치에는 로봇 핸드와 CAN adapter가 필요하지
않습니다. RT kernel과 CAN FD 설정은 로봇 핸드를 실행하기 전에 준비합니다.

예제의 명령어는 워크스페이스 경로로 `~/your_ws`를 사용합니다. 다른 경로를 쓰려면 명령어의 `~/your_ws`를 바꾸어
실행하십시오.

## 목차

&nbsp;&nbsp;[**1. 워크스페이스 준비**](#1-워크스페이스-준비)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 ROS 2 Humble 확인](#11-ros-2-humble-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 소스 받기](#12-소스-받기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 ROS 의존성 설치](#13-ros-의존성-설치)<br>
&nbsp;&nbsp;[**2. SDK 설치**](#2-sdk-설치)<br>
&nbsp;&nbsp;[**3. Wrapper 빌드**](#3-wrapper-빌드)<br>
&nbsp;&nbsp;[**4. 설치 확인**](#4-설치-확인)<br>
&nbsp;&nbsp;[**5. 직접 빌드한 SDK 사용**](#5-직접-빌드한-sdk-사용)

## 1. 워크스페이스 준비

### 1.1 ROS 2 Humble 확인

ROS 2가 없다면 [공식 Humble 설치 절차](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html)로
먼저 설치하십시오. 설치된 환경을 현재 터미널에 적용합니다.

```bash
source /opt/ros/humble/setup.bash
printenv ROS_DISTRO
```

출력이 `humble`이어야 합니다. 첫 명령어에서 파일을 찾지 못하면 ROS 2 설치를 확인하십시오.

### 1.2 소스 받기

저장소를 받고 빌드하는 데 필요한 도구를 설치합니다.

```bash
sudo apt update
sudo apt install -y git ros-dev-tools ros-humble-ros2controlcli
```

새 워크스페이스에 wrapper를 받습니다. 이미 clone했다면 기존 저장소를 사용하고 이 명령어는 건너뜁니다.
저장소의 `sdk` 폴더에 미리 빌드한 SDK가 함께 들어 있습니다.

```bash
mkdir -p ~/your_ws/src
cd ~/your_ws/src
git clone https://github.com/aidinrobotics/aidin-hand2-ros2.git
```

### 1.3 ROS 의존성 설치

rosdep을 처음 쓰는 컴퓨터라면 rosdep을 초기화합니다. 이미 초기화했다면 이 명령어는 건너뜁니다.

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

## 2. SDK 설치

mock hardware component도 SDK의 kinematics를 사용하므로 SDK 설치가 필요합니다. 저장소의 `sdk/install.sh`가
실행한 컴퓨터의 architecture(x86_64·aarch64)에 맞는 SDK를 `/usr/local`에 설치하고 라이브러리를 등록합니다. SDK 0.9.x를 직접 빌드해 `/usr/local`에 이미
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

## 3. Wrapper 빌드

워크스페이스 root에서 wrapper package를 빌드합니다.

```bash
cd ~/your_ws
source /opt/ros/humble/setup.bash
colcon build --base-paths src/aidin-hand2-ros2 --symlink-install \
  --cmake-args -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

`Summary: 6 packages finished`로 끝나면 됩니다. `aidin_hand2`를 찾지 못하면
[2.1.2 aidin_hand2를 찾지 못함](16_troubleshooting.md#212-aidin_hand2를-찾지-못함)을 확인하십시오.

## 4. 설치 확인

워크스페이스 환경을 적용하고 package 목록을 확인합니다.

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

[3. 실시간 kernel 설정](03_real_time_kernel_setup.md)과 [4. CAN FD 설정](04_can_fd_setup.md)을 마쳤다면
[6. 첫 실행](06_first_run.md)에서 로봇 핸드를 실행합니다. 로봇 핸드 없이 확인하려면
[12. Mock 하드웨어](12_run_without_the_robot_hand.md)를 따르십시오.

## 5. 직접 빌드한 SDK 사용

wrapper는 `/usr/local`에 설치된 SDK 0.9.x를 사용합니다. SDK 저장소에서 직접 빌드한 SDK를 쓰려면 SDK 문서의
[SDK 빌드와 설치](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/05_sdk_build_and_install.md#3-설치와-링크)
3장 a)대로 `/usr/local`에 설치합니다. b)의 `~/.local` 설치는 wrapper가 찾지 못합니다.

SDK를 고쳐 wrapper와 함께 시험할 때도 같은 방법으로 `/usr/local`에 덮어씁니다. SDK 저장소 root에서
실행합니다.

```bash
sudo cmake --install cpp/build
sudo ldconfig
```

SDK를 바꾼 뒤에는 [5.3 Wrapper 빌드](#3-wrapper-빌드)의 명령어로 wrapper를 다시 빌드합니다.
시험을 마치면 wrapper 저장소 root에서 저장소에 담긴 SDK로 되돌립니다. 고친 SDK의 버전이 담긴 SDK보다
높으면 `--force`를 붙입니다.

```bash
sudo ./sdk/install.sh
```
