# test_communication

测试功能包，用于发送 `chassis/mode_cmd` 和 `gimbal/scan_cmd` 话题，测试通信节点。

## 功能

该功能包提供一个测试节点，可以发布以下内容：

- **chassis/mode_cmd** (std_msgs/UInt8): 底盘模式切换命令
  - 0: Normal (普通模式)
  - 1: Gyro (小陀螺模式)

- **gimbal/scan_cmd** (std_msgs/Bool): 大云台扫描控制命令
  - true: 开启扫描
  - false: 关闭扫描

## 编译

```bash
cd /home/sentry_ws
colcon build --packages-select test_communication
```

## 使用方法

### 1. 基础用法 - 使用默认参数

```bash
# 同时发布两个话题，速率为1Hz
ros2 launch test_communication test_communication.launch.py
```

### 2. 自定义参数

```bash
# 仅发布 chassis/mode_cmd，禁用 gimbal/scan_cmd
ros2 launch test_communication test_communication.launch.py \
  publish_gimbal_scan:=false

# 设置底盘模式为 Gyro (1)
ros2 launch test_communication test_communication.launch.py \
  chassis_mode_value:=1

# 开启大云台扫描
ros2 launch test_communication test_communication.launch.py \
  gimbal_scan_value:=true

# 提高发布频率到10Hz
ros2 launch test_communication test_communication.launch.py \
  publish_rate:=10.0

# 联合使用多个参数
ros2 launch test_communication test_communication.launch.py \
  publish_rate:=5.0 \
  chassis_mode_value:=1 \
  gimbal_scan_value:=true
```

### 3. 仅发布单个话题

```bash
# 仅发布 chassis/mode_cmd
ros2 launch test_communication test_communication.launch.py \
  publish_gimbal_scan:=false

# 仅发布 gimbal/scan_cmd
ros2 launch test_communication test_communication.launch.py \
  publish_chassis_mode:=false
```

## 可用参数

| 参数 | 默认值 | 类型 | 说明 |
|------|--------|------|------|
| `publish_chassis_mode` | `true` | bool | 是否发布底盘模式命令 |
| `publish_gimbal_scan` | `true` | bool | 是否发布云台扫描命令 |
| `publish_rate` | `1.0` | float | 发布频率 (Hz) |
| `chassis_mode_value` | `0` | int | 底盘模式值 (0=Normal, 1=Gyro) |
| `gimbal_scan_value` | `false` | bool | 云台扫描值 (true/false) |

## 常见测试场景

### 场景1：测试底盘小陀螺模式

```bash
ros2 launch test_communication test_communication.launch.py \
  publish_gimbal_scan:=false \
  chassis_mode_value:=1 \
  publish_rate:=2.0
```

### 场景2：测试云台扫描

```bash
ros2 launch test_communication test_communication.launch.py \
  publish_chassis_mode:=false \
  gimbal_scan_value:=true \
  publish_rate:=2.0
```

### 场景3：全量测试

```bash
ros2 launch test_communication test_communication.launch.py \
  publish_rate:=3.0 \
  chassis_mode_value:=1 \
  gimbal_scan_value:=true
```

## 验证发布

在另一个终端运行以下命令来验证话题是否被正确发布：

```bash
# 查看 chassis/mode_cmd 话题
ros2 topic echo /chassis/mode_cmd

# 查看 gimbal/scan_cmd 话题
ros2 topic echo /gimbal/scan_cmd

# 查看话题信息
ros2 topic info /chassis/mode_cmd
ros2 topic info /gimbal/scan_cmd
```

## 与 communication 节点整合测试

同时运行 communication 节点和测试节点：

```bash
# 终端1: 启动 communication 节点
ros2 run communication communication

# 终端2: 启动测试发布器
ros2 launch test_communication test_communication.launch.py

# 终端3: 验证消息是否被正确处理
ros2 topic echo /referee/game_status
```

## 节点输出示例

```
[INFO] [test_communication_publisher-1]: Chassis mode publisher created (value: 0)
[INFO] [test_communication_publisher-1]: Gimbal scan publisher created (value: false)
[INFO] [test_communication_publisher-1]: Timer created with rate 1.0 Hz
[INFO] [test_communication_publisher-1]: Published message #10: chassis_mode=0, gimbal_scan=false
[INFO] [test_communication_publisher-1]: Published message #20: chassis_mode=0, gimbal_scan=false
```
