#!/usr/bin/env python3
"""
裁判系统模拟器 GUI
提供可视化界面控制模拟器
"""

import signal
import sys
import threading

import rclpy
from python_qt_binding.QtWidgets import (
    QApplication, QMainWindow, QPushButton, QVBoxLayout, QHBoxLayout,
    QWidget, QLineEdit, QLabel, QComboBox, QCheckBox, QGroupBox, QTabWidget
)
from python_qt_binding.QtCore import Qt, QTimer
from referee_simulator.simulator_node import RefereeSimulator


class RefereeSimulatorGui(QMainWindow):
    """裁判系统模拟器图形界面"""
    
    def __init__(self, title, simulator: RefereeSimulator):
        super().__init__()
        self.setWindowTitle(title)
        self.simulator = simulator
        self.running = True
        
        # 设置窗口大小
        self.setMinimumWidth(500)
        
        # 创建标签页
        self.tabs = QTabWidget()
        
        # 标签页1: 基础控制
        self.tab_basic = QWidget()
        self.init_basic_tab()
        self.tabs.addTab(self.tab_basic, "基础控制")
        
        # 标签页2: 高级控制
        self.tab_advanced = QWidget()
        self.init_advanced_tab()
        self.tabs.addTab(self.tab_advanced, "高级控制")
        
        # 标签页3: 快捷场景
        self.tab_scenarios = QWidget()
        self.init_scenarios_tab()
        self.tabs.addTab(self.tab_scenarios, "快捷场景")
        
        # 设置主窗口
        self.setCentralWidget(self.tabs)
        
        # 创建定时器在主线程中更新显示（线程安全）
        self.update_timer = QTimer(self)
        self.update_timer.timeout.connect(self.update_display)
        self.update_timer.start(100)  # 每100ms更新一次显示
    
    def init_basic_tab(self):
        """初始化基础控制标签页"""
        layout = QVBoxLayout()
        
        # ========== 比赛状态组 ==========
        game_group = QGroupBox("比赛状态")
        game_layout = QVBoxLayout()
        
        # 比赛阶段
        self.game_progress_label = QLabel("比赛阶段")
        self.game_progress_combo = QComboBox()
        self.game_progress_combo.addItems([
            "0 - 未开始 (UNSTARTED)",
            "1 - 准备阶段 (READY)",
            "2 - 自检阶段 (INITIAL)",
            "3 - 5秒倒计时 (COUNTDOWN)",
            "4 - 比赛进行中 (RUNNING)",
            "5 - 比赛结算中 (STOP)"
        ])
        self.game_progress_combo.setCurrentIndex(0)
        game_layout.addWidget(self.game_progress_label)
        game_layout.addWidget(self.game_progress_combo)
        
        # 剩余时间
        self.time_label = QLabel("剩余时间 (秒)")
        self.time_display = QLabel("300")
        self.time_display.setStyleSheet("color: red; font-size: 24px; font-weight: bold;")
        self.time_display.setAlignment(Qt.AlignCenter)
        self.time_input = QLineEdit("300")
        game_layout.addWidget(self.time_label)
        game_layout.addWidget(self.time_display)
        game_layout.addWidget(self.time_input)
        
        game_group.setLayout(game_layout)
        layout.addWidget(game_group)
        
        # ========== 机器人状态组 ==========
        robot_group = QGroupBox("机器人状态")
        robot_layout = QVBoxLayout()
        
        # 当前血量
        hp_layout = QHBoxLayout()
        self.hp_label = QLabel("当前血量")
        self.hp_input = QLineEdit("600")
        self.hp_max_label = QLabel(" / 600")
        hp_layout.addWidget(self.hp_label)
        hp_layout.addWidget(self.hp_input)
        hp_layout.addWidget(self.hp_max_label)
        robot_layout.addLayout(hp_layout)
        
        # 弹药量
        ammo_layout = QHBoxLayout()
        self.ammo_label = QLabel("17mm 弹药")
        self.ammo_input = QLineEdit("400")
        ammo_layout.addWidget(self.ammo_label)
        ammo_layout.addWidget(self.ammo_input)
        robot_layout.addLayout(ammo_layout)
        
        # 金币
        gold_layout = QHBoxLayout()
        self.gold_label = QLabel("金币")
        self.gold_input = QLineEdit("200")
        gold_layout.addWidget(self.gold_label)
        gold_layout.addWidget(self.gold_input)
        robot_layout.addLayout(gold_layout)
        
        robot_group.setLayout(robot_layout)
        layout.addWidget(robot_group)
        
        # ========== 应用按钮 ==========
        self.apply_btn = QPushButton("应用设置")
        self.apply_btn.setStyleSheet("background-color: #4CAF50; color: white; font-size: 14px; padding: 10px;")
        self.apply_btn.clicked.connect(self.on_apply_basic)
        layout.addWidget(self.apply_btn)
        
        layout.addStretch()
        self.tab_basic.setLayout(layout)
    
    def init_advanced_tab(self):
        """初始化高级控制标签页"""
        layout = QVBoxLayout()
        
        # ========== 场地事件组 ==========
        event_group = QGroupBox("场地事件")
        event_layout = QVBoxLayout()
        
        # 补给区占领
        self.supply_checkbox = QCheckBox("己方占领补给区 (supply_3_occupation)")
        event_layout.addWidget(self.supply_checkbox)
        
        # 中心增益点
        self.center_label = QLabel("中心增益点占领状态")
        self.center_combo = QComboBox()
        self.center_combo.addItems([
            "0 - 无人占领",
            "1 - 红方占领",
            "2 - 蓝方占领",
            "3 - 双方均在"
        ])
        event_layout.addWidget(self.center_label)
        event_layout.addWidget(self.center_combo)
        
        event_group.setLayout(event_layout)
        layout.addWidget(event_group)
        
        # ========== 受伤模拟组 ==========
        hurt_group = QGroupBox("受伤模拟")
        hurt_layout = QVBoxLayout()
        
        # 选择装甲板
        self.armor_label = QLabel("被击打装甲板")
        self.armor_combo = QComboBox()
        self.armor_combo.addItems([
            "0 - 前装甲",
            "1 - 左装甲",
            "2 - 后装甲",
            "3 - 右装甲"
        ])
        hurt_layout.addWidget(self.armor_label)
        hurt_layout.addWidget(self.armor_combo)
        
        # 伤害值
        damage_layout = QHBoxLayout()
        self.damage_label = QLabel("伤害值")
        self.damage_input = QLineEdit("50")
        damage_layout.addWidget(self.damage_label)
        damage_layout.addWidget(self.damage_input)
        hurt_layout.addLayout(damage_layout)
        
        # 模拟受伤按钮
        self.hurt_btn = QPushButton("模拟受伤")
        self.hurt_btn.setStyleSheet("background-color: #F44336; color: white; font-size: 14px; padding: 10px;")
        self.hurt_btn.clicked.connect(self.on_simulate_hurt)
        hurt_layout.addWidget(self.hurt_btn)
        
        hurt_group.setLayout(hurt_layout)
        layout.addWidget(hurt_group)
        
        # ========== 应用事件按钮 ==========
        self.apply_event_btn = QPushButton("应用事件设置")
        self.apply_event_btn.setStyleSheet("background-color: #2196F3; color: white; font-size: 14px; padding: 10px;")
        self.apply_event_btn.clicked.connect(self.on_apply_events)
        layout.addWidget(self.apply_event_btn)
        
        layout.addStretch()
        self.tab_advanced.setLayout(layout)
    
    def init_scenarios_tab(self):
        """初始化快捷场景标签页"""
        layout = QVBoxLayout()
        
        # 标题
        title_label = QLabel("快捷场景")
        title_label.setStyleSheet("font-size: 16px; font-weight: bold;")
        layout.addWidget(title_label)
        
        desc_label = QLabel("点击按钮快速加载预设场景进行测试")
        desc_label.setStyleSheet("color: gray;")
        layout.addWidget(desc_label)
        
        # ========== 场景按钮 ==========
        
        # 场景1: 正常战斗
        scenario1_btn = QPushButton("正常战斗")
        scenario1_btn.setStyleSheet("font-size: 14px; padding: 15px;")
        scenario1_btn.clicked.connect(lambda: self.load_scenario('normal'))
        layout.addWidget(scenario1_btn)
        
        scenario1_desc = QLabel("  ✓ 比赛进行中 ✓ 满血 ✓ 弹药充足 ✓ 剩余4分钟")
        scenario1_desc.setStyleSheet("color: gray; margin-left: 20px;")
        layout.addWidget(scenario1_desc)
        
        # 场景2: 低血量回血
        scenario2_btn = QPushButton("低血量回血场景")
        scenario2_btn.setStyleSheet("font-size: 14px; padding: 15px;")
        scenario2_btn.clicked.connect(lambda: self.load_scenario('low_hp'))
        layout.addWidget(scenario2_btn)
        
        scenario2_desc = QLabel("  ⚠️ 比赛进行中 ⚠️ 血量120/600 ✓ 剩余3分钟")
        scenario2_desc.setStyleSheet("color: gray; margin-left: 20px;")
        layout.addWidget(scenario2_desc)
        
        # 场景3: 弹药不足
        scenario3_btn = QPushButton("弹药不足场景")
        scenario3_btn.setStyleSheet("font-size: 14px; padding: 15px;")
        scenario3_btn.clicked.connect(lambda: self.load_scenario('low_ammo'))
        layout.addWidget(scenario3_btn)
        
        scenario3_desc = QLabel("  ✓ 比赛进行中 ✓ 血量正常 ⚠️ 弹药仅剩30发")
        scenario3_desc.setStyleSheet("color: gray; margin-left: 20px;")
        layout.addWidget(scenario3_desc)
        
        # 场景4: 比赛末期
        scenario4_btn = QPushButton("比赛末期场景")
        scenario4_btn.setStyleSheet("font-size: 14px; padding: 15px;")
        scenario4_btn.clicked.connect(lambda: self.load_scenario('endgame'))
        layout.addWidget(scenario4_btn)
        
        scenario4_desc = QLabel("  ⚠️ 剩余60秒 ⚠️ 血量200/600 ⚠️ 弹药100发")
        scenario4_desc.setStyleSheet("color: gray; margin-left: 20px;")
        layout.addWidget(scenario4_desc)
        
        # 场景5: 比赛未开始
        scenario5_btn = QPushButton("比赛未开始")
        scenario5_btn.setStyleSheet("font-size: 14px; padding: 15px;")
        scenario5_btn.clicked.connect(lambda: self.load_scenario('not_started'))
        layout.addWidget(scenario5_btn)
        
        scenario5_desc = QLabel("  ⏸️ 测试待机状态（game_progress=0）")
        scenario5_desc.setStyleSheet("color: gray; margin-left: 20px;")
        layout.addWidget(scenario5_desc)
        
        layout.addStretch()
        self.tab_scenarios.setLayout(layout)
    
    # ========== 回调函数 ==========
    
    def on_apply_basic(self):
        """应用基础设置"""
        progress = self.game_progress_combo.currentIndex()
        remain_time = int(self.time_input.text())
        hp = int(self.hp_input.text())
        ammo = int(self.ammo_input.text())
        gold = int(self.gold_input.text())
        
        self.simulator.set_game_status(progress, remain_time)
        self.simulator.set_robot_hp(hp)
        self.simulator.set_ammo(ammo)
        self.simulator.set_gold(gold)
        
        self.simulator.get_logger().info('Applied basic settings')
    
    def on_apply_events(self):
        """应用事件设置"""
        supply_occupied = self.supply_checkbox.isChecked()
        center_status = self.center_combo.currentIndex()
        
        self.simulator.set_supply_occupation(supply_occupied)
        self.simulator.set_center_buff(center_status)
        
        self.simulator.get_logger().info('Applied event settings')
    
    def on_simulate_hurt(self):
        """模拟受伤"""
        armor_id = self.armor_combo.currentIndex()
        damage = int(self.damage_input.text())
        
        self.simulator.simulate_hurt(armor_id, damage)
        
        # 更新界面显示
        self.hp_input.setText(str(self.simulator.robot_status.current_hp))
    
    def load_scenario(self, scenario_name):
        """加载预设场景"""
        scenarios = {
            'normal': {
                'progress': 4,
                'time': 240,
                'hp': 600,
                'ammo': 400,
                'gold': 200,
                'desc': '正常战斗场景'
            },
            'low_hp': {
                'progress': 4,
                'time': 180,
                'hp': 120,
                'ammo': 350,
                'gold': 150,
                'desc': '低血量回血场景'
            },
            'low_ammo': {
                'progress': 4,
                'time': 150,
                'hp': 500,
                'ammo': 30,
                'gold': 180,
                'desc': '弹药不足场景'
            },
            'endgame': {
                'progress': 4,
                'time': 60,
                'hp': 200,
                'ammo': 100,
                'gold': 50,
                'desc': '比赛末期场景'
            },
            'not_started': {
                'progress': 0,
                'time': 300,
                'hp': 600,
                'ammo': 400,
                'gold': 200,
                'desc': '比赛未开始'
            }
        }
        
        if scenario_name in scenarios:
            s = scenarios[scenario_name]
            
            # 更新界面
            self.game_progress_combo.setCurrentIndex(s['progress'])
            self.time_input.setText(str(s['time']))
            self.hp_input.setText(str(s['hp']))
            self.ammo_input.setText(str(s['ammo']))
            self.gold_input.setText(str(s['gold']))
            
            # 应用设置
            self.on_apply_basic()
            
            self.simulator.get_logger().info(f"Loaded scenario: {s['desc']}")
    
    def update_display(self):
        """更新界面显示（在循环中调用）"""
        # 更新倒计时显示
        time_remain = self.simulator.game_status.stage_remain_time
        self.time_display.setText(str(time_remain))
        
        # 时间快结束时变成红色闪烁
        if time_remain <= 10:
            self.time_display.setStyleSheet(
                "color: red; font-size: 24px; font-weight: bold; background-color: yellow;"
            )
        elif time_remain <= 60:
            self.time_display.setStyleSheet(
                "color: orange; font-size: 24px; font-weight: bold;"
            )
        else:
            self.time_display.setStyleSheet(
                "color: red; font-size: 24px; font-weight: bold;"
            )
    
    def loop(self):
        """ROS2 循环线程（不再直接修改 GUI）"""
        while self.running:
            try:
                if rclpy.ok():
                    # 只处理 ROS2 消息，不修改 GUI（GUI 由主线程的 QTimer 更新）
                    rclpy.spin_once(self.simulator, timeout_sec=0.01)
                else:
                    break
            except Exception as e:
                # 忽略 ROS2 上下文失效等正常关闭时的异常
                if self.running:
                    print(f"ROS2 loop error: {e}")
                break
    
    def closeEvent(self, event):
        """窗口关闭事件"""
        print("GUI closing...")
        self.running = False
        
        # 停止定时器
        if hasattr(self, 'update_timer'):
            self.update_timer.stop()
        
        # 给线程一点时间退出
        import time
        time.sleep(0.1)
        event.accept()


def main():
    """主入口"""
    # 初始化 ROS2
    rclpy.init()
    
    try:
        # 创建 Qt 应用
        app = QApplication(sys.argv)
        
        # 创建模拟器节点
        simulator = RefereeSimulator()
        
        # 创建 GUI
        gui = RefereeSimulatorGui("裁判系统模拟器 - Referee Simulator", simulator)
        gui.show()
        
        # 启动 ROS2 循环线程
        ros_thread = threading.Thread(target=gui.loop, daemon=True)
        ros_thread.start()
        
        # 处理 Ctrl+C
        signal.signal(signal.SIGINT, signal.SIG_DFL)
        
        # 进入 Qt 主循环
        exit_code = app.exec_()
        
        # 清理
        gui.running = False
        ros_thread.join(timeout=1.0)
        
        sys.exit(exit_code)
        
    except Exception as e:
        print(f"GUI error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)
    finally:
        # 确保 ROS2 正确关闭
        try:
            if rclpy.ok():
                rclpy.shutdown()
        except:
            pass


if __name__ == '__main__':
    main()

