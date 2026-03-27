#ifndef RM_DECISION_CPP__BEHAVIORS__PATROL_MOVE_HPP_
#define RM_DECISION_CPP__BEHAVIORS__PATROL_MOVE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include "behaviortree_cpp/action_node.h"
#include <vector>
#include <chrono>

namespace rm_decision
{
    class PatrolMove : public BT::StatefulActionNode
    {
    public:
        using NavigateToPose = nav2_msgs::action::NavigateToPose;
        using GoalHandleNav = rclcpp_action::ClientGoalHandle<NavigateToPose>;

        PatrolMove(const std::string &name, const BT::NodeConfig &config,
                   std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();

        // 节点启动：解析巡逻点并发送第一个目标
        BT::NodeStatus onStart() override;

        // 运行中：轮询导航状态，若到达则切换点
        BT::NodeStatus onRunning() override;

        // 被打断：取消当前导航
        void onHalted() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp_action::Client<NavigateToPose>::SharedPtr action_client_;

        // 存储巡逻点的结构
        struct Point
        {
            double x;
            double y;
            double yaw;
        };
        std::vector<Point> patrol_points_;
        size_t current_point_idx_;

        BT::NodeStatus current_nav_status_;

        // 停留计时
        bool is_dwelling_ = false;
        rclcpp::Time dwell_start_time_;
        int dwell_duration_ms_ = 3000;

        // 发送导航目标的内部函数
        void send_next_goal();
        void result_callback(const GoalHandleNav::WrappedResult &result);
    };
} // namespace rm_decision

#endif