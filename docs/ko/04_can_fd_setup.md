[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/04_can_fd_setup.md) | 한국어

# CAN FD 설정

ROS 2 wrapper는 USB to CAN FD adapter를 통해 Linux SocketCAN으로 AIDIN Hand Gen2와 통신합니다(nominal
1 Mbit/s, data phase 5 Mbit/s). 이 문서는 **PEAK PCAN-USB FD**와 **CANable 2.0 Pro** 두 어댑터를 다룹니다. CANable 2.0 Pro는
펌웨어를 설치한 뒤 사용합니다. 사용하는 어댑터를 찾아 CAN FD를 활성화하고 `up` 상태로 전환하며,
wrapper가 찾은 interface를 사용하도록 설정하는 것까지 다룹니다.

## 목차

&nbsp;&nbsp;[**1. Interface 설정**](#1-interface-설정)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 드라이버 확인](#11-드라이버-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.2 Interface 찾기](#12-interface-찾기)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.3 Interface 활성화](#13-interface-활성화)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.4 연결 확인](#14-연결-확인)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.5 CAN ID](#15-can-id)<br>
&nbsp;&nbsp;[**2. Wrapper에서 interface 사용**](#2-wrapper에서-interface-사용)

## 1. Interface 설정

어댑터의 커널 드라이버를 확인하고, AIDIN Hand Gen2가 연결된 interface를 찾아 CAN FD를 활성화하고 `up` 상태로 전환한 뒤,
들어오는 프레임으로 각 interface가 어느 side인지 확인합니다.

이 절에서 사용하는 도구를 설치합니다.

```bash
sudo apt install -y can-utils ethtool gawk
```

### 1.1 드라이버 확인

드라이버 모듈이 없으면 어댑터를 연결해도 CAN 네트워크 device가 등록되지 않습니다.

```bash
modinfo peak_usb | head -2       # PEAK PCAN-USB FD
modinfo gs_usb   | head -2       # CANable 2.0 Pro
```

사용하는 어댑터의 드라이버에서 `filename`이 출력되면 드라이버 모듈이 있는 것입니다. Ubuntu 22.04·24.04 커널은 두 드라이버를 모듈로
포함하며 어댑터 연결 시 자동으로 load하므로 별도 설치가 필요하지 않습니다. 다만 `gs_usb` 드라이버는 커널 5.18
이상에서 CAN FD를 지원하므로, CANable 2.0 Pro는 Ubuntu 22.04의 기본 커널(5.15)에서는 쓸 수 없습니다.
`Module ... not found`는 실행 중인 커널에 드라이버가 없다는 뜻입니다. Ubuntu 기본 커널이라면
`sudo apt install linux-modules-extra-$(uname -r)`로 모듈 패키지를 설치하고, 직접 빌드한
커널이라면 [3.2.5 커널 빌드 옵션 설정](03_real_time_kernel_setup.md#25-커널-빌드-옵션-설정)에서
`CONFIG_CAN_PEAK_USB`와 `CONFIG_CAN_GS_USB`를 `m`으로 설정하십시오. NVIDIA Jetson Linux처럼 하드웨어
제조사가 제공한 커널에서도 두 항목이 `y` 또는 `m`으로 설정되어 있어야 합니다. 커널을 다시 빌드하는
절차는 하드웨어 제조사의 문서를 따르십시오.

### 1.2 Interface 찾기

CAN interface와 각 interface의 드라이버를 확인합니다.

```bash
ip -brief link show type can
for i in $(ip -o link show type can | awk -F': ' '{print $2}'); do
  echo "=== $i ==="; ethtool -i "$i" | grep -E '^(driver|bus-info):'
done
```

`driver`가 `peak_usb`면 PCAN-USB FD, `gs_usb`면 CANable 2.0 Pro입니다. AIDIN Hand Gen2를
왼손·오른손 모두 연결했다면 interface 2개가 출력됩니다. 출력된 interface 이름(예: `can0`·`can1`)을 확인합니다.

### 1.3 Interface 활성화

[4.1.2 Interface 찾기](#12-interface-찾기)에서 찾은 interface를 AIDIN Hand Gen2의 bitrate로 설정하고, CAN FD를
활성화해 `up` 상태로 전환합니다. 이 단계에서는 side를 알 필요가 없습니다. 찾은 interface를 모두 `up` 상태로 전환한 뒤
[4.1.4 연결 확인](#14-연결-확인)에서 판별합니다. 아래는 `can0`과 `can1` 두 개인 경우입니다.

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
# <FD> = CAN FD, ERROR-ACTIVE = 정상 버스, berr-counter 0 = error 안 오름
can <FD> state ERROR-ACTIVE (berr-counter tx 0 rx 0)
# nominal: bitrate 1 Mbit/s, sample-point 0.875
  bitrate 1000000 sample-point 0.875
# data phase: bitrate 5 Mbit/s, sample-point 0.875
  dbitrate 5000000 dsample-point 0.875
```

`state`가 `BUS-OFF`·`ERROR-PASSIVE`이거나 `berr-counter`가 계속 오르면 CAN 케이블 연결·termination·bitrate를
점검합니다.

AIDIN Hand Gen2가 연결·전원 On이면 state 프레임이 주기적으로 들어옵니다. `candump`로 실제 프레임을
확인합니다.

```bash
candump "$CAN"
```

들어오는 ID의 첫 자리로 어느 side인지 확인합니다. **왼손은 `0x2xx`**(`221` 등), **오른손은
`0x1xx`**(`121` 등)로 시작합니다.

AIDIN Hand Gen2가 연결되지 않았거나 전원이 꺼져 있으면 프레임이 들어오지 않고 RX packet 수는 0으로
유지됩니다. 연결하고 전원을 켠 뒤 다시 확인하십시오.

각 state 프레임은 500 Hz로 들어옵니다. ID별 수신 rate를 실시간으로 보려면 아래 명령어를 실행합니다
(Ctrl-C로 종료).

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

state 프레임 4개(왼손 `0x221` ~ `0x224`, 오른손 `0x121` ~ `0x124`)가 각각 500 Hz로 표시되면 정상입니다. 최근 1 s
동안 받은 프레임 수를 세므로 표시값이 1~2 Hz 오르내릴 수 있습니다.

> [!NOTE]
> CAN interface 이름(`can0`·`can1`)은 Linux가 어댑터를 감지한 순서대로 붙으므로, 어댑터를 다시
> 꽂거나 재부팅하면 왼손·오른손과 interface 이름의 대응이 바뀔 수 있습니다. 대응이 바뀐 뒤에는 `candump`로
> 다시 확인하십시오.

### 1.5 CAN ID

AIDIN Hand Gen2가 사용하는 표준 CAN ID(11-bit)는 다음과 같습니다.

| 손 | CAN ID |
|---|---|
| 왼손 | `0x211` ~ `0x215`, `0x221` ~ `0x224`, `0x231` ~ `0x238` |
| 오른손 | `0x111` ~ `0x115`, `0x121` ~ `0x124`, `0x131` ~ `0x138` |

## 2. Wrapper에서 interface 사용

1절에서 확인한 interface 이름은 launch 인자 `left_hand_interface`·`right_hand_interface`로 지정합니다. 기본값은
`left_hand_interface` 인자가 `can0`, `right_hand_interface` 인자가 `can1`이며,
인자를 지정하는 방법은 [7.2 인자](07_launch_and_configuration.md#2-인자)에 있습니다.

이어서 [빌드와 설치](05_installation.md)에서 wrapper를 설치하십시오.
