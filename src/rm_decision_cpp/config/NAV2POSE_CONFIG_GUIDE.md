# Nav2Pose 导航点配置说明

## 概述

Nav2Pose 节点现在支持从配置文件读取预定义位置，红蓝双方可以配置完全不同的坐标。

## 配置文件位置

`BUPT_rm_decision_cpp/config/node_params.yaml`

## 配置格式

### 预定义位置定义

```yaml
# 红方预定义位置（基于红方场地坐标系）
# 格式：[x, y, yaw]（单位：米、弧度）
red_supply_zone: [6.0, 0.0, 0.0]          # 红方补给区
red_control_zone: [0.0, 0.0, 0.0]         # 红方控制中心
red_start_zone: [-5.0, 0.0, 0.0]          # 红方起始区

# 蓝方预定义位置（基于蓝方场地坐标系）
blue_supply_zone: [-5.5, 0.0, 3.14]       # 蓝方补给区（可能位置不同）
blue_control_zone: [0.0, 0.0, 3.14]       # 蓝方控制中心
blue_start_zone: [5.0, 0.0, 3.14]         # 蓝方起始区
```

### 参数说明

| 参数 | 单位 | 说明 | 示例 |
|------|------|------|------|
| x | 米 (m) | 相对于地图原点的X坐标 | 6.0 |
| y | 米 (m) | 相对于地图原点的Y坐标 | 0.0 |
| yaw | 弧度 (rad) | 机器人朝向角度 | 0.0（朝向+X轴） |

**角度对照表**：
- `0.0` = 0° (朝向+X轴)
- `1.57` ≈ 90° (朝向+Y轴)
- `3.14` ≈ 180° (朝向-X轴)
- `-1.57` ≈ -90° (朝向-Y轴)

---

## XML 使用方式

### 语法

```xml
<Nav2Pose name="NodeName" 
          location="位置名称" 
          is_red_team="{is_red_team}"/>
```

### 示例

```xml
<!-- 前往补给区 -->
<Nav2Pose name="GoToSupplyZone" 
          location="supply_zone" 
          is_red_team="{is_red_team}"/>

<!-- 前往控制区 -->
<Nav2Pose name="GoToControlZone" 
          location="control_zone" 
          is_red_team="{is_red_team}"/>

<!-- 前往起始区 -->
<Nav2Pose name="GoToStartZone" 
          location="start_zone" 
          is_red_team="{is_red_team}"/>
```

---

## 工作原理

### 1. 位置名称解析

当 XML 中使用 `location="supply_zone"` 时：

- **红方机器人**（is_red_team=true）：读取 `red_supply_zone` 参数
- **蓝方机器人**（is_red_team=false）：读取 `blue_supply_zone` 参数

### 2. 参数名构造规则

```
参数名 = (is_red ? "red_" : "blue_") + location
```

示例：
- `location="supply_zone"` + `is_red_team=true` → `red_supply_zone`
- `location="control_zone"` + `is_red_team=false` → `blue_control_zone`

### 3. 无需镜像转换

由于红蓝双方的坐标已在配置文件中分别定义，代码**不再进行自动镜像转换**。

---

## 如何添加新位置

### 1. 在配置文件中定义

```yaml
# 添加新的位置：防守点
red_defense_point: [3.0, 2.0, 1.57]
blue_defense_point: [-2.8, 1.8, -1.57]
```

### 2. 在 XML 中使用

```xml
<Nav2Pose name="GoToDefensePoint" 
          location="defense_point" 
          is_red_team="{is_red_team}"/>
```

### 3. 重启节点生效

不需要重新编译，只需重启：

```bash
ros2 launch rm_decision_cpp run.launch.py
```

---

## 常用位置配置示例

### 示例1：对称场地

如果红蓝双方场地完全对称：

```yaml
# 红方
red_supply_zone: [6.0, 0.0, 0.0]
red_control_zone: [0.0, 0.0, 0.0]

# 蓝方（镜像）
blue_supply_zone: [-6.0, 0.0, 3.14]
blue_control_zone: [0.0, 0.0, 3.14]
```

