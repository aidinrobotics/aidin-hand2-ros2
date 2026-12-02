[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_examples

Four user controller skeletons, one for each command controller. The guides are in Korean.

## Skeletons

| Plugin | Config file | Command controller | Guide |
|---|---|---|---|
| `aidin_hand2_examples/JointPositionUpperController` | `config/upper_controllers/joint_position_upper.yaml` | `{side}_joint_position_controller` | [Provided skeletons](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/JointImpedanceUpperController` | `config/upper_controllers/joint_impedance_upper.yaml` | `{side}_joint_impedance_controller` | [Provided skeletons](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/ActuatorPositionUpperController` | `config/upper_controllers/actuator_position_upper.yaml` | `{side}_actuator_position_controller` | [Provided skeletons](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |
| `aidin_hand2_examples/ActuatorEffortUpperController` | `config/upper_controllers/actuator_effort_upper.yaml` | `{side}_actuator_effort_controller` | [Provided skeletons](../docs/ko/15_user_controllers.md#2-제공하는-skeleton) |

The `Command controller` column names the `aidin_hand2_controllers` controller whose reference interfaces the
skeleton claims.

## Guides

- [Writing a user controller](../docs/ko/15_user_controllers.md): how they connect, the provided skeletons, interface names, running and writing one
