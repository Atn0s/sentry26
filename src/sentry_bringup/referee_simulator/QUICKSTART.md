# Referee Simulator 快速上手指南

## 10分钟快速开始

### 步骤1：编译包（首次使用）

```bash
cd ~/rm_2026_source/SCURM_SentryNavigation

# 编译裁判系统模拟器
colcon build --packages-select referee_simulator

# 加载环境
source install/setup.bash
```

### 步骤2：启动模拟器

```bash
ros2 run referee_simulator gui
```

你会看到一个图形界面窗口打开。

### 步骤3：测试第一个场景

1. 在模拟器界面，切换到 **"快捷场景"** 标签页
2. 点击 **"正常战斗"** 按钮
3. 观察界面显示：
   - 比赛阶段：4 - 比赛进行中 ✅
   - 剩余时间：240 秒（自动倒计时）
   - 当前血量：600/600
   - 弹药：400 发

### 步骤4：查看发布的数据

打开新终端：

```bash
# 查看发布的话题列表
ros2 topic list | grep referee

# 应该看到：
# /referee/event_data
# /referee/game_status
# /referee/projectile_allowance
# /referee/robot_status

# 查看比赛状态消息
ros2 topic echo /referee/game_status
```

### 步骤5：测试低血量回血场景

1. 在模拟器中点击 **"低血量回血场景"**
2. 观察数据变化：
   - 血量变为 120
   - 如果决策系统在运行，机器人应该前往补给区

### 步骤6：手动模拟受伤

1. 切换到 **"高级控制"** 标签页
2. 选择装甲板：前装甲（0）
3. 设置伤害值：100
4. 点击 **"模拟受伤"** 按钮
5. 观察血量减少

---

## 与决策系统联调

### 完整测试流程

#### 终端1：启动裁判系统模拟器

```bash
cd ~/rm_2026_source/SCURM_SentryNavigation
source install/setup.bash
ros2 run referee_simulator gui
```

#### 终端2：启动决策系统

```bash
cd ~/rm_2026_source/SCURM_SentryNavigation
source install/setup.bash
ros2 launch rm_decision_cpp run.launch.py
```

#### 终端3：监控日志（可选）

```bash
# 查看决策系统日志
ros2 topic echo /rosout | grep decision

# 或使用 rqt_console
rqt_console
```

### 测试用例

#### 用例1：验证比赛开始前机器人静止

**步骤**：
1. 模拟器中点击"比赛未开始"
2. 观察决策系统日志，应该看到：
   ```
   [INFO] Sentry Behavior Tree: Game not started, staying idle
   ```

**期望结果**：
- ✅ 底盘不移动
- ✅ 云台不扫描

#### 用例2：验证比赛开始后自动运行

**步骤**：
1. 在"基础控制"标签页，选择比赛阶段为"4 - 比赛进行中"
2. 点击"应用设置"

**期望结果**：
- ✅ 机器人开始导航到控制区
- ✅ 云台开始360度扫描

#### 用例3：验证低血量回血逻辑

**步骤**：
1. 点击"低血量回血场景"（HP=120）
2. 等待几秒观察

**期望结果**：
- ✅ HealthStatusMonitor 返回 SUCCESS（触发回血）
- ✅ 关闭小陀螺
- ✅ 导航到补给区 (6.0, 0.0)
- ✅ 在补给区等待

**验证血量回满后继续战斗**：
1. 在"基础控制"中修改血量为 400
2. 点击"应用设置"

**期望结果**：
- ✅ HealthStatusMonitor 返回 FAILURE（退出回血分支）
- ✅ 导航到控制区 (0.0, 0.0)
- ✅ 开启小陀螺并巡逻

#### 用例4：验证弹药不足处理

**步骤**：
1. 点击"弹药不足场景"（弹药=30）

**期望结果**：
- ✅ 决策系统检测到弹药不足
- ✅ （根据你的实现）可能需要向裁判系统请求兑换

#### 用例5：验证自动倒计时

**步骤**：
1. 加载"正常战斗"场景
2. 观察界面右上角的倒计时

**期望结果**：
- ✅ 每秒减1
- ✅ 剩余时间<90秒时，回血阈值从150降到80
- ✅ 时间归零后，game_progress 自动变为 5（结束）

---

## 常用调试命令

### 查看节点信息

```bash
# 列出所有节点
ros2 node list

# 查看模拟器节点信息
ros2 node info /referee_simulator
```

### 查看话题发布频率

```bash
# 应该显示 ~10Hz
ros2 topic hz /referee/game_status
```

### 手动发布测试消息

如果不想用 GUI，也可以手动发布：

```bash
ros2 topic pub /referee/game_status rm_interfaces/msg/referee/GameStatus \
  "{game_progress: 4, stage_remain_time: 240}" -r 10
```

### 录制测试数据

```bash
# 录制所有 referee 话题
ros2 bag record -o test_scenario /referee/game_status /referee/robot_status

# 回放
ros2 bag play test_scenario
```

---

## 自动化测试脚本示例

创建 `test_low_hp.py`：

```python
#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from rm_interfaces.msg.referee import GameStatus, RobotStatus
import time

class AutoTester(Node):
    def __init__(self):
        super().__init__('auto_tester')
        
        # 订阅决策系统的输出
        self.sub_cmd_vel = self.create_subscription(
            Twist, 'cmd_vel', self.on_cmd_vel, 10)
        
        self.test_passed = False
    
    def on_cmd_vel(self, msg):
        # 检查是否有移动命令（说明开始回血）
        if abs(msg.linear.x) > 0.01 or abs(msg.linear.y) > 0.01:
            self.get_logger().info('✅ 测试通过：机器人开始移动到补给区')
            self.test_passed = True

def main():
    rclpy.init()
    
    # 1. 启动测试节点
    tester = AutoTester()
    
    # 2. 等待10秒检查结果
    start_time = time.time()
    while time.time() - start_time < 10:
        rclpy.spin_once(tester, timeout_sec=0.1)
        if tester.test_passed:
            break
    
    # 3. 报告结果
    if tester.test_passed:
        print('✅ 低血量回血测试通过')
    else:
        print('❌ 低血量回血测试失败')
    
    rclpy.shutdown()

if __name__ == '__main__':
    main()
```

---

## 故障排查

### 问题1：GUI 无法启动

**错误信息**：
```
ModuleNotFoundError: No module named 'referee_simulator'
```

**解决方法**：
```bash
# 重新编译并 source
colcon build --packages-select referee_simulator
source install/setup.bash
```

### 问题2：话题没有数据

**检查步骤**：
```bash
# 1. 确认节点在运行
ros2 node list | grep referee_simulator

# 2. 确认话题存在
ros2 topic list | grep referee

# 3. 查看话题详情
ros2 topic info /referee/game_status

# 4. 查看是否有订阅者
# 应该看到 Topics2Blackboard 在订阅
```

### 问题3：决策系统没反应

**排查清单**：
- ☑️ game_progress 是否设置为 4（比赛进行中）？
- ☑️ 决策系统是否在运行？
- ☑️ 话题名称是否匹配（referee/* vs game_state_sim）？
- ☑️ 消息类型是否匹配（rm_interfaces 而非 decision_msg）？

---

## 下一步

- 📖 查看 [README.md](README.md) 了解完整功能
- 🔧 根据实际需求修改快捷场景
- 🧪 编写自动化测试脚本
- 📊 使用 rqt_plot 可视化数据变化

Happy Testing! 🎉