### 示例2：非对称场地

如果红蓝双方补给区位置不同：

```yaml
# 红方补给区在右上角
red_supply_zone: [6.5, 2.0, 0.78]

# 蓝方补给区在左下角（不是镜像）
blue_supply_zone: [-5.8, -1.5, -2.35]
```

### 示例3：多个战术位置

```yaml
# 红方
red_supply_zone: [6.0, 0.0, 0.0]          # 补给区
red_control_zone: [0.0, 0.0, 0.0]         # 控制区
red_defense_line: [2.0, 0.0, 3.14]        # 防守线
red_attack_point: [4.0, 1.5, 0.78]        # 进攻点
red_retreat_point: [-3.0, 0.0, 0.0]       # 撤退点

# 蓝方
blue_supply_zone: [-5.5, 0.0, 3.14]
blue_control_zone: [0.0, 0.0, 3.14]
blue_defense_line: [-1.8, 0.0, 0.0]
blue_attack_point: [-3.8, 1.2, 2.35]
blue_retreat_point: [3.2, 0.0, 3.14]
```

---

## 调试与验证

### 1. 查看启动日志

节点发送导航目标时会打印：

```
[INFO] Nav2: Sending goal to supply_zone [6.00, 0.00, 0.00] (Team: RED)
```

### 2. 参数检查

查看当前加载的参数：

```bash
ros2 param get /sentry_tree_node red_supply_zone
```

### 3. RViz 可视化

在 RViz 中订阅 `/navigate_to_pose/_action/goal` 话题查看目标点。

### 4. 错误排查

**错误1：参数未定义**

```
[ERROR] Nav2Pose: Invalid pose data for 'red_xxx_zone' (expected 3 values, got 0)
```

**解决**：检查配置文件中是否定义了该位置。

**错误2：坐标格式错误**

```
[ERROR] Nav2Pose: Invalid pose data for 'red_supply_zone' (expected 3 values, got 2)
```

**解决**：确保配置格式为 `[x, y, yaw]`，包含3个数值。

---

## 与 PatrolMove 的区别

| 特性 | Nav2Pose | PatrolMove |
|------|----------|------------|
| **用途** | 导航到单个固定点 | 循环巡逻多个点 |
| **配置格式** | `[x, y, yaw]` | `[x1, y1, yaw1, x2, y2, yaw2, ...]` |
| **使用场景** | 补给区、控制区等战术点 | 巡逻路线、扫描区域 |
| **返回状态** | SUCCESS/FAILURE（到达后结束） | RUNNING（持续循环） |

---

## 迁移指南

### 从旧版本（硬编码坐标）迁移

#### 旧版 XML：

```xml
<Nav2Pose name="GoToSupplyZone" 
          x="6.0" y="0.0" yaw="0.0" 
          is_red_team="{is_red_team}"/>
```

#### 新版 XML：

```xml
<Nav2Pose name="GoToSupplyZone" 
          location="supply_zone" 
          is_red_team="{is_red_team}"/>
```

#### 迁移步骤：

1. 将原 XML 中的坐标值复制到配置文件：
   ```yaml
   red_supply_zone: [6.0, 0.0, 0.0]  # 从 x="6.0" y="0.0" yaw="0.0" 提取
   ```

2. 为蓝方添加对应坐标（如果需要非对称）：
   ```yaml
   blue_supply_zone: [-5.5, 0.0, 3.14]
   ```

3. 更新 XML 使用位置名称

4. 重启节点测试

---

## 常见问题

### Q: 是否需要重新编译？
**A:** 不需要，修改配置文件后重启节点即可。

### Q: 能否动态切换位置？
**A:** 可以，通过 `ros2 param set` 命令修改参数，但需要在下次导航时生效。

### Q: 如何让红蓝使用相同坐标？
**A:** 将红蓝双方配置为相同值即可。

### Q: 支持相对坐标吗？
**A:** 不支持，所有坐标相对于地图原点（frame_id="map"）。

---

## 更新记录

- **2026-02-16**: 初始版本，支持从配置文件读取预定义位置
