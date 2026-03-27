#include "rm_decision_cpp/behaviors/patrol_move.hpp"
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>

namespace rm_decision
{
    PatrolMove::PatrolMove(const std::string &name, const BT::NodeConfig &config,
                           std::shared_ptr<rclcpp::Node> node)
        : BT::StatefulActionNode(name, config), node_(node), current_point_idx_(0)
    {
        action_client_ = rclcpp_action::create_client<NavigateToPose>(node_, "navigate_to_pose");
    }

    BT::PortsList PatrolMove::providedPorts()
    {
        return {};
    }

    BT::NodeStatus PatrolMove::onStart()
    {
        // 1. 巡逻点参数名
        std::string param_name = "patrol_points";

        // 3. 从参数服务器读取巡逻点数组
        // 参数格式: [x1, y1, yaw1, x2, y2, yaw2, ...]
        if (!node_->has_parameter(param_name))
        {
            node_->declare_parameter(param_name, std::vector<double>{});
        }

        std::vector<double> points_flat = node_->get_parameter(param_name).as_double_array();

        // 4. 将一维数组解析为 Point 结构（每3个元素为一组）
        patrol_points_.clear();
        for (size_t i = 0; i + 2 < points_flat.size(); i += 3)
        {
            Point p;
            p.x = points_flat[i];
            p.y = points_flat[i + 1];
            p.yaw = points_flat[i + 2];
            patrol_points_.push_back(p);
        }

        if (patrol_points_.empty())
        {
            RCLCPP_ERROR(node_->get_logger(), "PatrolMove: No patrol points loaded from '%s'", param_name.c_str());
            return BT::NodeStatus::FAILURE;
        }

        RCLCPP_INFO(node_->get_logger(), "PatrolMove: Loaded %zu patrol points",
                    patrol_points_.size());

        // 5. 读取停留时长参数
        if (!node_->has_parameter("patrol_dwell_time_ms"))
        {
            node_->declare_parameter("patrol_dwell_time_ms", 3000);
        }
        dwell_duration_ms_ = node_->get_parameter("patrol_dwell_time_ms").as_int();
        RCLCPP_INFO(node_->get_logger(), "PatrolMove: Dwell time = %d ms", dwell_duration_ms_);

        // 6. 开始执行第一个点
        current_point_idx_ = 0;
        is_dwelling_ = false;
        send_next_goal();

        return BT::NodeStatus::RUNNING;
    }

    BT::NodeStatus PatrolMove::onRunning()
    {
        if (is_dwelling_)
        {
            // 停留计时中：检查是否已到时
            double elapsed_ms = (node_->now() - dwell_start_time_).nanoseconds() / 1e6;
            if (elapsed_ms >= dwell_duration_ms_)
            {
                is_dwelling_ = false;
                current_point_idx_ = (current_point_idx_ + 1) % patrol_points_.size();
                RCLCPP_INFO(node_->get_logger(), "PatrolMove: Dwell complete. Moving to point %zu",
                            current_point_idx_);
                send_next_goal();
                current_nav_status_ = BT::NodeStatus::RUNNING;
            }
        }
        else if (current_nav_status_ == BT::NodeStatus::SUCCESS)
        {
            // 到达巡逻点，进入停留等待
            RCLCPP_INFO(node_->get_logger(), "PatrolMove: Reached point %zu. Dwelling for %d ms...",
                        current_point_idx_, dwell_duration_ms_);
            is_dwelling_ = true;
            dwell_start_time_ = node_->now();
        }
        else if (current_nav_status_ == BT::NodeStatus::FAILURE)
        {
            // 导航失败（可能被挡死），跳过这个点去下一个
            RCLCPP_WARN(node_->get_logger(), "PatrolMove: Nav failed for point %zu, trying next...",
                        current_point_idx_);
            is_dwelling_ = false;
            current_point_idx_ = (current_point_idx_ + 1) % patrol_points_.size();
            send_next_goal();
            current_nav_status_ = BT::NodeStatus::RUNNING;
        }

        return BT::NodeStatus::RUNNING; // 巡逻节点除非被打断，否则永远返回 RUNNING
    }

    void PatrolMove::send_next_goal()
    {
        if (!action_client_->wait_for_action_server(std::chrono::seconds(1)))
        {
            current_nav_status_ = BT::NodeStatus::FAILURE;
            return;
        }

        auto p = patrol_points_[current_point_idx_];

        // 注意: 不再需要红蓝镜像处理，因为配置文件已分别定义
        // 直接使用配置文件中的坐标

        auto goal_msg = NavigateToPose::Goal();
        goal_msg.pose.header.frame_id = "map";
        goal_msg.pose.header.stamp = node_->now();
        goal_msg.pose.pose.position.x = p.x;
        goal_msg.pose.pose.position.y = p.y;

        tf2::Quaternion q;
        q.setRPY(0, 0, p.yaw);
        goal_msg.pose.pose.orientation = tf2::toMsg(q);

        auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
        send_goal_options.result_callback = std::bind(&PatrolMove::result_callback, this, std::placeholders::_1);

        RCLCPP_INFO(node_->get_logger(), "PatrolMove: Navigating to point %zu [%.2f, %.2f, %.2f]",
                    current_point_idx_, p.x, p.y, p.yaw);
        action_client_->async_send_goal(goal_msg, send_goal_options);

        // 🎯 进入巡逻模式时，切换姿态为进攻模式 (1)
        RCLCPP_WARN(node_->get_logger(), "========== Sentry Mode Switched to: ATTACK (进攻模式) ==========");

        current_nav_status_ = BT::NodeStatus::RUNNING;
    }

    void PatrolMove::result_callback(const GoalHandleNav::WrappedResult &result)
    {
        if (result.code == rclcpp_action::ResultCode::SUCCEEDED)
        {
            current_nav_status_ = BT::NodeStatus::SUCCESS;
        }
        else
        {
            current_nav_status_ = BT::NodeStatus::FAILURE;
        }
    }

    void PatrolMove::onHalted()
    {
        RCLCPP_INFO(node_->get_logger(), "Patrol Halted. Canceling nav...");
        action_client_->async_cancel_all_goals();
        is_dwelling_ = false;
    }

} // namespace rm_decision