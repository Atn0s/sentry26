#ifndef RM_DECISION_CPP__BEHAVIORS__HEALTH_STATUS_MONITOR_HPP_
#define RM_DECISION_CPP__BEHAVIORS__HEALTH_STATUS_MONITOR_HPP_

#include "behaviortree_cpp/condition_node.h"
#include <rclcpp/rclcpp.hpp>

namespace rm_decision
{
    /**
     * @brief 健康状态监控节点（迟滞比较逻辑）
     * 返回 SUCCESS: 需要回血 / 正在回血中
     * 返回 FAILURE: 血量健康 / 已回满血
     */
    class HealthStatusMonitor : public BT::ConditionNode
    {
    public:
        HealthStatusMonitor(const std::string &name, const BT::NodeConfig &config);

        static BT::PortsList providedPorts();

        BT::NodeStatus tick() override;

    private:
        bool is_recovering_; // 内部状态：记录当前是否处于“必须回血”的状态
    };
} // namespace rm_decision

#endif