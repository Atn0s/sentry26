#ifndef MODE_AGGREGATOR_NODE_HPP_
#define MODE_AGGREGATOR_NODE_HPP_

#include "rclcpp/rclcpp.hpp"
#include <std_msgs/msg/u_int8.hpp>
#include <std_msgs/msg/bool.hpp>

namespace mode_aggregator
{
    class ModeAggregatorNode : public rclcpp::Node
    {
    public:
        ModeAggregatorNode();

    private:
        void onChassisMode(const std_msgs::msg::UInt8::SharedPtr msg);
        void onGimbalScan(const std_msgs::msg::Bool::SharedPtr msg);
        void onSupercapMode(const std_msgs::msg::UInt8::SharedPtr msg);
        void publishAggregatedMode();

        // 状态缓存
        uint8_t current_chassis_mode_;
        bool current_gimbal_scan_;
        uint8_t current_supercap_mode_;

        // 订阅者
        rclcpp::Subscription<std_msgs::msg::UInt8>::SharedPtr sub_chassis_mode_;
        rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_gimbal_scan_;
        rclcpp::Subscription<std_msgs::msg::UInt8>::SharedPtr sub_supercap_mode_;

        // 发布者
        rclcpp::Publisher<std_msgs::msg::UInt8>::SharedPtr pub_robot_spin_mode_;
    };
} // namespace mode_aggregator

#endif // MODE_AGGREGATOR_NODE_HPP_