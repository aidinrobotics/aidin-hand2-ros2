[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/03_real_time_kernel_setup.md) | 한국어

# 실시간 설정

SDK의 500 Hz 제어·통신 루프가 다른 프로그램에 밀리지 않으려면, root가 아닌 user가 real-time
priority(`SCHED_FIFO`)로 실행하고 메모리를 잠글 수 있는 권한이 필요합니다. 이 문서는 그 권한을 설정하고(1장,
필수), 지연을 더 줄이는 `PREEMPT_RT` 커널을 Ubuntu(x86_64 / arm64)에서 source로 빌드합니다(2장, 선택).

## 목차

&nbsp;&nbsp;[**1. 실시간 권한 설정**](#1-실시간-권한-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 설정](#11-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 확인](#12-확인)<br>
&nbsp;&nbsp;[**2. RT 커널 빌드**](#2-rt-커널-빌드)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 빌드 의존성 설치](#21-빌드-의존성-설치)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 커널 source 받기](#22-커널-source-받기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.3 Signature 확인](#23-signature-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.4 RT patch 적용](#24-rt-patch-적용)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.5 커널 빌드 옵션 설정](#25-커널-빌드-옵션-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.6 빌드와 설치](#26-빌드와-설치)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.7 새 커널로 부팅](#27-새-커널로-부팅)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.8 커널 확인](#28-커널-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.9 커널 제거](#29-커널-제거)

## 1. 실시간 권한 설정

로봇 핸드를 제어하는 컴퓨터에는 실시간 권한 설정이 **필수**입니다. SDK는 제어·통신 루프를 `SCHED_FIFO` priority 90으로
실행하고 루프의 메모리를 잠그는데, root가 아닌 user가 이렇게 하려면 `rtprio`·`memlock` limit이 필요합니다.

`rtprio`·`memlock` limit이 없으면 SDK는 오류 없이 일반 우선순위로 동작합니다. 일반 우선순위에서는 다른 프로그램이 CPU를 쓰면 루프가 늦게 깨어나고,
밀린 주기의 프레임을 몰아서 송신하므로 프레임이 CAN 어댑터의 큐에 쌓입니다. 처리 시간과 deadline miss에는 루프
지연이 드러나지 않습니다.

### 1.1 설정

이 저장소의 스크립트가 `realtime` group을 만들고 user를 추가한 뒤 limit 파일을 씁니다. 로봇 핸드를 실행할 user로
로그인한 터미널에서, 저장소 최상위 폴더에서 실행합니다.

```bash
sudo scripts/setup_realtime.sh
```

스크립트가 하는 일은 다음 명령과 같습니다.

```bash
sudo groupadd -r realtime
sudo usermod -aG realtime "$USER"
sudo tee /etc/security/limits.d/99-realtime.conf >/dev/null <<'EOF'
@realtime   -   rtprio      99
@realtime   -   memlock     unlimited
EOF
```

- `rtprio`: SDK가 루프를 priority 90으로 설정하므로 90 이상이어야 합니다.
- `memlock`: `unlimited`로 둡니다.

> [!NOTE]
> limit 파일은 로그인할 때 적용됩니다. systemd 서비스로 실행하는 프로그램에는 적용되지 않으므로, 서비스 파일의
> `[Service]`에 `LimitRTPRIO=99`와 `LimitMEMLOCK=infinity`를 넣으십시오.

### 1.2 확인

로그아웃했다가 다시 로그인합니다. 새 터미널을 여는 것만으로는 적용되지 않습니다. 다시 로그인한 뒤 로봇 핸드를 실행할
user로 확인합니다.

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

`FAIL` 줄이 있으면 그 줄의 안내를 따릅니다. 다시 로그인해도 같으면 재부팅합니다.

SDK가 설정을 적용했는지는 `ros2 launch`로 로봇 핸드에 연결할 때 SDK가 log에 남기는 `Connection Info`의 두 줄로
확인합니다.

```text
scheduler   SCHED_FIFO 90
memory      locked
```

다음 줄이 나오면 제어·통신 루프의 `SCHED_FIFO` priority나 memory lock이 적용되지 않은 것입니다. 동작은 계속되지만
`loop_health` 필드의 `deadline_misses` 값이 늘어날 수 있으므로([8.3.3 제어·통신 루프](08_hand_operation.md#33-제어통신-루프))
위의 group과 limit을 다시 확인합니다.

```text
scheduler   SCHED_OTHER
memory      not locked
```

`{side}_hand_cpu_affinity` launch 인자에 없는 CPU 번호를 지정하면 요청한 CPU가 적용되지 않습니다. `Connection Info`에서
`affinity` 줄의 번호와 `cpu` 줄의 값이 다르면 그 경우이므로, `nproc`과 `lscpu --extended`로 번호를 확인하고 확실하지
않으면 `-1`로 둡니다.

## 2. RT 커널 빌드

1장의 실시간 권한 설정으로 제어·통신 루프는 일반 프로그램보다 먼저 실행됩니다. 커널 자체의 처리에 따른 지연까지
줄여 제어 주기를 더 고르게 하려면 이 장을 따르십시오.

### 2.1 빌드 의존성 설치

```bash
sudo apt update
sudo apt install -y build-essential bc bison flex gawk \
  libssl-dev libelf-dev libncurses-dev dwarves \
  fakeroot rsync cpio kmod zstd gnupg dirmngr curl xz-utils
```

> [!NOTE]
> 위 목록은 커널 6.12 기준입니다. 빌드 의존성은 커널 버전과 `.config`에 따라 달라지므로,
> 설치하려는 커널 버전에서 필요한 패키지는 source 트리의 `Documentation/process/changes.rst`에서
> 확인하십시오.


### 2.2 커널 source 받기

예제는 LTS 커널 6.12(6.12.100 / rt20)를 씁니다. RT patch가 유지되는 커널은
[PREEMPT_RT versions](https://wiki.linuxfoundation.org/realtime/preempt_rt_versions)에서
확인하고, [커널 source](https://cdn.kernel.org/pub/linux/kernel/v6.x/)에 `linux-6.12.100.tar.xz`가,
[RT patch](https://cdn.kernel.org/pub/linux/kernel/projects/rt/6.12/)에
`patch-6.12.100-rt20.patch.xz`가 있는지 확인해 아래 변수에 지정합니다.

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

### 2.3 Signature 확인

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

### 2.4 RT patch 적용

signature 검증을 통과했으면 source tarball을 압축 해제하고 RT patch를 적용합니다.

```bash
tar xf "linux-${ver}.tar.xz"
cd "linux-${ver}"
xzcat "../patch-${ver}-${rt}.patch.xz" | patch -p1
```

### 2.5 커널 빌드 옵션 설정

현재 실행 중인 커널의 config(`/boot/config-$(uname -r)`)를 기준으로 복사합니다. CAN 드라이버를
포함한 현재 하드웨어 설정이 그대로 유지됩니다. 복사한 config에서 `CONFIG_PREEMPT_RT`를 `y`로 설정하고, 로컬에 없는
Canonical signing certificate 경로를 비운 뒤(그대로 두면 빌드가 없는 파일을 찾다 실패),
`olddefconfig`로 새 옵션을 기본값으로 설정합니다.

> [!NOTE]
> `cp`는 **지금 부팅해서 작동 중인** 커널의 config를 복사합니다. 이미 직접 빌드한 커널로
> 부팅한 상태라면 Ubuntu 기본 config가 아니라 그 커널의 config를 물려받으니, 시작점이
> 의도한 config가 맞는지 확인하십시오.

```bash
cp /boot/config-"$(uname -r)" .config
scripts/config --enable  CONFIG_PREEMPT_RT
scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""      # signing certificate 경로 비우기
scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""
make olddefconfig                                          # 위 변경 반영·새 옵션 기본값 설정
```

CAN 드라이버가 config에 남아 있는지 확인합니다.

```bash
grep -E 'CONFIG_CAN=|CONFIG_CAN_DEV|CONFIG_CAN_RAW|CONFIG_CAN_PEAK_USB|CONFIG_CAN_GS_USB' .config
```

누락됐다면 SocketCAN 코어와 어댑터 드라이버를 `m`(모듈)으로 설정하고 `olddefconfig`를 다시 실행합니다.
설정할 어댑터 드라이버는 [CAN FD 설정](04_can_fd_setup.md)이 다루는 PEAK PCAN-USB FD의 `peak_usb`와
CANable 2.0 Pro의 `gs_usb`입니다.

```bash
scripts/config --module CONFIG_CAN
scripts/config --module CONFIG_CAN_DEV
scripts/config --module CONFIG_CAN_RAW
scripts/config --module CONFIG_CAN_PEAK_USB   # ← PCAN-USB FD
scripts/config --module CONFIG_CAN_GS_USB     # ← CANable 2.0 Pro
make olddefconfig
```

다른 USB to CAN 어댑터를 쓴다면 사용하는 어댑터의 드라이버 줄을 함께 넣으십시오. 예를 들어 `CONFIG_CAN_KVASER_USB`(Kvaser),
`CONFIG_CAN_8DEV_USB`(8devices), `CONFIG_CAN_ESD_USB`(esd)가 있습니다. 전체 목록은 커널 source의
`drivers/net/can/usb/Kconfig`에 있습니다. `m`으로 설정한 드라이버는 쓰지 않으면 load되지
않으므로, 확실하지 않으면 여러 드라이버를 함께 `m`으로 설정해도 됩니다.

### 2.6 빌드와 설치

```bash
make -j$(nproc) bindeb-pkg
sudo IGNORE_PREEMPT_RT_PRESENCE=1 dpkg -i ../linux-image-*.deb ../linux-headers-*.deb
```

`IGNORE_PREEMPT_RT_PRESENCE=1`은 설치 중 DKMS 모듈(예: NVIDIA 드라이버)이 RT 커널을 감지하면
빌드를 거부하는 검사를 우회합니다. DKMS 모듈이 없으면 `IGNORE_PREEMPT_RT_PRESENCE=1`은
설정하지 않아도 됩니다.

### 2.7 새 커널로 부팅

방금 설치한 RT 커널은 기본 부팅 커널이 아닐 수 있습니다. 재부팅한 뒤 GRUB 메뉴의 **Advanced
options for Ubuntu**에서 방금 빌드한 버전을 선택하십시오. 선택하지 않고 재부팅하면 기존 커널로
부팅되어 다음 절의 검증을 통과하지 못합니다.

```bash
sudo reboot
```

이 커널을 계속 쓸 것이라면, 매번 GRUB에서 선택하지 않도록 기본 부팅 커널로
고정하는 것을 권장합니다(`/etc/default/grub`의 `GRUB_DEFAULT` 설정 후 `sudo update-grub`).

> [!WARNING]
> Secure Boot가 활성화되어 있으면 unsigned 자체 빌드 커널은 부팅이 거부됩니다("Invalid
> Signature"). UEFI/BIOS에서 Secure Boot를 해제한 뒤 다시 부팅하십시오.

### 2.8 커널 확인

재부팅 후 RT 커널이 실행 중인지 확인:

```bash
uname -a                   # 빌드한 version과 PREEMPT_RT 표기
cat /sys/kernel/realtime   # RT kernel이면 1 (없으면 RT 아님)
```

### 2.9 커널 제거

문제가 있어 되돌리려면 설치한 커널 패키지를 제거하고 재부팅합니다(버전은 `uname -r` 또는
`dpkg -l 'linux-image-*'`로 확인).

```bash
sudo dpkg -r linux-image-"${ver}"* linux-headers-"${ver}"*
sudo reboot
```

---

이어서 [CAN FD 설정](04_can_fd_setup.md)에서 interface를 `up` 상태로 전환한 뒤,
[빌드와 설치](05_installation.md)에서 wrapper를 설치하십시오.
