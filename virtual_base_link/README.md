# Virtual Base Link Publisher

## 概述

这个功能包提供一个虚拟底盘链接（Virtual Base Link）的发布工具，用于解决大云台旋转导致的导航轨迹螺旋化问题。

当机器人的大云台（turret）在移动过程中自旋时，实际的 `base_link` 会跟随旋转。但 Nav2 导航堆栈基于 `base_link` 发布速度指令，这会导致底盘按照旋转后的方向运动，造成螺旋线走位。

## 解决方案

该节点创建一个 **虚拟底盘坐标系**（`virtual_base_link`），该坐标系：
- ✅ **位置同步**：x, y, z 始终跟随实际的 `base_link`
- ❌ **不旋转**：yaw 角固定为 0（或保留 roll/pitch）

通过让 Nav2 基于 `virtual_base_link` 工作，导航指令始终在固定参考框架中生成，同时底盘位置信息仍然正确，消除螺旋线问题。

---

## 架构

```
odom (不动)
├── virtual_base_link  ← Nav2 使用的参考框架（不旋转）
│   └── position from base_link, yaw = 0
│
└── base_link          ← 实际底盘（随云台旋转）
    └── driven by turret/platform
```

## 使用

### 1. 编译
```bash
cd ~/sentry_ws
colcon build --packages-select virtual_base_link
source install/setup.bash
```

### 2. 启动（方式 A：独立启动）
```bash
ros2 launch virtual_base_link virtual_base_link.launch.py
```

### 3. 启动（方式 B：通过导航启动）

在 `sentry_bringup/launch/navigation.launch.py` 中添加：
```python
from launch.launch_description_sources import PythonLaunchDescriptionSource

# ... 其他代码 ...

start_virtual_base_link = IncludeLaunchDescription(
    PythonLaunchDescriptionSource(os.path.join(
        get_package_share_directory('virtual_base_link'), 'launch', 'virtual_base_link.launch.py'
    ))
)

# 在 ld.add_action() 中添加：
ld.add_action(start_virtual_base_link)
```

---

## 参数配置

| 参数名 | 类型 | 默认值 | 说明 |
|------|------|------|------|
| `parent_frame` | string | `odom` | 父坐标系（通常不改） |
| `child_frame` | string | `virtual_base_link` | 虚拟底盘的名称 |
| `base_link_frame` | string | `base_link` | 实际底盘坐标系 |
| `publish_rate` | double | `50.0` | 发布频率（Hz） |
| `preserve_roll_pitch` | bool | `false` | 是否保留 roll/pitch 角（仅重置 yaw） |

### 使用示例

```bash
# 自定义虚拟坐标系名称
ros2 launch virtual_base_link virtual_base_link.launch.py \
  child_frame:=chassis_virtual

# 设置发布频率为 100Hz
ros2 launch virtual_base_link virtual_base_link.launch.py \
  publish_rate:=100.0

# 保留 roll/pitch（例如斜坡行走场景）
ros2 launch virtual_base_link virtual_base_link.launch.py \
  preserve_roll_pitch:=true
```

---

## Nav2 配置修改

需要修改 `nav2_params.yaml`，将所有的 `robot_base_frame` 改为 `virtual_base_link`：

```yaml
# 修改这些位置：
bt_navigator:
  ros__parameters:
    robot_base_frame: virtual_base_link  # ← 改这里

local_costmap:
  ros__parameters:
    robot_base_frame: virtual_base_link  # ← 改这里

global_costmap:
  ros__parameters:
    robot_base_frame: virtual_base_link  # ← 改这里

mppi_controller:
  ros__parameters:
    robot_base_frame: virtual_base_link  # ← 改这里

behavior_server:
  ros__parameters:
    robot_base_frame: virtual_base_link  # ← 改这里
```

---

## TF 树验证

启动后，查看 TF 树：
```bash
# 显示 TF 树
ros2 run tf2_tools view_frames.py

# 或使用 rviz 查看：
rviz2 -d <config_file.rviz>  # 勾选 TF 显示
```

预期结构：
```
odom
├── virtual_base_link (不旋转，固定 yaw=0)
└── base_link (随云台旋转)
```

---

## 速度指令流向

```
Nav2 导航堆栈
    ↓
robot_base_frame = virtual_base_link
    ↓
控制器生成 cmd_vel (在 virtual_base_link 坐标系中)
    ↓
速度平滑器
    ↓
小车底盘控制器 (解析固定方向的速度指令)
    ↓
底盘(只接收 x, y 速度，z=0 转速)
```

---

## 常见问题

### 1. 虚拟坐标系不出现？
- 检查 `base_link` 是否正常发布（`ros2 topic echo /tf`）
- 检查节点日志：`ros2 node info /virtual_base_link_publisher`

### 2. 位置漂移？
- 虚拟坐标系会精确跟踪 `base_link` 的位置，不会漂移
- 如有漂移，检查 SLAM/定位模块

### 3. 云台旋转时底盘仍然转向？
- 确保 Nav2 config 中所有 `robot_base_frame` 都改为 `virtual_base_link`
- 检查小车底盘控制器是否正确解析速度指令

### 4. 需要保留倾斜角（roll/pitch）？
```bash
ros2 launch virtual_base_link virtual_base_link.launch.py \
  preserve_roll_pitch:=true
```

---

## 原理

虚拟底盘发布器的核心算法：

```
1. 从 TF 获取：base_link 在 odom 中的变换 (T_odom_base)
2. 提取信息：
   - position: [x, y, z] ← 保留
   - rotation: (roll, pitch, yaw) ← 仅保留 roll/pitch，yaw 设为 0
3. 发布新变换：T_odom_virtual = [x, y, z, 0, 0, 0] (以四元数形式)
4. 频率：50Hz (可配置)
```

这样，虽然实际底盘旋转，但 Nav2 看到的"作用点"始终指向一个方向。

---

## 参考资源

- [ROS2 TF2 文档](https://docs.ros.org/en/humble/Concepts/Advanced/Tf2/Main.html)
- [Nav2 参数配置](https://navigation.ros.org/)
- [四元数欧拉角转换](https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles)
