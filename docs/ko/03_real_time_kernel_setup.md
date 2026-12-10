[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 실시간 kernel 설정

로봇 핸드를 제어하는 컴퓨터에 `PREEMPT_RT` kernel을 설치하고, root가 아닌 user가 real-time
priority(`SCHED_FIFO`)와 memory lock을 쓸 수 있게 설정합니다. 이 문서는 Ubuntu(x86_64 / arm64)에서 PREEMPT_RT kernel을 source에서
빌드하고 실행 권한을 설정합니다. kernel과 권한 설정이 모두 없어도 wrapper는 동작하지만 다른 process의 부하에 따라 제어
주기가 늦어질 수 있으므로, 로봇 핸드를 제어하는 컴퓨터에는 이 설정을 권장합니다.

## 목차

&nbsp;&nbsp;[**1. RT kernel 빌드**](#1-rt-kernel-빌드)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 빌드 의존성 설치](#11-빌드-의존성-설치)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Kernel source 받기](#12-kernel-source-받기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Signature 확인](#13-signature-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.4 RT patch 적용](#14-rt-patch-적용)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.5 Kernel 빌드 옵션 설정](#15-kernel-빌드-옵션-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.6 빌드와 설치](#16-빌드와-설치)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.7 새 kernel로 부팅](#17-새-kernel로-부팅)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.8 Kernel 확인](#18-kernel-확인)<br>
&nbsp;&nbsp;[**2. 실시간 설정**](#2-실시간-설정)<br>
&nbsp;&nbsp;[**3. 직접 빌드한 kernel 제거**](#3-직접-빌드한-kernel-제거)

## 1. RT kernel 빌드

### 1.1 빌드 의존성 설치

```bash
sudo apt update
sudo apt install -y build-essential bc bison flex gawk \
  libssl-dev libelf-dev libncurses-dev dwarves \
  fakeroot rsync cpio kmod zstd gnupg dirmngr curl xz-utils
```

> [!NOTE]
> 위 목록은 kernel 6.12 기준입니다. 빌드 의존성은 kernel 버전과 `.config`에 따라 달라지므로,
> 설치하려는 kernel 버전에서 필요한 패키지는 source 트리의 `Documentation/process/changes.rst`에서
> 확인하십시오.


### 1.2 Kernel source 받기

예제는 LTS kernel 6.12(6.12.100 / rt20)를 씁니다. RT patch가 유지되는 kernel은
[PREEMPT_RT versions](https://wiki.linuxfoundation.org/realtime/preempt_rt_versions)에서
확인하고, [kernel source](https://cdn.kernel.org/pub/linux/kernel/v6.x/)에 `linux-6.12.100.tar.xz`가,
[RT patch](https://cdn.kernel.org/pub/linux/kernel/projects/rt/6.12/)에
`patch-6.12.100-rt20.patch.xz`가 있는지 확인해 아래 변수에 넣습니다.

```bash
ver=6.12.100                   # ← 직접 입력: kernel version
rt=rt20                        # ← 직접 입력: 해당 ver의 RT revision (rtN)
major="${ver%%.*}"             # 6    (source 디렉터리 v6.x)
base="${ver%.*}"               # 6.12 (RT patch 디렉터리 major.minor)
kroot=https://cdn.kernel.org/pub/linux/kernel
```

source·patch와 각각의 signature를 받습니다.

```bash
curl -LO "${kroot}/v${major}.x/linux-${ver}.tar.xz"
curl -LO "${kroot}/v${major}.x/linux-${ver}.tar.sign"
curl -LO "${kroot}/projects/rt/${base}/patch-${ver}-${rt}.patch.xz"
curl -LO "${kroot}/projects/rt/${base}/patch-${ver}-${rt}.patch.sign"
```

### 1.3 Signature 확인

먼저 key 없이 signature 검증을 시도해, 출력의 `RSA key <FINGERPRINT>`부터 확인합니다. 아직 key가
등록되지 않아 `No public key`가 나오는 게 정상입니다.

```bash
xz -cd "linux-${ver}.tar.xz" | gpg --verify "linux-${ver}.tar.sign" -
```

출력된 `<FINGERPRINT>`를 [kernel.org signatures](https://www.kernel.org/signature.html)의
fingerprint와 대조합니다 (stable=Greg KH 또는 Sasha Levin, mainline=Linus). 일치하면 fingerprint가
일치한 signer의 key를 등록합니다.

```bash
gpg --locate-keys gregkh@kernel.org       # stable: Greg KH
# gpg --locate-keys sashal@kernel.org     # stable: Sasha Levin
# gpg --locate-keys torvalds@kernel.org   # mainline: Linus
```

key를 등록한 뒤 source·patch의 signature를 다시 검증합니다. `Good signature`가 나오고 fingerprint가
위와 같으면 통과입니다. fingerprint를 직접 대조했으므로 뒤따르는
`WARNING: not certified`는 무시합니다.

```bash
xz -cd "linux-${ver}.tar.xz"         | gpg --verify "linux-${ver}.tar.sign" -
xz -cd "patch-${ver}-${rt}.patch.xz" | gpg --verify "patch-${ver}-${rt}.patch.sign" -
```

### 1.4 RT patch 적용

signature 검증을 통과했으면 source tarball을 압축 해제하고 RT patch를 적용합니다.

```bash
tar xf "linux-${ver}.tar.xz"
cd "linux-${ver}"
xzcat "../patch-${ver}-${rt}.patch.xz" | patch -p1
```

### 1.5 Kernel 빌드 옵션 설정

현재 실행 중인 kernel의 config(`/boot/config-$(uname -r)`)를 기준으로 복사합니다. CAN driver를
포함한 현재 하드웨어 설정이 그대로 유지됩니다. 여기에 `CONFIG_PREEMPT_RT`를 `y`로 설정하고, 로컬에 없는
Canonical signing certificate 경로를 비운 뒤, `olddefconfig`로 새 옵션을 기본값으로 채웁니다.

> [!NOTE]
> `cp`는 **지금 부팅해서 작동 중인** kernel의 config를 복사합니다. 이미 직접 빌드한 kernel로
> 부팅한 상태라면 Ubuntu 기본 config가 아니라 그 kernel의 config를 물려받으니, 시작점이
> 의도한 config가 맞는지 확인하십시오.

```bash
cp /boot/config-"$(uname -r)" .config
scripts/config --enable  CONFIG_PREEMPT_RT
scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""      # signing certificate 경로 비우기
scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""
make olddefconfig                                          # 위 변경 반영·새 옵션 기본값 채우기
```

CAN driver가 config에 남아 있는지 확인합니다.

```bash
grep -E 'CONFIG_CAN=|CONFIG_CAN_DEV|CONFIG_CAN_RAW|CONFIG_CAN_PEAK_USB|CONFIG_CAN_GS_USB' .config
```

누락됐다면 SocketCAN 코어와 adapter driver를 `m`(모듈)으로 설정하고 `olddefconfig`를 다시 실행합니다.
설정할 adapter driver는 [4. CAN FD 설정](04_can_fd_setup.md)이 다루는 PEAK PCAN-USB FD의 `peak_usb`와
CANable 2.0 Pro의 `gs_usb`입니다.

```bash
scripts/config --module CONFIG_CAN
scripts/config --module CONFIG_CAN_DEV
scripts/config --module CONFIG_CAN_RAW
scripts/config --module CONFIG_CAN_PEAK_USB   # ← PCAN-USB FD
scripts/config --module CONFIG_CAN_GS_USB     # ← CANable 2.0 Pro
make olddefconfig
```

다른 USB to CAN adapter를 쓴다면 사용하는 adapter의 driver 줄을 함께 넣으십시오. 예를 들어 `CONFIG_CAN_KVASER_USB`(Kvaser),
`CONFIG_CAN_8DEV_USB`(8devices), `CONFIG_CAN_ESD_USB`(esd)가 있습니다. 전체 목록은 kernel source의
`drivers/net/can/usb/Kconfig`에 있습니다. `m`으로 설정한 driver는 쓰지 않으면 load되지
않으므로, 확실하지 않으면 여러 driver를 함께 `m`으로 설정해도 됩니다.

### 1.6 빌드와 설치

```bash
make -j$(nproc) bindeb-pkg
sudo IGNORE_PREEMPT_RT_PRESENCE=1 dpkg -i ../linux-image-*.deb ../linux-headers-*.deb
```

`IGNORE_PREEMPT_RT_PRESENCE=1`은 설치 중 DKMS 모듈(예: NVIDIA driver)이 RT kernel을 감지하면
빌드를 거부하는 검사를 우회합니다. DKMS 모듈이 없으면 `IGNORE_PREEMPT_RT_PRESENCE=1`은
설정하지 않아도 됩니다.

### 1.7 새 kernel로 부팅

방금 설치한 RT kernel은 기본 부팅 kernel이 아닐 수 있습니다. 재부팅한 뒤 GRUB 메뉴의 **Advanced
options for Ubuntu**에서 방금 빌드한 버전을 선택하십시오. 선택하지 않고 재부팅하면 기존 kernel로
부팅되어 다음 절의 검증을 통과하지 못합니다.

> [!WARNING]
> Secure Boot가 활성화되어 있으면 unsigned 자체 빌드 kernel은 부팅이 거부됩니다("Invalid
> Signature"). UEFI/BIOS에서 Secure Boot를 해제한 뒤 다시 부팅하십시오.

```bash
sudo reboot
```

이 kernel을 계속 쓸 것이라면, 매번 GRUB에서 고르지 않도록 기본 부팅 kernel로
고정하는 것을 권장합니다(`/etc/default/grub`의 `GRUB_DEFAULT` 설정 후 `sudo update-grub`).

### 1.8 Kernel 확인

재부팅 후 RT kernel이 실행 중인지 확인합니다.

```bash
uname -a                   # 빌드한 version과 PREEMPT_RT 표기
cat /sys/kernel/realtime   # RT kernel이면 1 (없으면 RT 아님)
```

## 2. 실시간 설정

root가 아닌 user가 `SCHED_FIFO` priority와 memory lock(`mlock`)을 쓰려면 permission이 필요합니다. `realtime`
group을 만들어 user를 넣고 limit을 부여합니다.

```bash
sudo groupadd -r realtime
sudo usermod -aG realtime "$USER"
sudo tee /etc/security/limits.d/99-realtime.conf >/dev/null <<'EOF'
@realtime   -   rtprio      99
@realtime   -   memlock     unlimited
EOF
```

`rtprio`는 90 이상이어야 합니다. `memlock`은 `unlimited`로 둡니다.

로그아웃 후 다시 로그인해 새 세션에서 확인합니다.

```bash
id -nG         # 현재 user의 group → realtime 포함 확인
ulimit -r      # rtprio  → 99
ulimit -l      # memlock → unlimited
```

설정이 적용되었는지는 `ros2 launch`로 로봇 핸드에 연결할 때 SDK가 log에 남기는 `Connection Info` 블록의 `scheduler`·`memory`
줄로 확인합니다. 적용되었으면 `SCHED_FIFO 90`과 `locked`이고, 다음 줄이 나오면 제어·통신 루프의 `SCHED_FIFO` priority나
memory lock이 적용되지 않은 것입니다.

```text
scheduler   SCHED_OTHER
memory      not locked
```

동작은 계속되지만 `loop_health` 필드의 `deadline_misses` 값이 늘어날 수 있으므로([8.3.3 제어·통신 루프](08_hand_operation.md#33-제어통신-루프))
위의 group과 limit을 다시 확인합니다. `{side}_hand_cpu_affinity` launch 인자에 없는 CPU 번호를 주면 요청한 CPU가 적용되지
않습니다. `affinity` 줄의 번호와 `cpu` 줄의 값이 다르면 그 경우이므로, `nproc`과 `lscpu --extended`로 번호를 확인하고 확실하지
않으면 `-1`로 둡니다.

## 3. 직접 빌드한 kernel 제거

문제가 있어 되돌릴 때만 수행합니다. 먼저 GRUB에서 기존 Ubuntu kernel을 선택해 부팅하십시오.
`uname -r`로 현재 kernel이 제거할 대상과 다른지 확인하고 설치된 package 이름을 조회합니다.

```bash
uname -r
dpkg -l 'linux-image-*' 'linux-headers-*'
```

제거할 kernel의 정확한 release를 지정합니다. 다음 값은 예시이며 위 목록의 package 이름에 맞게
바꾸십시오. 현재 실행 중인 kernel과 다시 부팅할 기존 kernel은 제거하지 않습니다.

```bash
kernel_release=6.12.100-rt20  # ← 직접 입력: 제거할 kernel release
sudo dpkg -r "linux-image-${kernel_release}" "linux-headers-${kernel_release}"
```

설정을 마쳤다면 [4. CAN FD 설정](04_can_fd_setup.md)에서 통신을 준비하십시오.
