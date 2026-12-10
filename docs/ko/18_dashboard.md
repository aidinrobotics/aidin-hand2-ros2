[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/18_dashboard.md) | 한국어

# 웹 대시보드

웹 대시보드를 실행하고 브라우저 접속 주소를 지정합니다.
먼저 [6. 첫 실행](06_first_run.md)을 마치고 로봇 핸드를 실행한 터미널을 유지하십시오.

이 문서는 다음 package를 다룹니다.

- [`aidin_hand2_dashboard`](../../aidin_hand2_dashboard/README.ko.md): 웹 화면과 조작
- [`aidin_hand2_bringup`](../../aidin_hand2_bringup/README.ko.md): 대시보드를 함께 실행하는 launch 파일

## 목차

&nbsp;&nbsp;[**1. 실행**](#1-실행)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[1.1 단독 실행](#11-단독-실행)<br>
&nbsp;&nbsp;[**2. 다른 PC에서 접속**](#2-다른-pc에서-접속)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 SSH 터널](#21-ssh-터널)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 내부망 직접 접속](#22-내부망-직접-접속)

## 1. 실행

[`aidin_hand2.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2.launch.py) 또는
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py)를
실행하면 대시보드도 시작합니다. 로봇 PC의 브라우저에서 `http://127.0.0.1:48762`를 여십시오.

대시보드 실행 여부와 접속 주소는 다음 launch 인자로 지정합니다.

| 인자 | 기본값 | 설명 |
|---|---|---|
| `dashboard` | `true` | 대시보드 실행 여부. `false`이면 비활성화 |
| `dashboard_address` | `127.0.0.1` | 대시보드가 접속을 수신하는 IPv4 주소 |
| `dashboard_port` | `48762` | 브라우저 접속 포트 |

### 1.1 단독 실행

자체 launch 파일로 로봇 핸드를 실행했거나 `dashboard:=false`로 실행한 경우에는
[`dashboard.launch.py`](../../aidin_hand2_dashboard/launch/dashboard.launch.py)를 별도 터미널에서 실행하십시오.
`~/your_ws`는 설치한 워크스페이스 경로로 바꾸십시오.

```bash
source /opt/ros/humble/setup.bash
source ~/your_ws/install/setup.bash
ros2 launch aidin_hand2_dashboard dashboard.launch.py
```

서버가 준비되면 실행한 PC의 기본 브라우저가 열립니다. GUI가 없는 환경에서는 서버만 실행합니다.
자동 열기를 끄려면 `open_browser:=false` 인자를 추가하십시오. 단독 실행한 터미널에서 Ctrl-C를 누르면 대시보드가
종료됩니다. 로봇 핸드를 실행한 프로세스는 계속 실행됩니다.

단독 실행에서는 다음 인자를 사용합니다.

| 인자 | 기본값 | 설명 |
|---|---|---|
| `address` | `127.0.0.1` | 대시보드가 접속을 수신하는 IPv4 주소 |
| `port` | `48762` | 브라우저 접속 포트 |
| `open_browser` | `true` | 실행한 PC의 기본 브라우저 자동 열기 |
| `controller_manager` | `/controller_manager` | 연결할 controller manager node 경로 |

대시보드는 이름이 `left_`·`right_`로 시작하는 hand control node와 controller를 사용합니다.
controller manager의 경로가 다르면 `controller_manager` 인자로 지정하십시오.

## 2. 다른 PC에서 접속

### 2.1 SSH 터널

로봇 PC에 SSH로 접속할 수 있으면 대시보드의 기본 주소를 유지하고 SSH 터널로 연결할 수 있습니다.
다른 PC의 터미널에서 다음 명령어를 실행하십시오. `USER`는 로봇 PC의 SSH 계정으로, `ROBOT_PC`는 로봇 PC의 주소로 바꾸십시오.

```bash
ssh -N -o ExitOnForwardFailure=yes -L 127.0.0.1:48762:127.0.0.1:48762 USER@ROBOT_PC
```

SSH 명령어를 실행한 터미널을 유지하고, 같은 PC의 브라우저에서 `http://127.0.0.1:48762`를 여십시오.
SSH가 접속을 인증하고 통신을 암호화합니다. 터널을 종료하려면 SSH 명령어를 실행한 터미널에서 Ctrl-C를 누르십시오.

### 2.2 내부망 직접 접속

> [!WARNING]
> 내부망 직접 접속은 접속자 인증 없는 HTTP를 사용합니다. 대시보드 포트에 접속할 수 있는 모든 PC에서
> 로봇 핸드를 조작할 수 있으므로, 접속을 통제하는 내부망에서만 사용하십시오.

[`aidin_hand2.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2.launch.py) 또는
[`aidin_hand2_controllers.launch.py`](../../aidin_hand2_bringup/launch/aidin_hand2_controllers.launch.py)를
실행할 때 기존 명령어에 `dashboard_address:=0.0.0.0` 인자를 추가하십시오.

이미 실행 중인 대시보드가 있으면 먼저 종료하십시오. 대시보드를 단독으로 실행하는 경우에는 다음 명령어로
`address` 인자를 지정합니다.

```bash
ros2 launch aidin_hand2_dashboard dashboard.launch.py address:=0.0.0.0
```

다른 PC의 브라우저에서 `http://ROBOT_PC:48762`를 여십시오. `ROBOT_PC`는 로봇 PC의 IP 주소로 바꾸십시오.
`dashboard_port` 인자나 `port` 인자로 포트를 변경했으면 브라우저 주소의 `48762`도 변경한 포트로 바꾸십시오.
