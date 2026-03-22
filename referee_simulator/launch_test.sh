#!/bin/bash
# 快速启动脚本 - 同时启动模拟器和决策系统

echo "========================================="
echo "  RoboMaster Sentry Test Environment   "
echo "========================================="
echo ""

# 设置工作空间
WORKSPACE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$WORKSPACE_ROOT"

# Source ROS2 环境
if [ -f "install/setup.bash" ]; then
    source install/setup.bash
else
    echo "错误：找不到 install/setup.bash"
    echo "请先编译工作空间："
    echo "  colcon build --packages-select referee_simulator rm_decision_cpp"
    exit 1
fi

# 启动裁判系统模拟器（后台）
echo "[1/2] 启动裁判系统模拟器..."
ros2 run referee_simulator gui &
SIMULATOR_PID=$!

sleep 2

# 启动决策系统
echo "[2/2] 启动哨兵决策系统..."
ros2 launch rm_decision_cpp run.launch.py &
DECISION_PID=$!

echo ""
echo "========================================="
echo "✅ 系统启动完成！"
echo "========================================="
echo ""
echo "裁判系统模拟器 PID: $SIMULATOR_PID"
echo "决策系统 PID: $DECISION_PID"
echo ""
echo "提示："
echo "  1. 在模拟器界面选择场景进行测试"
echo "  2. 按 Ctrl+C 停止所有进程"
echo ""

# 等待用户中断
wait
