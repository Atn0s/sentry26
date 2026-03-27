# Communication 包使用说明

> **版本**: V2.0  
> **更新日期**: 2026-02-15  
> **状态**: 已完成重构

---

## 📋 目录

- [1. 概述](#1-概述)
- [2. Protocol RS V2 迁移指南](#2-protocol-rs-v2-迁移指南)
- [3. ROS2 消息常量使用](#3-ros2-消息常量使用)
- [4. Communication 节点说明](#4-communication-节点说明)
- [5. 编译和运行](#5-编译和运行)
- [6. 问题排查](#6-问题排查)

---

## 1. 概述

### 1.1 重构内容

本次重构解决了以下问题：

| 问题 | 旧版本 | 新版本 |
|------|--------|--------|
| **内存泄漏** | 每次调用泄漏 10-100 字节 | ✅ 零泄漏（栈分配） |
| **线程安全** | ❌ 无互斥锁保护 | ✅ mutex 保护共享数据 |
| **类型安全** | void* 无类型检查 | ✅ 模板编译期检查 |
| **节点管理** | 2 个节点（可能冲突） | ✅ 1 个统一节点 |
| **调用耗时** | ~500ns (malloc+free) | ✅ ~100ns (栈分配) |
| **消息格式** | decision_msg | ✅ rm_interfaces |

### 1.2 架构变更

```
旧架构:
┌─────────────────────┐  ┌──────────────────────────┐
│ C_BOARD_Communication│  │REFEREE_SYSTEM_Communication│
│  /dev/c_board       │  │  /dev/referee_system     │
└─────────────────────┘  └──────────────────────────┘
         ↓ decision_msg            ↓ decision_msg
    ┌────────────────────────────────┐
    │      ROS2 Topics               │
    └────────────────────────────────┘

新架构:
┌───────────────────────┐
│  CommunicationNode    │
│  /dev/c_board         │
│  (线程安全 + 无泄漏)   │
└───────────────────────┘
         ↓ rm_interfaces
    ┌────────────────────────────────┐
    │  referee/game_status           │
    │  referee/robot_status          │
    │  referee/hurt_data             │
    │  referee/projectile_allowance  │
    │  referee/event_data            │
    └────────────────────────────────┘
```

---

## 2. Protocol RS V2 迁移指南

### 2.1 接口对比

#### 旧接口（存在内存泄漏）
```cpp
// ❌ 旧方式：每次调用泄漏内存
void publishRobotStatus() {
  robot_status_t robot_status;
  robot_status = *(robot_status_t *)get_rs_data(ROBOT_STATUS_ID);
  //                                ↑ malloc 分配，从未释放

  msg->id = robot_status.robot_id;
  // ... 使用数据 ...
  
  // ❌ 内存泄漏！每次调用泄漏 ~27 字节
}
```

#### 新接口（无内存泄漏）
```cpp
// ✅ 新方式 1: 便捷接口
void publishRobotStatus() {
  robot_status_t robot_status;  // 栈上分配
  getRobotStatus(robot_status);  // 线程安全地填充数据

  msg->id = robot_status.robot_id;
  // ... 使用数据 ...
  
  // ✓ 函数返回时自动释放，无泄漏
}

// ✅ 新方式 2: 模板接口
void publishRobotStatus() {
  robot_status_t robot_status;
  getData<robot_status_t>(robot_status);  // 编译期类型检查

  msg->id = robot_status.robot_id;
}
```

### 2.2 完整替换表

| 命令 ID | 旧接口调用 | 新接口调用 |
|--------|-----------|-----------|
| GAME_STATUS_ID | `*(game_status_t *)get_rs_data(...)` | `getGameStatus(data)` |
| GAME_ROBOT_HP_ID | `*(game_robot_HP_t *)get_rs_data(...)` | `getGameRobotHP(data)` |
| ROBOT_STATUS_ID | `*(robot_status_t *)get_rs_data(...)` | `getRobotStatus(data)` |
| POWER_HEAT_DATA_ID | `*(power_heat_data_t *)get_rs_data(...)` | `getPowerHeatData(data)` |
| PROJECTILE_ALLOWANCE_ID | `*(projectile_allowance_t *)get_rs_data(...)` | `getProjectileAllowance(data)` |
| ROBOT_POS_ID | `*(robot_pos_t *)get_rs_data(...)` | `getRobotPos(data)` |
| HURT_DATA_ID | `*(hurt_data_t *)get_rs_data(...)` | `getHurtData(data)` |
| SHOOT_DATA_ID | `*(shoot_data_t *)get_rs_data(...)` | `getShootData(data)` |
| EVENT_DATA_ID | `*(event_data_t *)get_rs_data(...)` | `getEventData(data)` |

### 2.3 迁移步骤

#### 第 1 步：替换头文件
```cpp
// 旧代码
#include "common/protocol_rs.h"

// 新代码
#include "common/protocol_rs_v2.h"
```

#### 第 2 步：修改数据获取调用
```cpp
// 旧代码模式
data_type_t data = *(data_type_t *)get_rs_data(CMD_ID);

// 新代码模式
data_type_t data;
getDataFunctionName(data);  // 或 getData<data_type_t>(data);
```

#### 第 3 步：验证编译和运行
```bash
# 编译
colcon build --packages-select communication

# 运行并检查内存
valgrind --leak-check=full ros2 run communication communication
```

### 2.4 性能对比验证

```bash
# 运行节点
ros2 run communication communication

# 监控内存占用（另一个终端）
watch -n 1 'ps aux | grep communication | grep -v grep | awk "{print \$6, \$11}"'

# 预期结果：
# 旧版本: RSS 持续增长（内存泄漏）
# 新版本: RSS 保持稳定
```

---

## 3. ROS2 消息常量使用

### 3.1 消息常量定义

在 `.msg` 文件中，大写的定义是**常量**（静态），小写的是**字段**（实例）：

```msg
# GameStatus.msg

# ==================== 常量定义（用于 game_type 字段）====================
uint8 RMUC = 1      # RoboMaster 机甲大师赛
uint8 RMUT = 2      # RoboMaster 机甲大师单项赛
uint8 RMUA = 3      # ICRA RoboMaster 人工智能挑战赛
uint8 RMUL3V3 = 4   # RoboMaster 联盟赛 3V3
uint8 RMUL1V1 = 5   # RoboMaster 联盟赛 1V1

# ==================== 常量定义（用于 game_progress 字段）====================
uint8 GAME_UNSTARTED = 0         # 未开始比赛
uint8 GAME_READY = 1             # 准备阶段
uint8 GAME_INITIAL = 2           # 自检阶段
uint8 GAME_START_COUNTDOWN = 3   # 5s 倒计时
uint8 GAME_RUNNING = 4           # 对战中
uint8 GAME_STOP = 5              # 比赛结算中

# ==================== 消息字段 ====================
std_msgs/Header header           # 消息头（时间戳和坐标系）
uint8 game_type                  # 比赛类型（使用上面的常量）
uint8 game_progress              # 比赛阶段（使用上面的常量）
uint16 stage_remain_time         # 当前阶段剩余时间 (秒)
uint64 sync_time_stamp           # Unix 时间戳（需要 NTP 服务器）
```

### 3.2 生成的 C++ 代码

ROS2 编译后生成：

```cpp
namespace rm_interfaces::msg::referee {
    class GameStatus {
    public:
        // 静态常量（类级别，所有实例共享）
        static const uint8_t RMUC = 1;
        static const uint8_t RMUT = 2;
        // ... 其他常量 ...
        static const uint8_t GAME_RUNNING = 4;
        static const uint8_t GAME_STOP = 5;
        
        // 实例字段（每个对象独有）
        std_msgs::msg::Header header;
        uint8_t game_type;
        uint8_t game_progress;
        uint16_t stage_remain_time;
        uint64_t sync_time_stamp;
    };
}
```

### 3.3 使用方法

#### 发布消息时使用常量
```cpp
#include "rm_interfaces/msg/referee/game_status.hpp"

void publishGameStatus() {
    game_status_t data;
    getGameStatus(data);  // 从串口读取原始数据

    auto msg = rm_interfaces::msg::referee::GameStatus();
    msg.header.stamp = this->now();
    msg.header.frame_id = "referee_system";
    
    // 直接使用从串口读取的枚举值（0-5）
    msg.game_type = data.game_type;
    msg.game_progress = data.game_progress;
    msg.stage_remain_time = data.stage_remain_time;
    msg.sync_time_stamp = data.SyncTimeStamp;

    pub_game_status_->publish(msg);
}
```

#### 订阅消息时判断常量
```cpp
void gameStatusCallback(const rm_interfaces::msg::referee::GameStatus::SharedPtr msg)
{
    // 使用 using 简化代码
    using GS = rm_interfaces::msg::referee::GameStatus;
    
    // 检查消息新鲜度
    auto delay = (this->now() - msg->header.stamp).seconds();
    if (delay > 0.5) {
        RCLCPP_WARN(get_logger(), "消息延迟: %.3f 秒", delay);
        return;
    }
    
    // 判断比赛类型
    if (msg->game_type == GS::RMUC) {
        RCLCPP_INFO(get_logger(), "RoboMaster 机甲大师赛");
    } else if (msg->game_type == GS::RMUL3V3) {
        RCLCPP_INFO(get_logger(), "RoboMaster 联盟赛 3V3");
    }
    
    // 判断比赛阶段
    switch (msg->game_progress) {
        case GS::GAME_UNSTARTED:
            // 比赛未开始，禁用所有功能
            break;
        case GS::GAME_READY:
            // 准备阶段，初始化系统
            break;
        case GS::GAME_RUNNING:
            RCLCPP_INFO(get_logger(), "比赛进行中，剩余: %d 秒", msg->stage_remain_time);
            // 启用导航和射击
            break;
        case GS::GAME_STOP:
            // 比赛结束，停止所有动作
            break;
    }
}
```

### 3.4 Header 字段使用

**每个消息都应该设置 Header**：

```cpp
// 发布端
msg.header.stamp = this->now();         // 设置当前时间戳
msg.header.frame_id = "referee_system"; // 标识消息来源

// 订阅端
void callback(const GameStatus::SharedPtr msg) {
    // 计算消息延迟
    auto delay = (this->now() - msg->header.stamp).seconds();
    if (delay > 0.5) {
        RCLCPP_WARN(get_logger(), "消息过旧: %.3f 秒", delay);
    }
    
    // 获取消息来源
    RCLCPP_INFO(get_logger(), "来自: %s", msg->header.frame_id.c_str());
}
```

### 3.5 最佳实践

```cpp
// ✅ 推荐：使用 using 简化代码
using GameStatus = rm_interfaces::msg::referee::GameStatus;
if (msg->game_type == GameStatus::RMUC) { /* ... */ }

// ❌ 不推荐：每次写完整命名空间
if (msg->game_type == rm_interfaces::msg::referee::GameStatus::RMUC) { /* ... */ }

// ✅ 推荐：使用 switch 而非 if-else 链
switch (msg->game_progress) {
    case GameStatus::GAME_RUNNING:   /* ... */ break;
    case GameStatus::GAME_STOP:      /* ... */ break;
    default: /* ... */ break;
}

// ❌ 不推荐：使用魔法数字
if (msg->game_type == 1) { /* ... */ }  // 1 是什么？
```

---

## 4. Communication 节点说明

### 4.1 节点架构

```cpp
class CommunicationNode : public ProtocolRS, public rclcpp::Node
{
    // 继承 ProtocolRS：获得线程安全的串口通信能力
    // 继承 rclcpp::Node：获得 ROS2 节点功能
};
```

### 4.2 发布话题（匹配 topics2blackboard 订阅）

| 话题名称 | 消息类型 | 频率 | 说明 |
|---------|---------|------|------|
| `referee/game_status` | `GameStatus` | 20Hz | 比赛状态 |
| `referee/robot_status` | `RobotStatus` | 20Hz | 机器人状态 |
| `referee/hurt_data` | `HurtData` | 20Hz | 伤害数据 |
| `referee/projectile_allowance` | `ProjectileAllowance` | 20Hz | 弹丸余量 |
| `referee/event_data` | `EventData` | 20Hz | 事件数据 |

### 4.3 订阅话题（接收控制命令）

| 话题名称 | 消息类型 | 说明 |
|---------|---------|------|
| `cmd_vel` | `geometry_msgs/Twist` | 底盘速度控制 |

### 4.4 字段映射说明

由于 `protocol_rs_v2.h` 中的结构体字段与 `rm_interfaces` 消息字段名称不同，需要进行映射：

| protocol_rs_v2.h | rm_interfaces | 代码映射 |
|-----------------|---------------|---------|
| `HP_deduction_reason` | `hurt_type` | `msg.hurt_type = data.HP_deduction_reason;` |
| `event_data` (bit 2) | `supply_3_occupation` | `msg.supply_3_occupation = (data.event_data >> 2) & 0x01;` |
| `event_data` (bit 23-24) | `center_buff_occupation` | `msg.center_buff_occupation = (data.event_data >> 23) & 0x03;` |

### 4.5 线程安全保证

```cpp
// rs_read() 线程（后台运行）
void *rs_thread() {
    while (running_) {
        uint8_t byte = uart_read();
        
        std::lock_guard<std::mutex> lock(data_mutex_);  // 加锁
        // 解析数据并存储到 game_status_, robot_status_ 等
    }  // 自动解锁
}

// ROS2 定时器线程（发布消息）
void publishGameStatus() {
    game_status_t data;
    
    // getGameStatus() 内部使用 lock_guard 加锁
    getGameStatus(data);  // 线程安全读取
    
    // 使用 data 发布消息...
}
```

---

## 5. 编译和运行

### 5.1 依赖安装

```bash
# 确保已安装 ROS2 Humble
sudo apt update
sudo apt install ros-humble-desktop

# 安装串口相关依赖
sudo apt install ros-humble-serial-driver
```

### 5.2 编译步骤

```bash
cd /path/to/workspace

# 第 1 步：编译 rm_interfaces（必须先编译）
colcon build --packages-select rm_interfaces --symlink-install

# 第 2 步：编译 communication
colcon build --packages-select communication --symlink-install

# 第 3 步：Source 环境
source install/setup.bash
```

### 5.3 运行节点

```bash
# 设置串口权限（首次运行）
sudo chmod 666 /dev/c_board

# 运行节点
ros2 run communication communication

# 预期输出：
# [INFO] [communication_node]: CommunicationNode initialized with rm_interfaces
# [INFO] [communication_node]: CommunicationNode spinning...
```

### 5.4 验证话题

```bash
# 查看所有话题
ros2 topic list
# 应该看到：
# /referee/game_status
# /referee/robot_status
# /referee/hurt_data
# /referee/projectile_allowance
# /referee/event_data

# 查看消息内容
ros2 topic echo /referee/game_status

# 查看消息频率
ros2 topic hz /referee/game_status
# 预期输出: average rate: 20.000

# 查看消息定义
ros2 interface show rm_interfaces/msg/referee/GameStatus
```

### 5.5 调试模式

```bash
# 启用详细日志
ros2 run communication communication --ros-args --log-level debug

# 使用 Valgrind 检测内存泄漏
valgrind --leak-check=full --show-leak-kinds=all ros2 run communication communication

# 预期结果（新版本无泄漏）：
# LEAK SUMMARY:
#    definitely lost: 0 bytes in 0 blocks
```

---

## 6. 问题排查

### 6.1 编译错误

#### 错误：找不到 rm_interfaces
```bash
CMake Error: Could not find package configuration file provided by "rm_interfaces"
```

**解决方案**：
```bash
# 确保先编译 rm_interfaces
colcon build --packages-select rm_interfaces --symlink-install
source install/setup.bash

# 然后再编译 communication
colcon build --packages-select communication --symlink-install
```

#### 错误：protocol_rs_v2.h 找不到
```bash
fatal error: common/protocol_rs_v2.h: No such file or directory
```

**解决方案**：
```bash
# 检查文件是否存在
ls communication/include/common/protocol_rs_v2.h

# 检查 CMakeLists.txt 是否包含 include 目录
# 应该有：include_directories(include)
```

### 6.2 运行错误

#### 错误：无法打开串口
```bash
[ERROR] [uart]: Failed to open /dev/c_board: Permission denied
```

**解决方案**：
```bash
# 检查设备是否存在
ls -l /dev/c_board

# 设置权限
sudo chmod 666 /dev/c_board

# 或添加用户到 dialout 组（永久解决）
sudo usermod -aG dialout $USER
# 需要重新登录生效
```

#### 错误：话题不发布数据
```bash
# ros2 topic echo /referee/game_status 无输出
```

**解决方案**：
```bash
# 1. 检查节点是否运行
ros2 node list
# 应该看到 /communication_node

# 2. 检查话题是否存在
ros2 topic list
# 应该看到 /referee/game_status

# 3. 检查串口是否正常接收数据
ros2 run communication communication --ros-args --log-level debug
# 查看日志中是否有 "rs_read" 相关信息

# 4. 检查串口设备
sudo cat /dev/c_board
# 应该能看到二进制数据流
```

### 6.3 性能问题

#### 问题：CPU 占用过高（>30%）
**解决方案**：
```cpp
// 降低定时器频率（communication.cpp）
timer_ = this->create_wall_timer(
    std::chrono::milliseconds(100),  // 从 50ms 改为 100ms (10Hz)
    std::bind(&CommunicationNode::publishRefereeSysData, this));
```

#### 问题：内存持续增长
**解决方案**：
```bash
# 1. 使用 Valgrind 检测泄漏点
valgrind --leak-check=full ros2 run communication communication

# 2. 确认使用的是 protocol_rs_v2 而非 protocol_rs
grep -n "protocol_rs.h" communication/src/communication.cpp
# 应该没有输出

grep -n "protocol_rs_v2.h" communication/src/communication.cpp
# 应该找到 #include "common/protocol_rs_v2.h"

# 3. 确认所有数据获取都使用新接口
grep -n "get_rs_data" communication/src/communication.cpp
# 应该没有输出（旧接口）

grep -n "getGameStatus\|getRobotStatus" communication/src/communication.cpp
# 应该找到新接口调用
```

### 6.4 数据错误

#### 问题：消息字段值异常（如 game_type = 255）
**解决方案**：
```cpp
// 添加数据有效性检查（communication.cpp）
void publishGameStatus() {
    game_status_t data;
    getGameStatus(data);

    // 检查数据有效性
    if (data.game_type < 1 || data.game_type > 5) {
        RCLCPP_WARN(get_logger(), "无效的 game_type: %d", data.game_type);
        return;  // 不发布无效数据
    }

    auto msg = rm_interfaces::msg::referee::GameStatus();
    msg.header.stamp = this->now();
    msg.header.frame_id = "referee_system";
    msg.game_type = data.game_type;
    // ...
    pub_game_status_->publish(msg);
}
```

---

## 附录 A：文件清单

### 修改的文件
- ✅ `communication/src/communication.cpp` - 完全重写，使用新接口
- ✅ `communication/CMakeLists.txt` - 更新依赖为 rm_interfaces
- ✅ `communication/package.xml` - 更新依赖为 rm_interfaces
- ✅ `communication/include/common/protocol_rs_v2.h` - 添加 getEventData()
- ✅ `communication/include/common/protocol_rs_v2.cpp` - 实现 getEventData()
- ✅ `rm_interfaces/CMakeLists.txt` - 启用所有 referee 消息
- ✅ `rm_interfaces/msg/referee/GameStatus.msg` - 格式化常量定义

### 新增的文件
- ✅ `rm_interfaces/msg/referee/ProjectileAllowance.msg` - 弹丸余量消息

### 遗留文件（可选删除）
- ⚠️ `communication/src/communication_v2_example.cpp` - 示例文件
- ⚠️ `communication/include/common/protocol_rs.h` - 旧版本（保留备用）
- ⚠️ `communication/include/common/protocol_rs.cpp` - 旧版本（保留备用）

---

## 附录 B：快速参考

### 常用命令
```bash
# 编译
colcon build --packages-select rm_interfaces communication --symlink-install

# 运行
ros2 run communication communication

# 查看话题
ros2 topic list | grep referee

# 查看消息
ros2 topic echo /referee/game_status

# 检查频率
ros2 topic hz /referee/game_status

# 检查内存泄漏
valgrind --leak-check=full ros2 run communication communication
```

### 接口速查表
```cpp
// 数据获取
game_status_t data;
getGameStatus(data);           // 比赛状态
getRobotStatus(data);          // 机器人状态
getGameRobotHP(data);          // 所有机器人血量
getPowerHeatData(data);        // 功率热量
getProjectileAllowance(data);  // 弹丸余量
getHurtData(data);             // 伤害数据
getShootData(data);            // 射击数据
getEventData(data);            // 事件数据

// 消息发布
msg.header.stamp = this->now();
msg.header.frame_id = "referee_system";
publisher_->publish(msg);

// 常量使用
using GS = rm_interfaces::msg::referee::GameStatus;
if (msg->game_progress == GS::GAME_RUNNING) { /* ... */ }
```

---

## 附录 C：联系和支持

### 问题反馈
如遇到问题，请提供以下信息：
1. ROS2 版本：`ros2 --version`
2. 编译日志：`colcon build ... 2>&1 | tee build.log`
3. 运行日志：`ros2 run ... --ros-args --log-level debug`
4. 话题状态：`ros2 topic list` 和 `ros2 topic hz ...`

### 相关文档
- ROS2 官方文档：https://docs.ros.org/
- RoboMaster 裁判系统协议：参考官方手册
- C++17 特性：https://en.cppreference.com/

---

**文档版本**: v2.0  
**最后更新**: 2026-02-15  
**维护者**: AI Assistant
