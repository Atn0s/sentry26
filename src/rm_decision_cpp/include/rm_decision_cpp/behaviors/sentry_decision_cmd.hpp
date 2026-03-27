#ifndef RM_DECISION_CPP__BEHAVIORS__SENTRY_DECISION_CMD_HPP_
#define RM_DECISION_CPP__BEHAVIORS__SENTRY_DECISION_CMD_HPP_

#include <rclcpp/rclcpp.hpp>
#include "behaviortree_cpp/action_node.h"
#include "rm_interfaces/msg/sentry_cmd.hpp" // 假设对应0x0120的ROS2自定义消息

namespace rm_decision
{
    /**
     * @brief 哨兵自主决策指令节点 (对应官方协议 0x0120)
     * 作用：自动确认复活、根据金币兑换弹药、同步机器人姿态至裁判系统
     */
    class SentryDecisionCmd : public BT::SyncActionNode
    {
    public:
        SentryDecisionCmd(const std::string &name, const BT::NodeConfig &config,
                          std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();

        BT::NodeStatus tick() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp::Publisher<rm_interfaces::msg::SentryCmd>::SharedPtr sentry_cmd_pub_;

        // 协议要求：弹药兑换值必须单调递增 (见PDF第32页)
        uint32_t total_bought_bullets_;

        // 记录上一次发送的时间，防止发送频率过高
        rclcpp::Time last_send_time_;
    };
} // namespace rm_decision

#endif