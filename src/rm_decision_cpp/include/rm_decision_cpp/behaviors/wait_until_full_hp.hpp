#ifndef RM_DECISION_CPP__BEHAVIORS__WAIT_UNTIL_FULL_HP_HPP_
#define RM_DECISION_CPP__BEHAVIORS__WAIT_UNTIL_FULL_HP_HPP_

#include "behaviortree_cpp/action_node.h"
#include <rclcpp/rclcpp.hpp>

namespace rm_decision
{
    /**
     * @brief 等待血量回满节点（异步节点，可返回 RUNNING）
     * 返回 SUCCESS: 血量已接近满血（容许10点以内偏差）
     * 返回 RUNNING: 还在等待回血
     */
    class WaitUntilFullHP : public BT::StatefulActionNode
    {
    public:
        WaitUntilFullHP(const std::string &name, const BT::NodeConfig &config)
            : BT::StatefulActionNode(name, config) {}

        static BT::PortsList providedPorts()
        {
            return {
                BT::InputPort<uint16_t>("current_HP", "当前血量"),
                BT::InputPort<uint16_t>("maximum_HP", "最大血量")
            };
        }

        BT::NodeStatus onStart() override
        {
            // 启动时检查一次
            return checkHP();
        }

        BT::NodeStatus onRunning() override
        {
            // 每帧检查血量
            return checkHP();
        }

        void onHalted() override
        {
            // 被中断时无需特殊处理
        }

    private:
        BT::NodeStatus checkHP()
        {
            uint16_t hp = 0, max_hp = 0;
            
            if (!getInput("current_HP", hp))
            {
                throw BT::RuntimeError("Missing required input [current_HP]");
            }
            
            if (!getInput("maximum_HP", max_hp))
            {
                throw BT::RuntimeError("Missing required input [maximum_HP]");
            }
            
            // 血量接近满血（容差10点）则返回成功
            if (hp >= (max_hp - 10))
            {
                return BT::NodeStatus::SUCCESS;
            }
            
            return BT::NodeStatus::RUNNING;
        }
    };

} // namespace rm_decision

#endif
