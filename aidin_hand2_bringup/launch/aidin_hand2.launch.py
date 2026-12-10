# Copyright (c) AIDIN ROBOTICS Inc.
# SPDX-License-Identifier: Apache-2.0

"""AIDIN Hand Gen2 control stack on real hardware.

Starts ros2_control_node and robot_state_publisher from the xacro description and spawns
joint_state_broadcaster, then includes aidin_hand2_controllers.launch.py to spawn the hand
controllers and broadcasters.

Arguments come from config/hand_bringup.yaml, and the priority is
CLI (key:=value) > config YAML > the defaults below.

  ros2 launch aidin_hand2_bringup aidin_hand2.launch.py
  ros2 launch aidin_hand2_bringup aidin_hand2.launch.py config:=my.yaml
  ros2 launch aidin_hand2_bringup aidin_hand2.launch.py use_left_hand:=true
"""
import os

import yaml
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, OpaqueFunction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue

# Launch arguments and the defaults used when the config file has no such key
_ARG_DEFAULTS = {
    "use_left_hand": ("true", "Start the left hand."),
    "use_right_hand": ("true", "Start the right hand."),
    "left_hand_interface": ("can0", "CAN interface of the left hand."),
    "right_hand_interface": ("can1", "CAN interface of the right hand."),
    "left_hand_model": ("gen2", "Model of the left hand, gen2 or gen2b."),
    "right_hand_model": ("gen2", "Model of the right hand, gen2 or gen2b."),
    "left_hand_disabled_actuators": ("", "Left hand actuator indices to leave off, comma separated such as '0,1,2,3'. Empty leaves every actuator on."),
    "right_hand_disabled_actuators": ("", "Right hand actuator indices to leave off, comma separated. Empty leaves every actuator on."),
    "left_hand_cpu_affinity": ("-1", "Core the left hand RT loop is pinned to, -1 = unset."),
    "right_hand_cpu_affinity": ("-1", "Core the right hand RT loop is pinned to, -1 = unset."),
    "auto_home": ("true", "Home right after startup, which moves the hand."),
    "connection_mode": ("tactile_included", "Frames the hand exchanges, both hands: "
                                            "tactile_included, tactile_excluded or tactile_only."),
    "actuator_safety_policy": ("safe", "Actuator fault response, both hands: loose_safe, safe or strict_safe."),
    "tactile_safety_policy": ("loose_safe", "Tactile fault response, both hands: loose_safe, safe or strict_safe."),
    "log_level": ("info", "Log level of ros2_control_node: debug, info, warn, error or fatal. "
                          "<logger>:=<level> sets one logger, such as left_hand_control:=debug."),
    "dashboard": ("true", "Start the browser dashboard."),
    "dashboard_address": ("127.0.0.1", "Dashboard bind address."),
    "dashboard_port": ("48762", "Dashboard HTTP and WebSocket port."),
    "controllers_file": ("", "Path to the controller parameter YAML, empty uses config/controllers.yaml of this package."),
}

# Seconds the spawner waits for the controller_manager
_SPAWNER_TIMEOUT = "30"


def _load_config(path):
    """Read the config YAML as {argument: "string value"}, empty when there is no file.

    Values are stringified for xacro, bool as lowercase true or false.
    """
    if not path or not os.path.isfile(path):
        return {}
    with open(path) as f:
        raw = yaml.safe_load(f) or {}
    out = {}
    for key, value in raw.items():
        out[key] = "true" if value is True else "false" if value is False else str(value)
    return out


def _setup(context, *_):
    # The config path is itself an argument, resolved here in the OpaqueFunction
    config = _load_config(LaunchConfiguration("config").perform(context))

    # A config value becomes the argument default, and the CLI overrides that
    declared = [
        DeclareLaunchArgument(
            name, default_value=config.get(name, default), description=desc)
        for name, (default, desc) in _ARG_DEFAULTS.items()
    ]

    description_share = get_package_share_directory("aidin_hand2_description")
    bringup_share = get_package_share_directory("aidin_hand2_bringup")
    xacro_file = os.path.join(description_share, "xacro", "aidin_hand2.urdf.xacro")
    # Read here because a Node takes the file path as a plain string, CLI first as for the other arguments
    controllers_yaml = (context.launch_configurations.get("controllers_file")
                        or config.get("controllers_file")
                        or os.path.join(bringup_share, "config", "controllers.yaml"))

    use_left_hand = LaunchConfiguration("use_left_hand")
    use_right_hand = LaunchConfiguration("use_right_hand")

    robot_description = ParameterValue(
        Command([
            "xacro ", xacro_file,
            " use_left_hand:=", use_left_hand,
            " use_right_hand:=", use_right_hand,
            " left_hand_interface:=", LaunchConfiguration("left_hand_interface"),
            " right_hand_interface:=", LaunchConfiguration("right_hand_interface"),
            " left_hand_model:=", LaunchConfiguration("left_hand_model"),
            " right_hand_model:=", LaunchConfiguration("right_hand_model"),
            " left_hand_disabled_actuators:=", LaunchConfiguration("left_hand_disabled_actuators"),
            " right_hand_disabled_actuators:=", LaunchConfiguration("right_hand_disabled_actuators"),
            " left_hand_cpu_affinity:=", LaunchConfiguration("left_hand_cpu_affinity"),
            " right_hand_cpu_affinity:=", LaunchConfiguration("right_hand_cpu_affinity"),
            " auto_home:=", LaunchConfiguration("auto_home"),
            " connection_mode:=", LaunchConfiguration("connection_mode"),
            " actuator_safety_policy:=", LaunchConfiguration("actuator_safety_policy"),
            " tactile_safety_policy:=", LaunchConfiguration("tactile_safety_policy"),
        ]),
        value_type=str,
    )

    control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[{"robot_description": robot_description}, controllers_yaml],
        arguments=["--ros-args", "--log-level", LaunchConfiguration("log_level")],
        output="screen",
    )

    robot_state_publisher = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        parameters=[{"robot_description": robot_description}],
        output="screen",
    )

    # One for the whole robot
    joint_state_broadcaster = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["joint_state_broadcaster",
                   "--controller-manager", "/controller_manager",
                   "--controller-manager-timeout", _SPAWNER_TIMEOUT],
        output="screen",
    )

    controllers = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(bringup_share, "launch", "aidin_hand2_controllers.launch.py")),
        launch_arguments={
            "use_left_hand": use_left_hand,
            "use_right_hand": use_right_hand,
            "controller_manager": "/controller_manager",
            "controllers_file": controllers_yaml,
            "dashboard": LaunchConfiguration("dashboard"),
            "dashboard_address": LaunchConfiguration("dashboard_address"),
            "dashboard_port": LaunchConfiguration("dashboard_port"),
        }.items(),
    )

    return [*declared, control_node, robot_state_publisher, joint_state_broadcaster, controllers]


def generate_launch_description():
    default_config = os.path.join(
        get_package_share_directory("aidin_hand2_bringup"), "config", "hand_bringup.yaml")
    return LaunchDescription([
        DeclareLaunchArgument(
            "config", default_value=default_config,
            description="Path to the argument config YAML, whose values override the defaults."),
        OpaqueFunction(function=_setup),
    ])
