[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_bringup

Launch files and configuration files that start the robot hand, the mock hardware component, and the controllers.
## Launch files

| File | Role | Guide |
|---|---|---|
| `aidin_hand2.launch.py` | Runs the robot hand on its own | [Arguments](../docs/en/07_launch_and_configuration.md#2-arguments) |
| `aidin_hand2_mock.launch.py` | Runs the mock hardware component without the robot hand | [Launch](../docs/en/12_run_without_the_robot_hand.md#2-run) |
| `aidin_hand2_controllers.launch.py` | Spawns only the controllers into a running controller_manager | [Include the controller launch](../docs/en/14_ros2_control_integration.md#2-add-an-include-to-a-launch-file) |

## Config files

| File | Role | Guide |
|---|---|---|
| `config/hand_bringup.yaml` | Default launch arguments of `aidin_hand2.launch.py` | [Argument file](../docs/en/07_launch_and_configuration.md#222-argument-file) |
| `config/controllers.yaml` | Controller list and settings, and the initial hardware component settings | [Controller settings](../docs/en/07_launch_and_configuration.md#3-controller-settings) |
| `config/controllers_mock.yaml` | Controller list that `aidin_hand2_mock.launch.py` uses | [Launch](../docs/en/12_run_without_the_robot_hand.md#2-run) |

## Guides

- [First run](../docs/en/06_first_run.md): the first run of the robot hand
- [Launch and configuration](../docs/en/07_launch_and_configuration.md): launch arguments and defaults, config files
- [Mock hardware](../docs/en/12_run_without_the_robot_hand.md): `aidin_hand2_mock.launch.py`
- [ros2_control integration](../docs/en/14_ros2_control_integration.md): the controllers in your robot's launch
