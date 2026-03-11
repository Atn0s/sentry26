@echo off
REM 快速启动脚本 - Windows 版本

echo ==========================================
echo   RoboMaster Sentry Test Environment
echo ==========================================
echo.

REM 设置工作空间
cd /d "%~dp0\.."

REM Source ROS2 环境
if exist "install\setup.bat" (
    call install\setup.bat
) else (
    echo 错误：找不到 install\setup.bat
    echo 请先编译工作空间：
    echo   colcon build --packages-select referee_simulator rm_decision_cpp
    pause
    exit /b 1
)

REM 启动裁判系统模拟器（新窗口）
echo [1/2] 启动裁判系统模拟器...
start "Referee Simulator" ros2 run referee_simulator gui

timeout /t 2 /nobreak >nul

REM 启动决策系统（新窗口）
echo [2/2] 启动哨兵决策系统...
start "Decision System" ros2 launch rm_decision_cpp run.launch.py

echo.
echo ==========================================
echo 系统启动完成！
echo ==========================================
echo.
echo 已在新窗口中启动：
echo   1. 裁判系统模拟器
echo   2. 哨兵决策系统
echo.
echo 使用方法：
echo   1. 在模拟器界面选择场景进行测试
echo   2. 关闭窗口停止对应进程
echo.
pause
