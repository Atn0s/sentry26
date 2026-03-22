#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from nav_msgs.msg import Odometry
import tf2_ros
import tf2_geometry_msgs
import tf_transformations
import numpy as np
from estimation_tf_pose.msg import PoseMsg  # 修改导入

class OdomTransformer(Node):
    def __init__(self):
        super().__init__('odom_transformer')
        self.odom_topic = '/fastlio/odometry'
        self.output_topic = '/estimation/pose_msg'  # 修改发布话题

        self.tf_buffer = tf2_ros.Buffer()
        self.tf_listener = tf2_ros.TransformListener(self.tf_buffer, self)

        self.pub = self.create_publisher(PoseMsg, self.output_topic, 10)
        self.sub = self.create_subscription(Odometry, self.odom_topic, self.odom_callback, 10)

    def odom_callback(self, msg: Odometry):
        try:
            transform = self.tf_buffer.lookup_transform(
                'virtual_base_link',
                msg.header.frame_id,
                rclpy.time.Time()
            )
        except (tf2_ros.LookupException, tf2_ros.ExtrapolationException):
            return

        pose_transformed = tf2_geometry_msgs.do_transform_pose(msg.pose, transform)

        q = transform.transform.rotation
        R = tf_transformations.quaternion_matrix([q.x, q.y, q.z, q.w])[:3, :3]
        v = np.array([msg.twist.twist.linear.x, msg.twist.twist.linear.y, msg.twist.twist.linear.z])
        v_rotated = R @ v

        odom_out = PoseMsg()
        odom_out.header.stamp = msg.header.stamp
        odom_out.header.frame_id = 'virtual_base_link'
        odom_out.x = pose_transformed.pose.position.x
        odom_out.y = pose_transformed.pose.position.y
        odom_out.vx = v_rotated[0]
        odom_out.vy = v_rotated[1]

        self.pub.publish(odom_out)

def main(args=None):
    rclpy.init(args=args)
    node = OdomTransformer()
    try:
        rclpy.spin(node)
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()
