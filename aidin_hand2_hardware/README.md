[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_hardware

The `ros2_control` hardware component that talks to the robot hand through the SDK, and the mock hardware component.
## Plugins

| Plugin | Role | Guide |
|---|---|---|
| `aidin_hand2_hardware/AidinHand2SystemInterface` | The hardware component that talks to the robot hand through the SDK. One per robot hand, named `{side}_hand_control` | [Operating state control](../docs/en/08_hand_operation.md) |
| `aidin_hand2_hardware/AidinHand2MockSystemInterface` | The mock hardware component, which computes the pose with the SDK kinematics without the robot hand | [Mock hardware](../docs/en/12_run_without_the_robot_hand.md) |

The hardware component settings (`can_interface`, `hand_model`, `auto_home` and others) are arguments of the
`aidin_hand2_ros2_control` macro in the `aidin_hand2_description` package
([Macro arguments](../docs/en/14_ros2_control_integration.md#4-macro-arguments)).

## Services and action

Offered by the hardware node `/{side}_hand_control` that the hardware component starts.

| Name | Type | Role | Guide |
|---|---|---|---|
| `~/run` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Start control | [Run](../docs/en/08_hand_operation.md#21-run) |
| `~/stop` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Stop control | [Stop](../docs/en/08_hand_operation.md#22-stop) |
| `~/home` | [`aidin_hand2_msgs/action/Home`](../aidin_hand2_msgs/action/Home.action) action | Home and wait for the result | [Home](../docs/en/08_hand_operation.md#23-home) |
| `~/clear_fault` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Clear `Faulted` and actuator errors | [Clear fault](../docs/en/08_hand_operation.md#24-clear-fault) |
| `~/set_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Take the current tactile values as the bias | [Set and reset the bias](../docs/en/11_tactile_sensors.md#21-set-and-reset-the-bias) |
| `~/reset_tactile_bias` | [`std_srvs/srv/Trigger`](https://docs.ros.org/en/humble/p/std_srvs/srv/Trigger.html) | Clear the tactile bias | [Set and reset the bias](../docs/en/11_tactile_sensors.md#21-set-and-reset-the-bias) |
| `~/get_tactile_bias` | [`aidin_hand2_msgs/srv/GetTactileBias`](../aidin_hand2_msgs/srv/GetTactileBias.srv) | Read the tactile bias in effect | [Read the bias](../docs/en/11_tactile_sensors.md#22-read-the-bias) |

## Parameters

ROS parameters of the hardware node, changed at run time with `ros2 param set`.

| Parameter | Role | Guide |
|---|---|---|
| `max_effort` | Effort limit per actuator | [Settings list](../docs/en/07_launch_and_configuration.md#31-setting-list) |
| `joint_position.filter_enabled`, `cutoff_freq`, `deadband` | Filter on joint position targets | [Settings list](../docs/en/07_launch_and_configuration.md#31-setting-list) |
| `joint_impedance.stiffness`, `filter_enabled`, `cutoff_freq` | Joint impedance stiffness and filter | [Settings list](../docs/en/07_launch_and_configuration.md#31-setting-list) |
| `workspace_clamp` | How a joint target outside the workspace is projected into it | [Settings list](../docs/en/07_launch_and_configuration.md#31-setting-list) |

## Guides

- [Operating state control](../docs/en/08_hand_operation.md): checking the state, the run, stop and clear fault services and the home action, recovery
- [Error messages](../docs/en/16_error_messages.md): the action for each error code in service responses and the log
- [Controller settings](../docs/en/07_launch_and_configuration.md#3-controller-settings): the parameter list and defaults, the initial values file, changing them at run time
- [Tactile sensors](../docs/en/11_tactile_sensors.md): the tactile bias services
- [Mock hardware](../docs/en/12_run_without_the_robot_hand.md): running with the mock hardware component and how it differs from the robot hand
