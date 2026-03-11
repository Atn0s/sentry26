#ifndef RM_DECISION_CPP__BEHAVIORS__NAV2POSE_HPP_
#define RM_DECISION_CPP__BEHAVIORS__NAV2POSE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <geometry_msgs/msg/pose_with_covariance_stamped.hpp>
#include "behaviortree_cpp/action_node.h"
#include <cmath>

namespace rm_decision
{
    class Nav2Pose : public BT::StatefulActionNode
    {
    public:
        using NavigateToPose = nav2_msgs::action::NavigateToPose;
        using GoalHandleNav = rclcpp_action::ClientGoalHandle<NavigateToPose>;

        Nav2Pose(const std::string &name, const BT::NodeConfig &config,
                 std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();

        // 节点首次启动时调用
        BT::NodeStatus onStart() override;

        // 只要返回 RUNNING，每一帧 tick 都会调用此函数
        BT::NodeStatus onRunning() override;

        // 当节点被行为树打断（更高优先级分支触发）时调用
        void onHalted() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp_action::Client<NavigateToPose>::SharedPtr action_client_;

        BT::NodeStatus nav_result_;
        bool goal_accepted_;
        
        // 保存当前的goal_handle，用于区分不同的导航任务
        std::shared_ptr<GoalHandleNav> current_goal_handle_;
        
        // 位置订阅和目标位置
        rclcpp::Subscription<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr pose_sub_;
        double current_x_ = 0.0;
        double current_y_ = 0.0;
        double target_x_ = 0.0;
        double target_y_ = 0.0;
        bool position_valid_ = false;

        // 异步回调：处理导航最终结果
        void result_callback(const GoalHandleNav::WrappedResult &result);
        
        // 位置回调
        void pose_callback(const geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg);
        
        // 检查是否真的到达目标（距离验证）
        bool verify_goal_reached(double tolerance = 0.5);
    };
} // namespace rm_decision

#endif