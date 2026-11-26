[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_hardware

The `ros2_control` hardware component that talks to the robot hand through the SDK, and the mock hardware component.
The guides are in Korean.

## Plugins

| Plugin | Role | Guide |
|---|---|---|
| `aidin_hand2_hardware/AidinHand2SystemInterface` | The hardware component that talks to the robot hand through the SDK. One per robot hand, named `{side}_hand_control` | [Hand operation](../docs/ko/08_hand_operation.md) |
| `aidin_hand2_hardware/AidinHand2MockSystemInterface` | The mock hardware component, which computes the pose with the SDK kinematics without the robot hand | [Run without the robot hand](../docs/ko/12_run_without_the_robot_hand.md) |

The hardware component settings (`can_interface`, `hand_model`, `auto_home` and others) are arguments of the
`aidin_hand2_ros2_control` macro in the `aidin_hand2_description` package
([Macro arguments](../docs/ko/14_ros2_control_integration.md#4-매크로-인자)).

## Services

Offered by the hardware node `/{side}_hand_control` that the hardware component starts.

| Service | Type | Role | Guide |
|---|---|---|---|
| `~/run` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Start control | [Run](../docs/ko/08_hand_operation.md#21-run) |
| `~/stop` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Stop with a quick stop | [Stop](../docs/ko/08_hand_operation.md#22-stop) |
| `~/home` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Start homing | [Home](../docs/ko/08_hand_operation.md#23-home) |
| `~/reconnect` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Reconnect from `Faulted` | [Reconnect](../docs/ko/08_hand_operation.md#24-reconnect) |
| `~/set_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Take the current tactile values as the bias | [Set and reset the bias](../docs/ko/11_tactile_sensors.md#21-bias-설정과-초기화) |
| `~/reset_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Clear the tactile bias | [Set and reset the bias](../docs/ko/11_tactile_sensors.md#21-bias-설정과-초기화) |
| `~/get_tactile_bias` | [`aidin_hand2_msgs/srv/GetTactileBias`](../aidin_hand2_msgs/srv/GetTactileBias.srv) | Read the tactile bias in effect | [Read the bias](../docs/ko/11_tactile_sensors.md#22-bias-읽기) |

## Parameters

ROS parameters of the hardware node, changed at run time with `ros2 param set`.

| Parameter | Role | Guide |
|---|---|---|
| `max_effort` | Effort limit per actuator | [Settings list](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |
| `joint_position_controller.filter_enabled`, `cutoff_freq`, `deadband` | Filter on joint position targets | [Settings list](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |
| `joint_impedance_controller.stiffness`, `filter_enabled`, `cutoff_freq` | Joint impedance stiffness and filter | [Settings list](../docs/ko/07_launch_and_configuration.md#31-설정-목록) |

## Guides

- [Hand operation](../docs/ko/08_hand_operation.md): checking the state, the run, stop, homing and reconnect services, recovery
- [Controller settings](../docs/ko/07_launch_and_configuration.md#3-controller-설정): the parameter list and defaults, the initial values file, changing them at run time
- [Tactile sensors](../docs/ko/11_tactile_sensors.md): the tactile bias services
- [Run without the robot hand](../docs/ko/12_run_without_the_robot_hand.md): running with the mock hardware component and how it differs from the robot hand
