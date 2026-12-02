[← AIDIN Hand Gen2 ROS 2](../../README.ko.md)

# 하드웨어 셋업

로봇 핸드를 장착하고 전원과 CAN FD 케이블을 연결합니다. 이 문서를 마친 뒤
[3. 실시간 kernel 설정](03_real_time_kernel_setup.md)과 [4. CAN FD 설정](04_can_fd_setup.md)으로 진행하십시오.

## 목차

&nbsp;&nbsp;[**1. 구성품**](#1-구성품)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 준비할 것](#11-준비할-것)<br>
&nbsp;&nbsp;[**2. 마운트**](#2-마운트)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 마운팅 어댑터](#21-마운팅-어댑터)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 장착 순서](#22-장착-순서)<br>
&nbsp;&nbsp;[**3. 전원 및 케이블 연결**](#3-전원-및-케이블-연결)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.1 연결 순서](#31-연결-순서)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.2 케이블 도면](#32-케이블-도면)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3 USB to CAN FD adapter](#33-usb-to-can-fd-adapter)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.1 PEAK PCAN-USB FD](#331-peak-pcan-usb-fd)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[3.3.2 Makerbase CANable 2.0 Pro](#332-makerbase-canable-20-pro)

## 1. 구성품

로봇 핸드 한 손에 다음 구성품이 함께 제공됩니다.

| 그림 | 구성품 | 규격 | 수량 |
|---|---|---|---|
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_hand_dark.png"><img src="../assets/hardware_setup/kit/kit_hand.png" alt="Captive cable이 달린 로봇 핸드" width="240"></picture> | 로봇 핸드 | Captive cable 300 mm 일체형 | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_extension_cable_dark.png"><img src="../assets/hardware_setup/kit/kit_extension_cable.png" alt="Extension cable의 커넥터 쪽 끝" width="240"></picture> | Extension cable | 3000 mm, `MR30-FB`·`204532-0201` 커넥터 | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_adapter_dark.png"><img src="../assets/hardware_setup/kit/kit_adapter.png" alt="마운팅 어댑터" width="240"></picture> | 마운팅 어댑터 | Ø63 × 8.9 mm | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_pin_dark.png"><img src="../assets/hardware_setup/kit/kit_pin.png" alt="평행 핀" width="240"></picture> | 평행 핀 | Ø6 (+0/−0.01) × 8 mm | 1 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_m6_screw_dark.png"><img src="../assets/hardware_setup/kit/kit_m6_screw.png" alt="M6 접시머리 볼트" width="240"></picture> | 접시머리 볼트 | M6 × 12 | 4 |
| <picture><source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/kit/kit_m3_screw_dark.png"><img src="../assets/hardware_setup/kit/kit_m3_screw.png" alt="M3 접시머리 볼트" width="240"></picture> | 접시머리 볼트 | M3 × 6 | 8 |

### 1.1 준비할 것

| 항목 | 규격 | 쓰는 곳 |
|---|---|---|
| 로봇 플랜지 | ISO 9409-1-50-4-M6, Ø6 핀 구멍 | [2. 마운트](#2-마운트) |
| 전원 공급기 | DC 12 V. 구성도는 10 A 제품을 예로 듭니다 | [3. 전원 및 케이블 연결](#3-전원-및-케이블-연결) |
| USB to CAN FD adapter | 손마다 1개. 제품은 [3.3 USB to CAN FD adapter](#33-usb-to-can-fd-adapter)에 있습니다 | [3. 전원 및 케이블 연결](#3-전원-및-케이블-연결) |
| 종단저항 | 120 Ω, 손마다 1개 | [3.1 연결 순서](#31-연결-순서) |
| PC | Ubuntu 22.04 | [3. 실시간 kernel 설정](03_real_time_kernel_setup.md) |

## 2. 마운트

로봇 핸드는 마운팅 어댑터를 거쳐 로봇 플랜지에 장착합니다. 어댑터의 로봇 쪽 체결면은 **ISO 9409-1-50-4-M6**
규격입니다. 로봇 핸드의 외형 치수는 [1. 사양](01_specification.md#1-주요-사양)에 있습니다.

<img src="../assets/hardware_setup/mount/mount_parts.png" alt="로봇 핸드, 손목, M6 접시머리 볼트, 마운팅 어댑터, 평행 핀, M3 접시머리 볼트의 분해도" width="800">

### 2.1 마운팅 어댑터

치수 단위는 mm입니다.

<img src="../assets/hardware_setup/mount/mounting_adapter.png" alt="마운팅 어댑터 도면, 외경 63 mm, 볼트 구멍 PCD 50 mm" width="1000">

| 항목 | 규격 |
|---|---|
| 외경 × 두께 | Ø63 × 8.9 mm |
| 로봇 플랜지 체결 구멍 | Ø6.6 관통, 접시 Ø12.6 × 90°, PCD Ø50, 4개 |
| 핀 구멍 | Ø6 (+0.03/0), 깊이 4.5 mm |
| 손목 체결 탭 | 옆면 M3, 깊이 6 mm, 8개 |

어댑터의 3D 모델은 [STEP 파일](../assets/hardware_setup/mount/mounting_adapter.step)로 받을 수 있습니다.

### 2.2 장착 순서

1. 부품을 준비합니다.

   <img src="../assets/hardware_setup/mount/mount_step1.png" alt="장착 전에 펼쳐 놓은 로봇 핸드, 볼트, 마운팅 어댑터, 평행 핀과 로봇 플랜지" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

2. 로봇 플랜지의 핀 구멍에 평행 핀을 끼웁니다.

   <img src="../assets/hardware_setup/mount/mount_step2.png" alt="로봇 플랜지에 끼운 평행 핀" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

3. 어댑터를 평행 핀에 맞춰 로봇 플랜지에 놓습니다.

   <img src="../assets/hardware_setup/mount/mount_step3.png" alt="평행 핀에 맞춰 로봇 플랜지에 놓은 어댑터" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

4. M6 × 12 볼트 4개로 어댑터를 고정합니다.

   <img src="../assets/hardware_setup/mount/mount_step4.png" alt="어댑터를 고정한 M6 볼트 4개" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

5. 로봇 핸드의 손목을 어댑터에 끼웁니다.

   <img src="../assets/hardware_setup/mount/mount_step5.png" alt="어댑터에 끼운 로봇 핸드의 손목" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

6. M3 × 6 볼트 8개로 손목 옆면을 고정합니다.

   <img src="../assets/hardware_setup/mount/mount_step6.png" alt="손목 옆면에 체결한 M3 볼트" width="450">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/common/divider_dark.svg">
  <img src="../assets/common/divider.svg" alt="" width="100%" height="1">
</picture>

장착을 마치면 로봇 핸드 하단에서 나오는 케이블이 장착면에 끼이거나 당겨지지 않도록 배치합니다.

## 3. 전원 및 케이블 연결

로봇 핸드에 달린 Captive cable과 Extension cable을 결합한 뒤, Extension cable 끝의 전원선을 전원 공급기에,
CAN FD 신호선을 USB to CAN FD adapter에 연결합니다. 다음 그림에서 노란색 테두리는 로봇 핸드 쪽 커넥터,
주황색 테두리는 Extension cable 쪽 커넥터입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/hardware_setup_dark.png">
  <img src="../assets/hardware_setup/connection/hardware_setup.png" alt="Captive cable과 Extension cable을 거쳐 전원 공급기와 USB to CAN FD adapter에 연결한 구성" width="900">
</picture>

### 3.1 연결 순서

1. 전원 공급기의 출력을 끈 상태에서 연결을 시작합니다.
2. Captive cable의 `MR30-M` 커넥터와 Extension cable의 `MR30-FB` 커넥터를 연결합니다.
3. Captive cable의 `214525-2021` 커넥터와 Extension cable의 `204532-0201` 커넥터를 연결합니다.
4. Extension cable의 피복을 벗긴 끝단을 선 색에 따라 연결합니다.

   | 신호 | 선 색 | 연결 대상 |
   |---|---|---|
   | `V+` | 빨강 | 전원 공급기의 `+` 단자 |
   | `FG` | 흰색 | 전원 공급기 또는 장비의 프레임 접지 단자 |
   | `V-` | 검정 | 전원 공급기의 `-` 단자 |
   | `CANH` | 노랑 | USB to CAN FD adapter의 `CAN_H` 단자 |
   | `CANL` | 초록 | USB to CAN FD adapter의 `CAN_L` 단자 |

   `FG` 선과 `V-` 선은 서로 다른 선입니다. USB to CAN FD adapter의 단자 배열은 제조사 자료를 따르십시오.

5. 로봇 핸드 안에 120 Ω 종단저항이 들어 있으므로, 반대쪽 끝인 USB to CAN FD adapter 쪽의 `CAN_H`와 `CAN_L` 사이에
   120 Ω 종단저항을 연결합니다.
6. 전원을 켜기 전에 `CANH` 선과 `CANL` 선 사이의 저항을 재어 약 60 Ω인지 확인합니다. 약 40 Ω이면 종단저항이 하나 더
   연결된 것입니다. USB to CAN FD adapter의 내장 종단저항이 켜져 있으면 끄고, 120 Ω 종단저항이 로봇 핸드와 adapter
   쪽에 하나씩만 남게 합니다.
7. USB to CAN FD adapter를 PC의 USB 포트에 연결합니다.
8. 전원 전압과 배선의 극성을 확인한 뒤 전원 공급기의 출력을 켭니다.
9. [4. CAN FD 설정](04_can_fd_setup.md)에서 interface를 활성화하고 수신 프레임을 확인합니다.

양손을 쓰면 왼손과 오른손을 서로 다른 USB to CAN FD adapter에 연결합니다.

### 3.2 케이블 도면

치수 단위는 mm입니다.

**Captive cable(300 mm)**

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/cable_captive_dark.png">
  <img src="../assets/hardware_setup/connection/cable_captive.png" alt="길이 300 mm인 Captive cable 도면" width="1000">
</picture>

외부 커넥터의 규격: [`MR30-M` 커넥터](https://www.china-amass.com/biao/165.html), [`214525-2021` 커넥터](https://www.molex.com/en-us/products/part-detail/2145252021)

**Extension cable(3000 mm)**

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/hardware_setup/connection/cable_extension_dark.png">
  <img src="../assets/hardware_setup/connection/cable_extension.png" alt="길이 3000 mm인 Extension cable 도면" width="1000">
</picture>

로봇 핸드 쪽 커넥터의 규격: [`MR30-FB` 커넥터](https://www.china-amass.com/biao/165.html), [`204532-0201` 커넥터](https://www.molex.com/en-us/products/part-detail/2045320201)

### 3.3 USB to CAN FD adapter

[4. CAN FD 설정](04_can_fd_setup.md)은 다음 두 adapter를 다룹니다.

#### 3.3.1 PEAK PCAN-USB FD

- 권장 제품입니다. 연결하면 바로 사용합니다.
- Linux driver: `peak_usb`
- 제조사 자료: [제품 페이지와 매뉴얼](https://www.peak-system.com/products/hardware/external-pc-interfaces/pcan-usb-fd/)

#### 3.3.2 Makerbase CANable 2.0 Pro

- 처음 한 번 펌웨어를 설치해야 합니다.
- USB Type-A 단자 모델을 기준으로 합니다.
- Linux driver: `gs_usb`. kernel 5.18 이상이 필요합니다.
- 제조사 자료: [제품 페이지](https://makerbase3d.com/product/makerbase-canable-2-0-usb-to-can-adapter-analyzer-canfd-slcan-socketcan-candlelight-klipper/)

펌웨어는 다음 순서로 설치합니다.

1. `dfu-util` package를 설치합니다.

   ```bash
   sudo apt install -y dfu-util
   ```

2. 펌웨어 파일을 받습니다.

   ```bash
   wget https://github.com/aidinrobotics/aidin-hand2-sdk/raw/main/firmware/canable2/CANable2_MKS_fw.bin
   ```

3. adapter의 USB를 뺀 상태에서 보드의 BOOT 핀 두 개를 점퍼로 연결하고 USB를 연결합니다. `lsusb` 출력에 `0483:df11`이
   보이면 됩니다.
4. 펌웨어를 설치합니다.

   ```bash
   sudo dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D CANable2_MKS_fw.bin
   ```

5. USB를 빼고 BOOT 핀의 점퍼를 뺀 뒤 USB를 다시 연결합니다. [4.1.2 Interface 찾기](04_can_fd_setup.md#12-interface-찾기)에서
   `driver`가 `gs_usb`인지 확인합니다.
