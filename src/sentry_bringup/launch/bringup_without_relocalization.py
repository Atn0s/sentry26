# Copyright (c) 2018 Intel Corporation
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

import os

from ament_index_python.packages import get_package_share_directory
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, TimerAction
from launch import LaunchDescription
from launch.actions import (DeclareLaunchArgument, GroupAction,
                            IncludeLaunchDescription, SetEnvironmentVariable)
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource, FrontendLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PythonExpression
from launch_ros.actions import Node
from launch_ros.actions import PushRosNamespace
from nav2_common.launch import RewrittenYaml


def generate_launch_description():
    # Get the launch directory
    bringup_dir = get_package_share_directory('sentry_bringup')
    
    mapping = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            bringup_dir,'launch','mapping.launch.py'
            )
        )
    )
    
    start_navigation = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            bringup_dir,'launch','navigation.launch.py'
            )
        )
    )

    start_communication = Node(
        package='communication',
        executable='communication',
    )

    start_virtual_base_link = Node(
        package='virtual_base_link',
        executable='virtual_base_link_publisher',
    )

    start_mode_aggregator = Node(
            package='mode_aggregator',
            executable='mode_aggregator_node',
        )
    
    #ros2 launch rm_decision_cpp run.launch.py

    decision_dir = get_package_share_directory('rm_decision_cpp')
    start_decision = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            decision_dir,'launch','run.launch.py'
            )
        )
    )
    
    ld = LaunchDescription()

    ld.add_action(mapping)
    ld.add_action(start_virtual_base_link)
    ld.add_action(start_communication)  # 启动通信节点
    ld.add_action(start_navigation)
    ld.add_action(start_decision)

    return ld
