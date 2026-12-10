# Copyright (c) AIDIN ROBOTICS Inc.
# SPDX-License-Identifier: Apache-2.0
import sys

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument('address', default_value='127.0.0.1'),
        DeclareLaunchArgument('open_browser', default_value='true',
                              description='Open the default browser on the launch PC.'),
        DeclareLaunchArgument('port', default_value='48762'),
        DeclareLaunchArgument('controller_manager', default_value='/controller_manager'),
        Node(package='aidin_hand2_dashboard', executable='aidin_hand2_dashboard',
             output='screen', parameters=[{
                 'address': LaunchConfiguration('address'),
                 'port': ParameterValue(LaunchConfiguration('port'), value_type=int),
                 'controller_manager': LaunchConfiguration('controller_manager'),
             }]),
        ExecuteProcess(
            cmd=[sys.executable,
                 PathJoinSubstitution([FindPackageShare('aidin_hand2_dashboard'),
                                       'scripts', 'open_browser.py']),
                 '--address', LaunchConfiguration('address'),
                 '--port', LaunchConfiguration('port')],
            condition=IfCondition(LaunchConfiguration('open_browser')), output='screen'),
    ])
