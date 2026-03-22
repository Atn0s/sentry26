from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='visualize',
            executable='odom_transformer',
            name='odom_transformer'
        ),
        Node(
            package='visualize',
            executable='odom_visualizer',
            name='odom_visualizer'
        )
    ])
