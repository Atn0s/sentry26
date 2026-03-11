# Referee Simulator - 裁判系统模拟器

## 概述

`referee_simulator` 是一个用于测试哨兵机器人决策系统的裁判系统模拟器。它模拟真实裁判系统的数据发布，让你无需硬件即可测试和调试决策逻辑。

## 功能特性

- ✅ **完整消息支持**：支持所有 `rm_interfaces/msg/referee/*` 消息类型
- ✅ **图形化界面**：基于 PyQt5 的直观控制面板
- ✅ **实时控制**：动态调整比赛状态、血量、弹药等参数
- ✅ **快捷场景**：预设常见测试场景，一键加载
- ✅ **受伤模拟**：模拟装甲板受击和扣血
- ✅ **自动倒计时**：比赛时间自动递减
- ✅ **话题匹配**：发布到 `referee/*` 话题，完全匹配 `Topics2Blackboard` 订阅

---

## 安装

### 1. 编译包

```bash
cd ~/rm_2026_source/SCURM_SentryNavigation
colcon build --packages-select referee_simulator
source install/setup.bash
```

### 2. 依赖检查

确保已安装以下依赖：
- `rm_interfaces` - 自定义消息包
- `python_qt_binding` - PyQt5 Python 绑定

---

## 使用方法

### 方式1：启动图形界面（推荐）

```bash
ros2 run referee_simulator gui
```

### 方式2：仅启动后台节点

```bash
ros2 run referee_simulator simulator
```

---

## GUI 使用指南

### 界面布局

GUI 包含 3 个标签页：

#### 1. **基础控制**
- **比赛阶段**：选择当前比赛状态（0-5）
  - 0: 未开始
  - 1: 准备阶段
  - 2: 自检阶段
  - 3: 5秒倒计时
  - 4: 比赛进行中 ⭐
  - 5: 比赛结算中
  
- **剩余时间**：设置比赛剩余时间（秒）
  - 自动倒计时（当 game_progress=4 时）
  - 时间归零自动切换到"比赛结束"
  
- **当前血量**：设置机器人当前血量（0-600）
- **17mm 弹药**：设置弹药数量
- **金币**：设置剩余金币

#### 2. **高级控制**
- **场地事件**
  - 补给区占领状态
  - 中心增益点占领状态（0-3）
  
- **受伤模拟**
  - 选择被击打的装甲板（前/左/后/右）
  - 设置伤害值
  - 点击"模拟受伤"自动扣血并发布 `HurtData` 消息

#### 3. **快捷场景**
预设的测试场景，点击即可加载：

| 场景 | 说明 |
|------|------|
| **正常战斗** | 比赛进行中，满血，弹药充足，剩余4分钟 |
| **低血量回血** | 血量120/600，触发回血逻辑 |
| **弹药不足** | 弹药仅剩30发，测试弹药管理 |
| **比赛末期** | 剩余60秒，测试时间压力下的决策 |
| **比赛未开始** | game_progress=0，测试待机状态 |

---

## 发布的话题

模拟器发布以下话题（10Hz 频率）：

```
/referee/game_status            (rm_interfaces/msg/referee/GameStatus)
/referee/robot_status           (rm_interfaces/msg/referee/RobotStatus)
/referee/projectile_allowance   (rm_interfaces/msg/referee/ProjectileAllowance)
/referee/event_data             (rm_interfaces/msg/referee/EventData)
/referee/hurt_data              (rm_interfaces/msg/referee/HurtData) - 仅在模拟受伤时发布
```

这些话题与 `Topics2Blackboard` 节点订阅的话题完全匹配。

---

## 测试流程

### 场景1：测试低血量回血逻辑

1. 启动模拟器 GUI
   ```bash
   ros2 run referee_simulator gui
   ```

2. 启动决策系统
   ```bash
   ros2 launch rm_decision_cpp run.launch.py
   ```

3. 在 GUI 中：
   - 点击"低血量回血场景"
   - 观察机器人是否执行以下动作：
     - ✅ 关闭小陀螺
     - ✅ 导航到补给区
     - ✅ 在补给区等待

4. 修改血量为 400，观察机器人是否：
   - ✅ 退出补给区
   - ✅ 前往控制区巡逻

### 场景2：测试比赛开始前的待机状态

1. 在 GUI 中点击"比赛未开始"
2. 观察机器人是否：
   - ✅ 底盘静止（mode=0）
   - ✅ 云台停止扫描

