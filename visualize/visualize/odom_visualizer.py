#!/usr/bin/env python3
import time
from collections import deque
import matplotlib.pyplot as plt
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from estimation_tf_pose.msg import PoseMsg
from nav_msgs.msg import Path
from message_filters import Subscriber, ApproximateTimeSynchronizer

class OdomVisualizer(Node):
    def __init__(self):
        super().__init__('odom_visualizer_sync')
        self.update_rate = 10.0
        self.max_len = 500
        self.time_buf = deque(maxlen=self.max_len)
        self.x_meas = deque(maxlen=self.max_len)
        self.y_meas = deque(maxlen=self.max_len)
        self.vx_meas = deque(maxlen=self.max_len)
        self.vy_meas = deque(maxlen=self.max_len)
        self.x_goal = deque(maxlen=self.max_len)
        self.y_goal = deque(maxlen=self.max_len)
        self.vx_goal = deque(maxlen=self.max_len)
        self.vy_goal = deque(maxlen=self.max_len)
        self.start_time = time.time()

        odom_sub = Subscriber(self, PoseMsg, '/estimation/pose_msg')
        local_plan_sub = Subscriber(self, Path, '/local_plan')
        cmd_vel_sub = Subscriber(self, Twist, '/cmd_vel')
        ats = ApproximateTimeSynchronizer([odom_sub, local_plan_sub, cmd_vel_sub], queue_size=50, slop=0.05)
        ats.registerCallback(self.synced_callback)

        plt.ion()
        self.fig, self.axes = plt.subplots(3, 2, figsize=(12, 8))
        self.ax_x = self.axes[0, 0]; self.ax_y = self.axes[0, 1]
        self.ax_vx = self.axes[1, 0]; self.ax_vy = self.axes[1, 1]
        self.ax_xy = self.axes[2, 0]; self.axes[2, 1].axis('off')
        self.create_timer(1.0/self.update_rate, self.update_plot)

    def synced_callback(self, odom_msg, local_plan_msg, cmd_msg):
        if len(local_plan_msg.poses) == 0: return
        local_goal = local_plan_msg.poses[-1].pose
        t = time.time() - self.start_time
        self.time_buf.append(t)
        self.x_meas.append(odom_msg.x); self.y_meas.append(odom_msg.y)
        self.vx_meas.append(odom_msg.vx); self.vy_meas.append(odom_msg.vy)
        self.x_goal.append(local_goal.position.x); self.y_goal.append(local_goal.position.y)
        self.vx_goal.append(cmd_msg.linear.x); self.vy_goal.append(cmd_msg.linear.y)

    def update_plot(self):
        if len(self.time_buf)==0: return
        t = list(self.time_buf)
        self.ax_x.clear(); self.ax_x.plot(t, list(self.x_meas), label='measured x'); self.ax_x.plot(t, list(self.x_goal), label='goal x'); self.ax_x.grid(True); self.ax_x.legend()
        self.ax_y.clear(); self.ax_y.plot(t, list(self.y_meas), label='measured y'); self.ax_y.plot(t, list(self.y_goal), label='goal y'); self.ax_y.grid(True); self.ax_y.legend()
        self.ax_vx.clear(); self.ax_vx.plot(t, list(self.vx_meas), label='measured vx'); self.ax_vx.plot(t, list(self.vx_goal), label='cmd vx'); self.ax_vx.grid(True); self.ax_vx.legend()
        self.ax_vy.clear(); self.ax_vy.plot(t, list(self.vy_meas), label='measured vy'); self.ax_vy.plot(t, list(self.vy_goal), label='cmd vy'); self.ax_vy.grid(True); self.ax_vy.legend()
        self.ax_xy.clear(); self.ax_xy.plot(list(self.x_meas), list(self.y_meas), label='measured'); self.ax_xy.plot(list(self.x_goal), list(self.y_goal), '--', label='goal'); self.ax_xy.grid(True); self.ax_xy.legend()
        plt.tight_layout(); plt.pause(0.001)

def main(args=None):
    rclpy.init(args=args)
    node = OdomVisualizer()
    try: rclpy.spin(node)
    finally: node.destroy_node(); plt.ioff(); plt.show(); rclpy.shutdown()

if __name__ == '__main__':
    main()
