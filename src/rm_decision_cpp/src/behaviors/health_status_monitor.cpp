#include "rm_decision_cpp/behaviors/health_status_monitor.hpp"

namespace rm_decision
{
    HealthStatusMonitor::HealthStatusMonitor(const std::string &name, const BT::NodeConfig &config)
        : BT::ConditionNode(name, config), is_recovering_(false)
    {
    }

    BT::PortsList HealthStatusMonitor::providedPorts()
    {
        return {
            BT::InputPort<std::uint16_t>("current_HP"),
            BT::InputPort<std::uint16_t>("maximum_HP"),
            BT::InputPort<std::uint16_t>("stage_remain_time")};
    }

    BT::NodeStatus HealthStatusMonitor::tick()
    {
        // 1. 获取 Blackboard 数据
        std::uint16_t hp = 0;
        std::uint16_t max_hp = 400; // 默认值
        std::uint16_t remain_time = 0;

        if (!getInput("current_HP", hp) || !getInput("maximum_HP", max_hp) || !getInput("stage_remain_time", remain_time))
        {
            return BT::NodeStatus::FAILURE;
        }

        // 2. 根据剩余时间确定触发阈值 (根据您的流程图逻辑)
        // 比赛总长5分钟(300s)，剩余时间大于1分半(90s)时，阈值为150
        std::uint16_t low_threshold = (remain_time > 90) ? 150 : 80;

        // 设定回满血的退出阈值 - 必须接近满血才退出（增加稳定性）
        // 使用更高的阈值防止在回血过程中因轻微波动而退出
        std::uint16_t high_threshold = max_hp - 20;

        // 3. 施密特触发器逻辑（带稳定性增强）
        if (is_recovering_)
        {
            // 状态 A: 正在回血中 -> 必须回到高阈值才能退出
            if (hp >= high_threshold)
            {
                is_recovering_ = false; // 已回满，重置状态
                RCLCPP_INFO(rclcpp::get_logger("HealthMonitor"), "HP fully recovered to %d. Resuming combat.", hp);
                return BT::NodeStatus::FAILURE; // 退出生存分支
            }
            else
            {
                // 还没回满，继续保持回血状态
                // 即使血量略微上升也不退出，确保回血动作完成
                return BT::NodeStatus::SUCCESS;
            }
        }
        else
        {
            // 状态 B: 正常战斗中 -> 检查是否掉血到阈值以下
            if (hp < low_threshold)
            {
                is_recovering_ = true; // 触发回血
                
                // 🎯 血量过低时，切换姿态为防御模式 (2)
                RCLCPP_WARN(rclcpp::get_logger("HealthMonitor"), 
                           "========== Sentry Mode Switched to: DEFENSE (防御模式) ==========");
                RCLCPP_WARN(rclcpp::get_logger("HealthMonitor"), 
                           "HP critically low (%d < %d). Initiating recovery sequence!", 
                           hp, low_threshold);
                return BT::NodeStatus::SUCCESS; // 进入生存分支
            }
            else
            {
                // 血量充沛，保持战斗状态
                return BT::NodeStatus::FAILURE;
            }
        }
    }

} // namespace rm_decision