3. 修改 game_progress 为 4（比赛进行中）
4. 观察机器人是否：
   - ✅ 开始移动
   - ✅ 云台开始扫描

### 场景3：测试受伤反应

1. 加载"正常战斗场景"
2. 在"高级控制"标签页：
   - 选择装甲板：后装甲（2）
   - 设置伤害：100
   - 点击"模拟受伤"
3. 观察：
   - ✅ 血量减少 100
   - ✅ 决策系统收到 `HurtData` 消息

---

## 调试技巧

### 1. 查看发布的消息

```bash
# 查看比赛状态
ros2 topic echo /referee/game_status

# 查看机器人状态
ros2 topic echo /referee/robot_status

# 查看事件数据
ros2 topic echo /referee/event_data
```

### 2. 监控话题频率

```bash
ros2 topic hz /referee/game_status
```

应该显示 ~10Hz

### 3. 使用 rqt_graph 查看节点连接

```bash
rqt_graph
```

应该看到：
```
referee_simulator -> /referee/* -> Topics2Blackboard -> 决策系统
```

### 4. 日志查看

模拟器会输出所有操作日志：

```
[INFO] [referee_simulator]: Set game status: progress=4, time=240s
[INFO] [referee_simulator]: Set HP: 120/600
[WARN] [referee_simulator]: Simulated hurt: armor=2, damage=100, HP: 600 -> 500
```

---

## 常见问题

### Q1: 编译时找不到 rm_interfaces
**A:** 确保先编译 `rm_interfaces` 包：
```bash
colcon build --packages-select rm_interfaces
source install/setup.bash
colcon build --packages-select referee_simulator
```

### Q2: 启动 GUI 报错 "No module named 'python_qt_binding'"
**A:** 安装 Python Qt 绑定：
```bash
sudo apt install python3-pyqt5
# 或者
pip install PyQt5
```

### Q3: 决策系统没有反应
**A:** 检查：
1. 模拟器是否在运行（`ros2 node list` 应显示 `referee_simulator`）
2. 决策系统是否订阅了正确的话题（`ros2 topic info /referee/game_status`）
3. game_progress 是否设置为 4（比赛进行中）

### Q4: 倒计时不工作
**A:** 倒计时只在 `game_progress=4`（比赛进行中）时激活。

### Q5: 如何停止模拟器
**A:** 关闭 GUI 窗口或按 `Ctrl+C`

---

## 与真实系统的对比

| 特性 | 真实裁判系统 | 模拟器 |
|------|------------|--------|
| **数据来源** | 串口硬件 | GUI 手动输入 |
| **话题名称** | `referee/*` | `referee/*` ✅ |
| **消息格式** | `rm_interfaces/msg/referee/*` | `rm_interfaces/msg/referee/*` ✅ |
| **频率** | ~50Hz | ~10Hz |
| **使用场景** | 实际比赛 | 开发测试 |

---

## 扩展开发

### 添加新的测试场景

编辑 `gui.py` 中的 `load_scenario` 方法：

```python
'my_scenario': {
    'progress': 4,
    'time': 120,
    'hp': 300,
    'ammo': 200,
    'gold': 100,
    'desc': '自定义场景'
}
```

### 自动化测试脚本

可以编写 Python 脚本直接调用模拟器 API：

```python
import rclpy
from referee_simulator.simulator_node import RefereeSimulator

rclpy.init()
sim = RefereeSimulator()

# 场景1: 测试回血
sim.set_game_status(4, 240)
sim.set_robot_hp(100)
# ... 等待决策系统反应 ...

# 场景2: 测试回满血后继续战斗
sim.set_robot_hp(600)
# ... 验证行为 ...

rclpy.shutdown()
```

---

## 文件结构

```
referee_simulator/
├── referee_simulator/
│   ├── __init__.py
│   ├── simulator_node.py    # 核心模拟器节点
│   └── gui.py                # PyQt5 图形界面
├── resource/
│   └── referee_simulator     # ROS2 资源标记
├── package.xml               # ROS2 包定义
├── setup.py                  # Python 包配置
└── README.md                 # 本文档
```

---

## 更新日志

### v1.0.0 (2026-02-17)
- ✅ 初始版本
- ✅ 支持所有 referee/* 消息
- ✅ 图形化界面
- ✅ 快捷场景功能
- ✅ 受伤模拟功能
- ✅ 自动倒计时

---

## 许可证

Apache License 2.0

---

## 联系方式

如有问题或建议，请提交 Issue 或 Pull Request。
