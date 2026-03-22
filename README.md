

## LAUNCH

### 建图

```bash
ros2 launch sentry_bringup mapping.launch.py
```

### 保存地图
> 需要在`mapping.launch.py`中将`octomap`开起来并重新build
```bash
# 保存栅格地图（包括png和yaml）
ros2 run nav2_map_server map_saver_cli -t /projected_map -f test_map --fmt png
# 保存pcd（点云地图）
ros2 service call /map_save std_srvs/srv/Trigger
```

    
### 启动

```bash
ros2 launch sentry_bringup bringup_without_relocalization.py
```

### 可视化

```bash
ros2 launch visualize visualize_launch.py
```

## 当前launch结构
- 第一层`bringup_without_relocalization.py`
- 第二层`mapping` `virtual_base_link` `communication` `nav2`
 
## 涉及的参数文件
- fastlio配置参数
`/home/sentry_ws/src/sentry_bringup/params/fast_lio_mapping_param.yaml`
- nav2参数
`/home/sentry_ws/src/sentry_bringup/params/nav2_params.yaml`

## 其他
### 对参数的调整
- nav2
    - `inflation_radius`0.2->0.4
    - `collision_cost`30->50
    - `cost_scaling_factor`10->15
    - `max_obstacle_intensity`2->3
    - `obstacle_max_range`7->10
    - `robot_radius` 0.35->0.3