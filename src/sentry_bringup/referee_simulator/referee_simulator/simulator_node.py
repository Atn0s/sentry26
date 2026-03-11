#!/usr/bin/env python3
"""
裁判系统模拟器节点
功能：模拟真实裁判系统向决策系统发布数据
"""

import rclpy
from rclpy.node import Node
from rm_interfaces.msg import (
    GameStatus, 
    RobotStatus, 
    HurtData, 
    ProjectileAllowance, 
    EventData
)


class RefereeSimulator(Node):
    """裁判系统模拟器"""
    
    def __init__(self, node_name='referee_simulator'):
        super().__init__(node_name)
        
        # 创建发布者（匹配 Topics2Blackboard 订阅的话题）
        self.pub_game_status = self.create_publisher(
            GameStatus, 'referee/game_status', 10)
        self.pub_robot_status = self.create_publisher(
            RobotStatus, 'referee/robot_status', 10)
        self.pub_hurt_data = self.create_publisher(
            HurtData, 'referee/hurt_data', 10)
        self.pub_projectile_allowance = self.create_publisher(
            ProjectileAllowance, 'referee/projectile_allowance', 10)
        self.pub_event_data = self.create_publisher(
            EventData, 'referee/event_data', 10)
        
        # 定时器：10Hz 持续发布
        self.timer = self.create_timer(0.1, self.publish_all)
        
        # 倒计时定时器：1Hz
        self.countdown_timer = self.create_timer(1.0, self.update_countdown)
        
        # 初始化消息数据
        self.init_messages()
        
        self.get_logger().info('Referee Simulator initialized')
    
    def init_messages(self):
        """初始化所有消息的默认值"""
        
        # ========== GameStatus ==========
        self.game_status = GameStatus()
        self.game_status.game_type = 4  # RMUL
        self.game_status.game_progress = 0  # 未开始
        self.game_status.stage_remain_time = 300  # 5分钟
        self.game_status.sync_time_stamp = 0
        
        # ========== RobotStatus ==========
        self.robot_status = RobotStatus()
        self.robot_status.robot_id = 7  # 红方哨兵
        self.robot_status.robot_level = 1
        self.robot_status.current_hp = 600
        self.robot_status.max_hp = 600
        self.robot_status.shooter_barrel_cooling_value = 0
        self.robot_status.shooter_barrel_heat_limit = 240
        self.robot_status.chassis_power_limit = 80
        self.robot_status.power_management_gimbal_output = 1
        self.robot_status.power_management_chassis_output = 1
        self.robot_status.power_management_shooter_output = 1
        
        # ========== ProjectileAllowance ==========
        self.projectile_allowance = ProjectileAllowance()
        self.projectile_allowance.projectile_allowance_17mm = 400
        self.projectile_allowance.projectile_allowance_42mm = 0
        self.projectile_allowance.remaining_gold_coin = 200
        
        # ========== HurtData ==========
        self.hurt_data = HurtData()
        self.hurt_data.armor_id = 0  # 0:前 1:左 2:后 3:右
        self.hurt_data.hurt_type = 0  # 0:装甲伤害
        
        # ========== EventData ==========
        self.event_data = EventData()
        self.event_data.supply_3_occupation = False  # 补给区占领状态（bool）
        self.event_data.center_buff_occupation = 0  # 中心增益点占领状态（uint8: 0-3）
    
    def publish_all(self):
        """定时发布所有消息"""
        self.pub_game_status.publish(self.game_status)
        self.pub_robot_status.publish(self.robot_status)
        self.pub_projectile_allowance.publish(self.projectile_allowance)
        self.pub_event_data.publish(self.event_data)
        # hurt_data 只在受伤时发布，这里不持续发布
    
    def update_countdown(self):
        """自动倒计时（每秒减1）"""
        if self.game_status.game_progress == 4:  # 只在比赛进行中倒计时
            if self.game_status.stage_remain_time > 0:
                self.game_status.stage_remain_time -= 1
            else:
                # 时间到，比赛结束
                self.game_status.game_progress = 5
                self.get_logger().info('Game time expired! Setting game_progress to STOP(5)')
    
    # ========== 外部调用接口 ==========
    
    def set_game_status(self, progress, remain_time):
        """设置比赛状态"""
        self.game_status.game_progress = progress
        self.game_status.stage_remain_time = remain_time
        self.get_logger().info(f'Set game status: progress={progress}, time={remain_time}s')
    
    def set_robot_hp(self, hp):
        """设置机器人血量"""
        self.robot_status.current_hp = max(0, min(hp, self.robot_status.max_hp))
        self.get_logger().info(f'Set HP: {self.robot_status.current_hp}/{self.robot_status.max_hp}')
    
    def set_ammo(self, ammo_17mm):
        """设置弹药量"""
        self.projectile_allowance.projectile_allowance_17mm = ammo_17mm
        self.get_logger().info(f'Set ammo: {ammo_17mm}')
    
    def set_gold(self, gold):
        """设置金币"""
        self.projectile_allowance.remaining_gold_coin = gold
    
    def set_supply_occupation(self, occupied):
        """设置补给区占领状态"""
        self.event_data.supply_3_occupation = bool(occupied)
    
    def set_center_buff(self, status):
        """设置中心增益点状态 (0-3)"""
        self.event_data.center_buff_occupation = status
    
    def simulate_hurt(self, armor_id, damage):
        """模拟受伤"""
        self.hurt_data.armor_id = armor_id
        self.hurt_data.hurt_type = 0  # 装甲伤害
        
        # 发布受伤消息
        self.pub_hurt_data.publish(self.hurt_data)
        
        # 扣血
        old_hp = self.robot_status.current_hp
        self.robot_status.current_hp = max(0, old_hp - damage)
        
        self.get_logger().warn(
            f'Simulated hurt: armor={armor_id}, damage={damage}, '
            f'HP: {old_hp} -> {self.robot_status.current_hp}'
        )


def main(args=None):
    rclpy.init(args=args)
    node = RefereeSimulator()
    
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
