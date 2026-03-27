from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='mode_aggregator',
            executable='mode_aggregator_node',
            name='mode_aggregator_node',
            output='screen'
        )
    ])