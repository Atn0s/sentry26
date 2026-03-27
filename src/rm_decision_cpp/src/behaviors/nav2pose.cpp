#include "rm_decision_cpp/behaviors/nav2pose.hpp"
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <nav_msgs/msg/odometry.hpp>

namespace rm_decision
{
    Nav2Pose::Nav2Pose(const std::string &name, const BT::NodeConfig &config,
                       std::shared_ptr<rclcpp::Node> node)
        : BT::StatefulActionNode(name, config), node_(node)
    {
        action_client_ = rclcpp_action::create_client<NavigateToPose>(node_, "navigate_to_pose");

        // 订阅小车当前位置（slam_toolbox发布的/pose话题）
        pose_sub_ = node_->create_subscription<nav_msgs::msg::Odometry>(
            "/state_estimation", 10,
            std::bind(&Nav2Pose::pose_callback, this, std::placeholders::_1));
    }

    void Nav2Pose::pose_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
    {
        current_x_ = msg->pose.pose.position.x;
        current_y_ = msg->pose.pose.position.y;
        position_valid_ = true;
    }

    bool Nav2Pose::verify_goal_reached(double tolerance)
    {
        if (!position_valid_)
        {
            RCLCPP_WARN(node_->get_logger(), "Nav2: Cannot verify goal - position not available");
            return false;
        }

        double dx = current_x_ - target_x_;
        double dy = current_y_ - target_y_;
        double distance = std::sqrt(dx * dx + dy * dy);

        RCLCPP_INFO(node_->get_logger(),
                    "Nav2: Distance to target: %.2f m (current: [%.2f, %.2f], target: [%.2f, %.2f])",
                    distance, current_x_, current_y_, target_x_, target_y_);

        return distance <= tolerance;
    }

    BT::PortsList Nav2Pose::providedPorts()
    {
        return {
            BT::InputPort<std::string>("location", "Predefined location name (e.g., 'supply_zone', 'control_zone')")};
    }

    BT::NodeStatus Nav2Pose::onStart()
    {
        if (!action_client_->wait_for_action_server(std::chrono::seconds(1)))
        {
            RCLCPP_ERROR(node_->get_logger(), "Nav2 Action Server not available!");
            return BT::NodeStatus::FAILURE;
        }

        // 1. 获取位置名称
        std::string location;

        if (!getInput("location", location))
        {
            RCLCPP_ERROR(node_->get_logger(), "Nav2Pose: Missing 'location' input");
            return BT::NodeStatus::FAILURE;
        }

        // 2. 参数名即位置名
        std::string param_name = location;

        // 3. 从参数服务器读取目标位置 [x, y, yaw]
        if (!node_->has_parameter(param_name))
        {
            node_->declare_parameter(param_name, std::vector<double>{});
        }

        std::vector<double> pose_data = node_->get_parameter(param_name).as_double_array();

        if (pose_data.size() != 3)
        {
            RCLCPP_ERROR(node_->get_logger(), "Nav2Pose: Invalid pose data for '%s' (expected 3 values, got %zu)",
                         param_name.c_str(), pose_data.size());
            return BT::NodeStatus::FAILURE;
        }

        double x = pose_data[0];
        double y = pose_data[1];
        double yaw = pose_data[2];

        // 保存目标位置用于后续验证
        target_x_ = x;
        target_y_ = y;

        // 4. 构造导航 Goal（不再需要红蓝镜像，配置文件已分开）
        auto goal_msg = NavigateToPose::Goal();
        goal_msg.pose.header.frame_id = "map";
        goal_msg.pose.header.stamp = node_->now();
        goal_msg.pose.pose.position.x = x;
        goal_msg.pose.pose.position.y = y;

        tf2::Quaternion q;
        q.setRPY(0, 0, yaw);
        goal_msg.pose.pose.orientation = tf2::toMsg(q);

        // 5. 设置异步回调并发送
        auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();

        // 目标接受回调：保存goal_handle
        send_goal_options.goal_response_callback =
            [this](std::shared_ptr<GoalHandleNav> goal_handle)
        {
            if (!goal_handle)
            {
                RCLCPP_ERROR(node_->get_logger(), "Nav2: Goal was rejected!");
                nav_result_ = BT::NodeStatus::FAILURE;
            }
            else
            {
                current_goal_handle_ = goal_handle;
            }
        };

        send_goal_options.result_callback = std::bind(&Nav2Pose::result_callback, this, std::placeholders::_1);

        // 清除旧的goal_handle，避免接收到旧目标的结果
        current_goal_handle_.reset();

        action_client_->async_send_goal(goal_msg, send_goal_options);

        RCLCPP_INFO(node_->get_logger(), "Nav2: Sending goal to %s [%.2f, %.2f, %.2f]",
                    location.c_str(), x, y, yaw);

        // 🎯 导航移动操作时，切换姿态为移动模式 (3)
        RCLCPP_WARN(node_->get_logger(), "========== Sentry Mode Switched to: MOVE (移动模式) ==========");

        nav_result_ = BT::NodeStatus::RUNNING;
        return BT::NodeStatus::RUNNING;
    }

    BT::NodeStatus Nav2Pose::onRunning()
    {
        // 这里不进行任何阻塞操作
        // nav_result_ 会在 result_callback 回调中被修改
        return nav_result_;
    }

    void Nav2Pose::result_callback(const GoalHandleNav::WrappedResult &result)
    {
        // 检查这个result是否是当前goal的结果（防止接收到旧目标的结果）
        if (!current_goal_handle_ || result.goal_id != current_goal_handle_->get_goal_id())
        {
            RCLCPP_DEBUG(node_->get_logger(), "Nav2: Ignoring result from old/canceled goal");
            return;
        }

        switch (result.code)
        {
        case rclcpp_action::ResultCode::SUCCEEDED:
            // Nav2报告成功，但需要验证是否真的到达
            if (verify_goal_reached(1.0))
            {
                RCLCPP_INFO(node_->get_logger(), "Nav2: Goal reached and verified!");
                nav_result_ = BT::NodeStatus::SUCCESS;
            }
            else
            {
                RCLCPP_ERROR(node_->get_logger(), "Nav2: Goal reported as reached but verification failed! Retrying...");
                nav_result_ = BT::NodeStatus::FAILURE;
            }
            break;
        case rclcpp_action::ResultCode::ABORTED:
            RCLCPP_ERROR(node_->get_logger(), "Nav2: Goal aborted!");
            nav_result_ = BT::NodeStatus::FAILURE;
            break;
        case rclcpp_action::ResultCode::CANCELED:
            RCLCPP_WARN(node_->get_logger(), "Nav2: Goal canceled!");
            nav_result_ = BT::NodeStatus::FAILURE;
            break;
        default:
            nav_result_ = BT::NodeStatus::FAILURE;
            break;
        }
    }

    void Nav2Pose::onHalted()
    {
        // 关键：当行为树切换分支（如血量低去回血）时，必须取消当前的导航任务
        RCLCPP_WARN(node_->get_logger(), "Nav2Pose Halted! Canceling current navigation...");
        action_client_->async_cancel_all_goals();
        nav_result_ = BT::NodeStatus::FAILURE;
        // 清除goal_handle，后续不再接受这个目标的结果
        current_goal_handle_.reset();
    }

} // namespace rm_decision