#include "mode_aggregator/mode_aggregator_node.hpp"

namespace mode_aggregator
{
    ModeAggregatorNode::ModeAggregatorNode() : Node("mode_aggregator_node"),
                                               current_chassis_mode_(0),
                                               current_gimbal_scan_(false),
                                               current_supercap_mode_(0)
    {
        // 订阅底盘模式、云台扫描状态和超级电容模式
        sub_chassis_mode_ = create_subscription<std_msgs::msg::UInt8>(
            "chassis/mode_cmd", 10, std::bind(&ModeAggregatorNode::onChassisMode, this, std::placeholders::_1));
        sub_gimbal_scan_ = create_subscription<std_msgs::msg::Bool>(
            "gimbal/scan_cmd", 10, std::bind(&ModeAggregatorNode::onGimbalScan, this, std::placeholders::_1));
        sub_supercap_mode_ = create_subscription<std_msgs::msg::UInt8>(
            "chassis/supercapacitor_cmd", 10, std::bind(&ModeAggregatorNode::onSupercapMode, this, std::placeholders::_1));

        // 发布聚合后的机器人状态
        pub_robot_spin_mode_ = create_publisher<std_msgs::msg::UInt8>("robot/spin_mode", 10);

        RCLCPP_INFO(this->get_logger(), "ModeAggregatorNode initialized.");
    }

    void ModeAggregatorNode::onChassisMode(const std_msgs::msg::UInt8::SharedPtr msg)
    {
        current_chassis_mode_ = msg->data;
        publishAggregatedMode();
    }

    void ModeAggregatorNode::onGimbalScan(const std_msgs::msg::Bool::SharedPtr msg)
    {
        current_gimbal_scan_ = msg->data;
        publishAggregatedMode();
    }

    void ModeAggregatorNode::onSupercapMode(const std_msgs::msg::UInt8::SharedPtr msg)
    {
        current_supercap_mode_ = msg->data;
        publishAggregatedMode();
    }

    void ModeAggregatorNode::publishAggregatedMode()
    {
        // bit0: chassis mode (0 or 1)
        // bit1: gimbal scan (0 or 1)
        // bit2: supercap mode (0 or 1)
        uint8_t aggregated_mode = (current_chassis_mode_ & 0x01) |
                                  ((current_gimbal_scan_ ? 1 : 0) << 1) |
                                  ((current_supercap_mode_ & 0x01) << 2);

        std_msgs::msg::UInt8 msg;
        msg.data = aggregated_mode;
        pub_robot_spin_mode_->publish(msg);
    }
} // namespace mode_aggregator

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<mode_aggregator::ModeAggregatorNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}