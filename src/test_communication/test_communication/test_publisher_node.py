#!/usr/bin/env python3

import rclpy
from rclpy.node import Node
from std_msgs.msg import UInt8, Bool
import time


class TestCommunicationPublisher(Node):
    """Test node for publishing chassis/mode_cmd and gimbal/scan_cmd topics"""
    
    def __init__(self):
        super().__init__('test_communication_publisher')
        
        # Declare parameters
        self.declare_parameter('publish_chassis_mode', True)
        self.declare_parameter('publish_gimbal_scan', True)
        self.declare_parameter('publish_sentry_mode', False)
        self.declare_parameter('publish_rate', 1.0)  # Hz
        self.declare_parameter('chassis_mode_value', 0)  # 0: Normal, 1: Gyro
        self.declare_parameter('gimbal_scan_value', False)  # False or True
        self.declare_parameter('sentry_mode_value', 3)  # 1: Attack, 2: Defense, 3: Move
        
        # Get parameters
        self.publish_chassis_mode = self.get_parameter('publish_chassis_mode').value
        self.publish_gimbal_scan = self.get_parameter('publish_gimbal_scan').value
        self.publish_sentry_mode = self.get_parameter('publish_sentry_mode').value
        self.publish_rate = self.get_parameter('publish_rate').value
        self.chassis_mode_value = self.get_parameter('chassis_mode_value').value
        self.gimbal_scan_value = self.get_parameter('gimbal_scan_value').value
        self.sentry_mode_value = self.get_parameter('sentry_mode_value').value
        
        # Create publishers
        if self.publish_chassis_mode:
            self.chassis_mode_pub = self.create_publisher(
                UInt8,
                'chassis/mode_cmd',
                10
            )
            self.get_logger().info(
                f'Chassis mode publisher created (value: {self.chassis_mode_value})'
            )
        else:
            self.chassis_mode_pub = None
            
        if self.publish_gimbal_scan:
            self.gimbal_scan_pub = self.create_publisher(
                Bool,
                'gimbal/scan_cmd',
                10
            )
            self.get_logger().info(
                f'Gimbal scan publisher created (value: {self.gimbal_scan_value})'
            )
        else:
            self.gimbal_scan_pub = None
        
        if self.publish_sentry_mode:
            self.sentry_mode_pub = self.create_publisher(
                UInt8,
                '/sentry_mode',
                10
            )
            self.get_logger().info(
                f'Sentry mode publisher created (value: {self.sentry_mode_value})'
            )
        else:
            self.sentry_mode_pub = None
        
        # Create timer for periodic publishing
        if self.publish_rate > 0:
            timer_period = 1.0 / self.publish_rate  # seconds
            self.timer = self.create_timer(
                timer_period,
                self.timer_callback
            )
            self.get_logger().info(
                f'Timer created with rate {self.publish_rate} Hz'
            )
        
        self.message_count = 0
    
    def timer_callback(self):
        """Timer callback to publish messages"""
        
        # Publish chassis mode command
        if self.chassis_mode_pub is not None:
            msg = UInt8()
            msg.data = self.chassis_mode_value
            self.chassis_mode_pub.publish(msg)
        
        # Publish gimbal scan command
        if self.gimbal_scan_pub is not None:
            msg = Bool()
            msg.data = self.gimbal_scan_value
            self.gimbal_scan_pub.publish(msg)
        
        # Publish sentry mode command
        if self.sentry_mode_pub is not None:
            msg = UInt8()
            msg.data = self.sentry_mode_value
            self.sentry_mode_pub.publish(msg)
        
        self.message_count += 1
        
        if self.message_count % 10 == 0:  # Log every 10 messages
            log_msg = []
            if self.chassis_mode_pub is not None:
                log_msg.append(f'chassis_mode={self.chassis_mode_value}')
            if self.gimbal_scan_pub is not None:
                log_msg.append(f'gimbal_scan={self.gimbal_scan_value}')
            if self.sentry_mode_pub is not None:
                log_msg.append(f'sentry_mode={self.sentry_mode_value}')
            self.get_logger().info(
                f'Published message #{self.message_count}: {", ".join(log_msg)}'
            )


def main(args=None):
    rclpy.init(args=args)
    node = TestCommunicationPublisher()
    
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
