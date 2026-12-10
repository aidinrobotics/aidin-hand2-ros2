# Copyright (c) AIDIN ROBOTICS Inc.
# SPDX-License-Identifier: Apache-2.0

# Spawns the hand controllers and broadcasters on a controller_manager that is already up
# robot_description, ros2_control_node, robot_state_publisher and joint_state_broadcaster belong
# to the parent launch, which includes this one and points the controller_manager argument at its own
#
# The broadcasters and joint_position_controller come up active, the other three command
# controllers are loaded --inactive, and switch_controllers picks another mode
#
# Each spawner passes the controller type and controllers_file, so the controller_manager
# parameters need no entry for the hand controllers

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, RegisterEventHandler
from launch.conditions import IfCondition
from launch.event_handlers import OnProcessExit
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare

# Seconds the spawner waits for the controller_manager
_SPAWNER_TIMEOUT = "30"


def _spawn(controller_name, controller_type, *, condition, inactive=False):
    args = [
        controller_name,
        "--controller-manager", LaunchConfiguration("controller_manager"),
        "--controller-manager-timeout", _SPAWNER_TIMEOUT,
        "--controller-type", f"aidin_hand2_controllers/{controller_type}",
        "--param-file", LaunchConfiguration("controllers_file"),
    ]
    if inactive:
        args.append("--inactive")
    return Node(
        package="controller_manager", executable="spawner",
        arguments=args, output="screen", condition=condition,
    )


def _hand_actions(prefix, condition):
    # The command controllers claim the same command interfaces, so they spawn in sequence on
    # OnProcessExit
    # The broadcasters only read state interfaces and spawn in parallel
    joint_position = _spawn(
        f"{prefix}_joint_position_controller", "JointPositionController", condition=condition)
    inactive_chain = RegisterEventHandler(OnProcessExit(
        target_action=joint_position,
        on_exit=[
            _spawn(f"{prefix}_actuator_position_controller", "ActuatorPositionController",
                   condition=condition, inactive=True),
            _spawn(f"{prefix}_actuator_effort_controller", "ActuatorEffortController",
                   condition=condition, inactive=True),
            _spawn(f"{prefix}_joint_impedance_controller", "JointImpedanceController",
                   condition=condition, inactive=True),
        ],
    ))
    return [
        _spawn(f"{prefix}_hand_state_broadcaster", "HandStateBroadcaster", condition=condition),
        _spawn(f"{prefix}_diagnostics_broadcaster", "DiagnosticsBroadcaster", condition=condition),
        _spawn(f"{prefix}_controller_config_broadcaster", "ControllerConfigBroadcaster",
               condition=condition),
        joint_position, inactive_chain,
    ]


def generate_launch_description():
    use_left = IfCondition(LaunchConfiguration("use_left_hand"))
    use_right = IfCondition(LaunchConfiguration("use_right_hand"))

    return LaunchDescription([
        DeclareLaunchArgument("use_left_hand", default_value="true"),
        DeclareLaunchArgument("use_right_hand", default_value="true"),
        DeclareLaunchArgument("controller_manager", default_value="/controller_manager"),
        DeclareLaunchArgument("dashboard", default_value="true"),
        DeclareLaunchArgument("dashboard_address", default_value="127.0.0.1"),
        DeclareLaunchArgument("dashboard_port", default_value="48762"),
        DeclareLaunchArgument(
            "controllers_file",
            default_value=PathJoinSubstitution(
                [FindPackageShare("aidin_hand2_bringup"), "config", "controllers.yaml"]),
            description="Controller parameter YAML holding hand_side and update_rate per controller."),

        Node(
            package="aidin_hand2_dashboard", executable="aidin_hand2_dashboard",
            output="screen", condition=IfCondition(LaunchConfiguration("dashboard")),
            parameters=[{
                "address": LaunchConfiguration("dashboard_address"),
                "port": ParameterValue(LaunchConfiguration("dashboard_port"), value_type=int),
                "controller_manager": LaunchConfiguration("controller_manager"),
            }],
        ),
        *_hand_actions("left", use_left),
        *_hand_actions("right", use_right),
    ])
