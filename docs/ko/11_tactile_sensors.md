[← AIDIN Hand Gen2 ROS 2](../../README.ko.md) | [English](../en/11_tactile_sensors.md) | 한국어

# Tactile 센서

로봇 핸드의 tactile 값을 읽고 tactile bias를 설정하는 방법을 설명합니다.
먼저 [6. 첫 실행](06_first_run.md)을 마치십시오.

이 문서는 [`aidin_hand2_controllers`](../../aidin_hand2_controllers/README.ko.md)·[`aidin_hand2_msgs`](../../aidin_hand2_msgs/README.ko.md)·[`aidin_hand2_hardware`](../../aidin_hand2_hardware/README.ko.md)
package를 다룹니다. 예제는 왼손과 기본 node 이름을 사용하며 `{side}`는 `left` 또는 `right`입니다.

## 목차

&nbsp;&nbsp;[**1. Tactile 값**](#1-tactile-값)<br>
&nbsp;&nbsp;[**2. Bias**](#2-bias)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.1 Bias 설정과 초기화](#21-bias-설정과-초기화)<br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[2.2 Bias 읽기](#22-bias-읽기)

> [!IMPORTANT]
> 이 문서의 예제는 왼손을 다음 명령어로 실행해 둔 상태를 기준으로 합니다. `ros2 launch`는 이 터미널에서 계속 실행하고,
> 나머지 명령어는 ROS 2와 워크스페이스 환경을 적용한 다른 터미널에서 실행합니다([5.4 설치 확인](05_installation.md#4-설치-확인)).
>
> ```bash
> ros2 launch aidin_hand2_bringup aidin_hand2.launch.py \
>   use_right_hand:=false left_hand_interface:=can0 auto_home:=false
> ```

## 1. Tactile 값

tactile 값은 [`hand_state` topic](10_state.md#3-hand-state)의 `tactile_*` 필드에 있습니다. 다음은 index finger의 값을 한 번 읽는 예입니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

| 필드 | 타입 | 영역 |
|---|---|---|
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[]` | finger별 taxel. 길이 17 |
| `tactile_palm` | `int32[]` | palm taxel. 길이 58 |

- tactile 값은 센서가 송신한 raw 값이며 단위와 정규화가 없습니다. bias를 설정하면 raw 값 대신 bias와의 차이가
  저장됩니다([11.2 Bias](#2-bias)).
- tactile 센서는 100 Hz로 값을 송신합니다([1.1 주요 사양](01_specification.md#1-주요-사양)).
- `connection_mode` launch 인자가 `tactile_excluded`이면 tactile 필드의 길이는 같고 값은 모두 `0`입니다.
- taxel의 위치와 필드 인덱스의 대응은 [1.3 촉각 센서](01_specification.md#3-촉각-센서)의 그림과 표에 있습니다.

## 2. Bias

bias는 hardware node의 service 3개로 설정·초기화하고 읽습니다. service 경로는 `/{side}_hand_control/set_tactile_bias`처럼
구성됩니다.

| Service | 타입 | 호출 가능 상태 |
|---|---|---|
| `~/set_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | `Connected` · `Running` |
| `~/reset_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | `Connected` · `Running` |
| `~/get_tactile_bias` | [`aidin_hand2_msgs/srv/GetTactileBias`](../../aidin_hand2_msgs/srv/GetTactileBias.srv) | 모든 상태 |

- `~/set_tactile_bias`·`~/reset_tactile_bias` service가 요청을 거부하면 `success` 값이 `False`이고, `message` 값은
  `the log has the reason`으로 끝납니다. SDK가 `ros2 launch` 터미널에 error code가 붙은 거부 사유를 남깁니다.
  `lifecycle` 값이 `Faulted`이면 두 service 모두 거부됩니다([16.1.3 Faulted에서 거부된 호출](16_error_messages.md#13-faulted에서-거부된-호출)).

### 2.1 Bias 설정과 초기화

아무것도 로봇 핸드에 닿지 않은 상태에서 `~/set_tactile_bias` service를 호출하면 다음 cycle의 tactile raw 값이 bias로 설정되고,
이후 tactile 필드에는 bias와의 차이가 저장됩니다.

```bash
ros2 service call /left_hand_control/set_tactile_bias std_srvs/srv/Trigger
```

응답의 `success` 값이 `True`이면 bias는 다음 cycle부터 적용됩니다.

```bash
ros2 topic echo /left_hand_state_broadcaster/hand_state --once --field tactile_index
```

raw 값으로 되돌리려면 `~/reset_tactile_bias` service를 호출합니다.

```bash
ros2 service call /left_hand_control/reset_tactile_bias std_srvs/srv/Trigger
```

bias는 `~/reset_tactile_bias` service를 호출할 때까지 유지되며 `~/stop` service와 `~/clear_fault` service 뒤에도 남습니다.
`ros2 launch`를 다시 실행하면 bias가 없는 상태로 시작합니다.

### 2.2 Bias 읽기

적용된 bias 값은 `~/get_tactile_bias` service로 읽습니다.

```bash
ros2 service call /left_hand_control/get_tactile_bias aidin_hand2_msgs/srv/GetTactileBias
```

응답의 tactile 배열은 `~/set_tactile_bias`로 설정한 bias 값이고, bias가 설정되지 않았거나
`~/reset_tactile_bias` service를 호출한 뒤에는 모두 `0`입니다. 배열의 길이와 순서는 `hand_state` topic의 tactile
필드와 같습니다.

| 필드 | 타입 | 설명 |
|---|---|---|
| `success` | `bool` | 읽기 성공 여부 |
| `message` | `string` | 성공하면 `tactile bias read`, 실패하면 SDK 예외 문구 |
| `tactile_thumb` · `tactile_index` · `tactile_middle` · `tactile_ring` · `tactile_baby` | `int32[]` | finger별 taxel의 bias. 길이 17 |
| `tactile_palm` | `int32[]` | palm taxel의 bias. 길이 58 |
