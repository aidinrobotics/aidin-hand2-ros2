[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# CAN FD 설정

SDK는 USB to CAN FD adapter를 통해 Linux SocketCAN으로 AIDIN Hand Gen2와 통신합니다(nominal
1 Mbit/s, data phase 5 Mbit/s). 이 문서는 **PEAK PCAN-USB FD**와 **CANable 2.0 Pro** 두 adapter를 다룹니다. CANable 2.0 Pro는
[2.3.3.2 Makerbase CANable 2.0 Pro](02_hardware_setup.md#332-makerbase-canable-20-pro)대로 펌웨어를 설치한 뒤 사용합니다. 사용하는 adapter를 찾아 bitrate를 지정하고 CAN FD를 활성화한 뒤,
수신 프레임으로 연결된 로봇 핸드의 좌우를 확인합니다. 설정 절차는 SDK 문서의
[CAN FD 설정](https://github.com/aidinrobotics/aidin-hand2-sdk/blob/main/docs/ko/04_can_fd_setup.md)과
같은 내용입니다. 먼저 [2. 하드웨어 셋업](02_hardware_setup.md)으로 로봇 핸드와 adapter를 연결하십시오.

## 목차

&nbsp;&nbsp;[**1. Interface 설정**](#1-interface-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 Driver 확인](#11-driver-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Interface 찾기](#12-interface-찾기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Interface 활성화](#13-interface-활성화)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.4 연결 확인](#14-연결-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.5 CAN ID](#15-can-id)<br>
&nbsp;&nbsp;[**2. 수신 주기 확인**](#2-수신-주기-확인)

## 1. Interface 설정

이 문서의 명령어에 필요한 `can-utils`·`ethtool`·`gawk` package를 설치합니다. `can-utils`는 `candump` 명령어를,
`ethtool`은 adapter의 driver를 조회하는 `ethtool` 명령어를, `gawk`는 [4.2 수신 주기 확인](#2-수신-주기-확인)에서
수신 주파수를 계산하는 `gawk` 명령어를 제공합니다.

```bash
sudo apt update
sudo apt install -y can-utils ethtool gawk
```

adapter의 kernel driver를 확인하고, AIDIN Hand Gen2가 연결된 interface를 찾아 bitrate를 지정하고 CAN FD를 활성화한 뒤,
들어오는 프레임으로 각 interface가 어느 side인지 확인합니다.

### 1.1 Driver 확인

driver 모듈이 없으면 adapter를 연결해도 CAN 네트워크 device가 등록되지 않습니다.

```bash
modinfo peak_usb | head -2       # PEAK PCAN-USB FD
modinfo gs_usb   | head -2       # CANable 2.0 Pro
```

사용하는 adapter의 driver에서 `filename`이 출력되면 됩니다. Ubuntu 22.04·24.04 kernel은 두 driver를 모듈로
포함하며 adapter 연결 시 자동으로 load하므로 별도 설치가 필요하지 않습니다. 다만 `gs_usb` driver는 kernel 5.18
이상에서 CAN FD를 지원하므로, CANable 2.0 Pro는 Ubuntu 22.04의 기본 kernel(5.15)에서는 쓸 수 없습니다.
`Module ... not found`는 실행 중인 kernel에 driver가 없다는 뜻입니다. Ubuntu 기본 kernel이라면
`sudo apt install linux-modules-extra-$(uname -r)`로 모듈 패키지를 설치하고, 직접 빌드한
kernel이라면 [3.1.5 Kernel 빌드 옵션 설정](03_real_time_kernel_setup.md#15-kernel-빌드-옵션-설정)에서
`CONFIG_CAN_PEAK_USB`와 `CONFIG_CAN_GS_USB`를 `m`으로 설정하십시오. NVIDIA Jetson Linux처럼 하드웨어
제조사가 제공한 kernel에서도 두 항목이 `y` 또는 `m`으로 설정되어 있어야 합니다. kernel을 다시 빌드하는
절차는 하드웨어 제조사의 문서를 따르십시오.

### 1.2 Interface 찾기

CAN interface와 각 interface의 driver를 확인합니다.

```bash
ip -brief link show type can
for i in $(ip -o link show type can | awk -F': ' '{print $2}'); do
  echo "=== $i ==="; ethtool -i "$i" | grep -E '^(driver|bus-info):'
done
```

`driver`가 `peak_usb`면 PCAN-USB FD, `gs_usb`면 CANable 2.0 Pro입니다. AIDIN Hand Gen2를
왼손·오른손 모두 연결했다면 interface 2개가 출력됩니다. 출력된 interface 이름(예: `can0`·`can1`)을 확인합니다.

### 1.3 Interface 활성화

[4.1.2 Interface 찾기](#12-interface-찾기)에서 찾은 interface에 AIDIN Hand Gen2의 bitrate를 지정하고 CAN FD를
활성화한 뒤 `up` 상태로 전환합니다. 이 단계에서는 side를 알 필요가 없습니다. 찾은 interface를 모두 `up` 상태로 전환한 뒤
[4.1.4 연결 확인](#14-연결-확인)에서 판별합니다. 아래는 `can0`과 `can1` 두 개인 경우입니다.

`can0`에 bitrate를 지정하고 CAN FD를 활성화한 뒤 `up` 상태로 전환합니다.

```bash
sudo ip link set can0 down 2>/dev/null || true
sudo ip link set can0 type can \
  bitrate 1000000 sample-point 0.875 sjw 10 \
  dbitrate 5000000 dsample-point 0.875 dsjw 2 \
  fd on
sudo ip link set can0 up
sudo ip link set can0 txqueuelen 1000
```

두 번째 adapter도 사용한다면 `can1`에도 같은 명령어를 실행합니다.

```bash
sudo ip link set can1 down 2>/dev/null || true
sudo ip link set can1 type can \
  bitrate 1000000 sample-point 0.875 sjw 10 \
  dbitrate 5000000 dsample-point 0.875 dsjw 2 \
  fd on
sudo ip link set can1 up
sudo ip link set can1 txqueuelen 1000
```

### 1.4 연결 확인

interface 하나씩 확인합니다. 확인할 interface를 지정합니다(`can0`부터, 이어서 `can1`).

```bash
CAN=can0                       # 확인할 interface
```

link 상태를 확인합니다.

```bash
ip -details -statistics link show "$CAN"
```

출력에서 아래 줄과 값을 확인합니다.

```text
# <FD> = CAN FD, ERROR-ACTIVE = 정상 버스, berr-counter 0 = bus error 없음
can <FD> state ERROR-ACTIVE (berr-counter tx 0 rx 0)
# nominal: bitrate 1 Mbit/s, sample-point 0.875
  bitrate 1000000 sample-point 0.875
# data phase: bitrate 5 Mbit/s, sample-point 0.875
  dbitrate 5000000 dsample-point 0.875
```

`state`가 `BUS-OFF`·`ERROR-PASSIVE`이거나 `berr-counter`가 계속 오르면 CAN cable 연결·termination·bitrate를
점검합니다.

AIDIN Hand Gen2를 연결하고 전원을 켜면 state 프레임이 주기적으로 들어옵니다. `candump`로 프레임을
확인하고 `Ctrl-C`로 종료합니다.

```bash
candump "$CAN"
```

들어오는 ID의 첫 자리로 어느 side인지 확인합니다. **왼손은 `0x2xx`**(`221` 등), **오른손은
`0x1xx`**(`121` 등)로 시작합니다.

AIDIN Hand Gen2가 연결되지 않았거나 전원이 꺼져 있으면 프레임이 들어오지 않고 RX packet 수는 0으로
유지됩니다. 연결하고 전원을 켠 뒤 다시 확인하십시오.

> [!NOTE]
> CAN interface 이름(`can0`·`can1`)은 Linux가 adapter를 감지한 순서대로 붙습니다. 그래서 adapter를 다시
> 꽂거나 재부팅하면 왼손·오른손과 interface 이름의 대응이 바뀔 수 있습니다. 대응이 바뀐 뒤에는 `candump`로
> 다시 확인하십시오.

### 1.5 CAN ID

AIDIN Hand Gen2가 사용하는 표준 CAN ID(11-bit)는 다음과 같습니다.

| 손 | CAN ID |
|---|---|
| 왼손 | `0x211`~`0x215`, `0x221`~`0x224`, `0x231`~`0x238` |
| 오른손 | `0x111`~`0x115`, `0x121`~`0x124`, `0x131`~`0x138` |

## 2. 수신 주기 확인

기본 수신 확인을 마친 뒤 프레임별 주기를 더 확인하려면 다음 명령어를 사용합니다.
앞 절에서 지정한 `CAN` 변수를 같은 터미널에서 사용합니다.

각 state 프레임은 500 Hz로 들어옵니다. 다음 명령어로 ID별 수신 주파수를 확인하고 `Ctrl-C`로 종료합니다.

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

state 프레임 4개(왼손 `0x221`~`0x224`, 오른손 `0x121`~`0x124`)가 각각 500 Hz로 표시되면 정상입니다. 최근 1초
동안 받은 프레임 수를 세므로 표시값이 1~2 Hz 오르내릴 수 있습니다.

설정한 interface 이름과 확인한 좌우 구분을 기록하십시오.
wrapper 설치 전이라면 [5. 빌드와 설치](05_installation.md)로, 설치를 마쳤다면
[6. 첫 실행](06_first_run.md)으로 진행합니다.
