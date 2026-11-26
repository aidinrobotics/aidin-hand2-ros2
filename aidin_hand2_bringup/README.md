[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_bringup

Launch files and configuration files that start the robot hand, the mock hardware component, the controllers and the GUI bridge.
The guides are in Korean.

## Launch files

| File | Role | Guide |
|---|---|---|
| `aidin_hand2.launch.py` | Runs the robot hand on its own | [Arguments](../docs/ko/07_launch_and_configuration.md#2-인자) |
| `aidin_hand2_mock.launch.py` | Runs the mock hardware component without the robot hand | [Launch](../docs/ko/12_run_without_the_robot_hand.md#2-실행) |
| `aidin_hand2_controllers.launch.py` | Spawns only the controllers into a running controller_manager | [Include the controller launch](../docs/ko/14_ros2_control_integration.md#2-launch-파일에-include-추가) |
| `gui_bridge.launch.py` | Runs the rosbridge the GUI connects to | [GUI bridge](../docs/ko/07_launch_and_configuration.md#4-gui-bridge) |

## Config files

| File | Role | Guide |
|---|---|---|
| `config/hand_bringup.yaml` | Default launch arguments of `aidin_hand2.launch.py` | [Argument file](../docs/ko/07_launch_and_configuration.md#222-인자-파일) |
| `config/controllers.yaml` | Controller list and settings, and the initial hardware component settings | [Controller settings](../docs/ko/07_launch_and_configuration.md#3-controller-설정) |
| `config/controllers_mock.yaml` | Controller list that `aidin_hand2_mock.launch.py` uses | [Launch](../docs/ko/12_run_without_the_robot_hand.md#2-실행) |

## Guides

- [First run](../docs/ko/06_first_run.md): the first run of the robot hand
- [Launch and configuration](../docs/ko/07_launch_and_configuration.md): launch arguments and defaults, config files, GUI bridge
- [Run without the robot hand](../docs/ko/12_run_without_the_robot_hand.md): `aidin_hand2_mock.launch.py`
- [ros2_control integration](../docs/ko/14_ros2_control_integration.md): the controllers in your robot's launch
