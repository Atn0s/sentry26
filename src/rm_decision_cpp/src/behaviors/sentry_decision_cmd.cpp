#include "rm_decision_cpp/behaviors/sentry_decision_cmd.hpp"

namespace rm_decision
{
    SentryDecisionCmd::SentryDecisionCmd(const std::string &name, const BT::NodeConfig &config,
                                         std::shared_ptr<rclcpp::Node> node)
        : BT::SyncActionNode(name, config), node_(node), total_bought_bullets_(0)
    {
        sentry_cmd_pub_ = node_->create_publisher<rm_interfaces::msg::SentryCmd>("referee/sentry_cmd", 10);
        last_send_time_ = node_->now();
    }

    BT::PortsList SentryDecisionCmd::providedPorts()
    {
        return {
            BT::InputPort<uint16_t>("current_HP"),
            BT::InputPort<uint16_t>("remaining_gold_coin"),
            BT::InputPort<uint16_t>("projectile_allowance_17mm"),
            BT::InputPort<bool>("chassis_spin_state") // 用于判断当前姿态
        };
    }

    BT::NodeStatus SentryDecisionCmd::tick()
    {
        // 限制发送频率，建议 1Hz - 5Hz，避免占用串口带宽
        auto now = node_->now();
        if ((now - last_send_time_).seconds() < 0.5)
        {
            return BT::NodeStatus::SUCCESS;
        }

        // 1. 获取 Blackboard 数据
        uint16_t hp = 0;
        uint16_t gold = 0;
        uint16_t ammo = 0;
        bool is_spinning = false;

        if (!getInput("current_HP", hp) ||
            !getInput("remaining_gold_coin", gold) ||
            !getInput("projectile_allowance_17mm", ammo))
        {
            return BT::NodeStatus::FAILURE;
        }
        getInput("chassis_spin_state", is_spinning);

        // 2. 构造 SentryCmd 消息
        rm_interfaces::msg::SentryCmd cmd_msg;

        // 远程兑换发弹量 (由于RMUL2026哨兵弹量有限，此逻辑很关键)
        // 策略：如果弹药少于50发且金币足够（假设10金币换50发），则增加兑换值
        if (ammo < 50 && gold >= 10)
        {
            // 注意：此值必须单调递增。例如每次增加50
            total_bought_bullets_ += 50;
            RCLCPP_INFO(node_->get_logger(), "Ammo Low! Requesting 50 more bullets. Total: %u", total_bought_bullets_);
        }

        // 3. 发布消息
        // 注意：消息结构已更新，直接设置各字段而非位域
        cmd_msg.resurrection_en = (hp == 0);
        cmd_msg.buy_resurrection_en = false;
        cmd_msg.buy_projectile_allowance = total_bought_bullets_;
        cmd_msg.buy_projectile_times = 0;
        cmd_msg.buy_hp_times = 0;
        sentry_cmd_pub_->publish(cmd_msg);

        last_send_time_ = now;
        return BT::NodeStatus::SUCCESS;
    }

} // namespace rm_decision