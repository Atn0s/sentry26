#!/usr/bin/env python3

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    """Generate launch description for test_communication node"""
    
    # Declare launch arguments
    declare_publish_chassis_mode = DeclareLaunchArgument(
        'publish_chassis_mode',
        default_value='true',
        description='Enable chassis/mode_cmd publisher'
    )
    
    declare_publish_gimbal_scan = DeclareLaunchArgument(
        'publish_gimbal_scan',
        default_value='true',
        description='Enable gimbal/scan_cmd publisher'
    )
    
    declare_publish_rate = DeclareLaunchArgument(
        'publish_rate',
        default_value='1.0',
        description='Publisher rate in Hz'
    )
    
    declare_chassis_mode_value = DeclareLaunchArgument(
        'chassis_mode_value',
        default_value='0',
        description='Chassis mode value (0: Normal, 1: Gyro)'
    )
    
    declare_gimbal_scan_value = DeclareLaunchArgument(
        'gimbal_scan_value',
        default_value='false',
        description='Gimbal scan enable value (true/false)'
    )
    declare_publish_sentry_mode = DeclareLaunchArgument(
        'publish_sentry_mode',
        default_value='false',
        description='Enable /sentry_mode publisher'
    )
    
    declare_sentry_mode_value = DeclareLaunchArgument(
        'sentry_mode_value',
        default_value='3',
        description='Sentry mode value (1: Attack, 2: Defense, 3: Move)'
    )
        # Create node
    test_publisher_node = Node(
        package='test_communication',
        executable='test_publisher_node.py',
        name='test_communication_publisher',
        parameters=[
            {
                'publish_chassis_mode': LaunchConfiguration('publish_chassis_mode'),
                'publish_gimbal_scan': LaunchConfiguration('publish_gimbal_scan'),
                'publish_sentry_mode': LaunchConfiguration('publish_sentry_mode'),
                'publish_rate': LaunchConfiguration('publish_rate'),
                'chassis_mode_value': LaunchConfiguration('chassis_mode_value'),
                'gimbal_scan_value': LaunchConfiguration('gimbal_scan_value'),
                'sentry_mode_value': LaunchConfiguration('sentry_mode_value'),
            }
        ],
        output='screen'
    )
    
    return LaunchDescription([
        declare_publish_chassis_mode,
        declare_publish_gimbal_scan,
        declare_publish_sentry_mode,
        declare_publish_rate,
        declare_chassis_mode_value,
        declare_gimbal_scan_value,
        declare_sentry_mode_value,
        test_publisher_node,
    ])
