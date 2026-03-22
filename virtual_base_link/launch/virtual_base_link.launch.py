"""
Launch file for virtual base link publisher node.

This node creates a virtual base link frame that decouples navigation from turret rotation.
When the turret/platform rotates, the virtual_base_link stays fixed in the odom frame,
allowing Nav2 to generate consistent navigation commands.
"""

import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    # Parameters
    parent_frame = LaunchConfiguration('parent_frame')
    child_frame = LaunchConfiguration('child_frame')
    base_link_frame = LaunchConfiguration('base_link_frame')
    publish_rate = LaunchConfiguration('publish_rate')
    preserve_roll_pitch = LaunchConfiguration('preserve_roll_pitch')

    # Declare launch arguments
    declare_parent_frame = DeclareLaunchArgument(
        'parent_frame',
        default_value='odom',
        description='Parent frame (should be odom or world)')

    declare_child_frame = DeclareLaunchArgument(
        'child_frame',
        default_value='virtual_base_link',
        description='Child frame name for virtual base link')

    declare_base_link_frame = DeclareLaunchArgument(
        'base_link_frame',
        default_value='base_link',
        description='Actual base link frame to track position from')

    declare_publish_rate = DeclareLaunchArgument(
        'publish_rate',
        default_value='50.0',
        description='Rate (Hz) to publish the virtual base link transform')

    declare_preserve_roll_pitch = DeclareLaunchArgument(
        'preserve_roll_pitch',
        default_value='false',
        description='If true, preserve roll/pitch but reset yaw. If false, use identity rotation.')

    # Virtual base link publisher node
    virtual_base_link_node = Node(
        package='virtual_base_link',
        executable='virtual_base_link_publisher',
        name='virtual_base_link_publisher',
        output='screen',
        parameters=[{
            'parent_frame': parent_frame,
            'child_frame': child_frame,
            'base_link_frame': base_link_frame,
            'publish_rate': publish_rate,
            'preserve_roll_pitch': preserve_roll_pitch,
        }]
    )

    # Create launch description
    ld = LaunchDescription()

    # Add declarations
    ld.add_action(declare_parent_frame)
    ld.add_action(declare_child_frame)
    ld.add_action(declare_base_link_frame)
    ld.add_action(declare_publish_rate)
    ld.add_action(declare_preserve_roll_pitch)

    # Add node
    ld.add_action(virtual_base_link_node)

    return ld
