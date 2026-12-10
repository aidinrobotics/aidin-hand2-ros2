[← AIDIN Hand Gen2 ROS 2](../README.ko.md) | [English](README.md) | 한국어

# aidin_hand2_dashboard

`aidin_hand2_dashboard` package는 브라우저에서 양손의 진단과 log를 확인하고, 동작을 실행하며 controller를
전환하고 parameter를 변경하는 웹 대시보드를 제공합니다.

## 제공하는 것

| 이름 | 역할 | 문서 |
|---|---|---|
| `aidin_hand2_dashboard` node | 양손의 상태와 조작 화면 제공 | [웹 대시보드](../docs/ko/18_dashboard.md) |
| [`dashboard.launch.py`](launch/dashboard.launch.py) | 실행 중인 시스템에 대시보드 연결 | [실행](../docs/ko/18_dashboard.md#1-실행) |

## 관련 문서

- [동작과 상태 제어](../docs/ko/08_hand_operation.md): 시작·정지·호밍·오류 복구
- [제어 모드와 명령](../docs/ko/09_commands.md): controller별 명령과 설정
- [웹 대시보드](../docs/ko/18_dashboard.md): 실행·접속 주소·네트워크 설정
