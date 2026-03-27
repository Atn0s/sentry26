#ifndef RM_DECISION_CPP__BEHAVIORS__TOPICS2BLACKBOARD_HPP_
#define RM_DECISION_CPP__BEHAVIORS__TOPICS2BLACKBOARD_HPP_

#include <rclcpp/rclcpp.hpp>
#include "behaviortree_cpp/action_node.h"
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

// 假设这些是您根据 2026 协议定义的自定义消息接口
#include "rm_interfaces/msg/game_status.hpp"          // 0x0001
#include "rm_interfaces/msg/robot_status.hpp"         // 0x0201
#include "rm_interfaces/msg/hurt_data.hpp"            // 0x0206
#include "rm_interfaces/msg/projectile_allowance.hpp" // 0x0208
#include "rm_interfaces/msg/event_data.hpp"           // 0x0101
#include "auto_aim_interfaces/msg/status.hpp"         // 自瞄状态
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "rm_interfaces/msg/auto_aim_info.hpp"         

namespace rm_decision
{
    class Topics2Blackboard : public BT::SyncActionNode
    {
    public:
        Topics2Blackboard(const std::string &name, const BT::NodeConfig &config,
                          std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();

        BT::NodeStatus tick() override;

    private:
        // ROS 2 Subscriptions
        rclcpp::Subscription<rm_interfaces::msg::GameStatus>::SharedPtr game_status_sub_;
        rclcpp::Subscription<rm_interfaces::msg::RobotStatus>::SharedPtr robot_status_sub_;
        rclcpp::Subscription<rm_interfaces::msg::HurtData>::SharedPtr hurt_data_sub_;
        rclcpp::Subscription<rm_interfaces::msg::ProjectileAllowance>::SharedPtr projectile_sub_;
        rclcpp::Subscription<rm_interfaces::msg::EventData>::SharedPtr event_data_sub_;
        rclcpp::Subscription<auto_aim_interfaces::msg::Status>::SharedPtr autoaim_sub_;
        // 假设底盘反馈也通过一个 Topic 发送
        rclcpp::Subscription<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr self_pose_sub_;
        rclcpp::Publisher<rm_interfaces::msg::AutoAimInfo>::SharedPtr auto_aim_info_pub_;
        uint8_t current_game_progress_ = 0;
        uint8_t is_red_team_ = 2;

        // Callbacks
        void game_status_cb(const rm_interfaces::msg::GameStatus::SharedPtr msg);
        void robot_status_cb(const rm_interfaces::msg::RobotStatus::SharedPtr msg);
        void hurt_data_cb(const rm_interfaces::msg::HurtData::SharedPtr msg);
        void projectile_cb(const rm_interfaces::msg::ProjectileAllowance::SharedPtr msg);
        void event_data_cb(const rm_interfaces::msg::EventData::SharedPtr msg);
        void publishGameInfoToAutoAim();

        std::shared_ptr<rclcpp::Node> node_;
    };
} // namespace rm_decision

#endif // RM_DECISION_CPP__BEHAVIORS__TOPICS2BLACKBOARD_HPP_