#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"

class WaypointNavigator : public rclcpp::Node
{
public:
  using NavigateToPose = nav2_msgs::action::NavigateToPose;
  using GoalHandleNav = rclcpp_action::ClientGoalHandle<NavigateToPose>;

  WaypointNavigator()
  : Node("waypoint_navigator")
  {
    action_client_ = rclcpp_action::create_client<NavigateToPose>(this, "navigate_to_pose");

    // 按用户要求：先走12个路点，最后到达目标点(6,5)
    waypoints_ = {
      {6.0, 0.0},
      {7.0, 1.0},
      {6.0, 2.0},
      {0.0, 1.0},
      {-1.0, 2.0},
      {0.0, 3.0},
      {6.0, 2.0},
      {7.0, 3.0},
      {6.0, 4.0},
      {0.0, 3.0},
      {-1.0, 4.0},
      {0.0, 5.0},
      {6.0, 5.0}
    };

    timer_ = this->create_wall_timer(
      std::chrono::milliseconds(500),
      std::bind(&WaypointNavigator::tick, this));
  }

private:
  void tick()
  {
    if (finished_) {
      return;
    }

    if (!action_client_->wait_for_action_server(std::chrono::milliseconds(200))) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(), *this->get_clock(), 2000,
        "Waiting for navigate_to_pose action server...");
      return;
    }

    if (goal_in_progress_) {
      return;
    }

    if (current_index_ >= waypoints_.size()) {
      finished_ = true;
      RCLCPP_INFO(this->get_logger(), "All waypoints completed, shutting down.");
      rclcpp::shutdown();
      return;
    }

    send_goal(waypoints_[current_index_].first, waypoints_[current_index_].second);
  }

  void send_goal(double x, double y)
  {
    NavigateToPose::Goal goal_msg;
    goal_msg.pose.header.frame_id = "map";
    goal_msg.pose.header.stamp = this->now();
    goal_msg.pose.pose.position.x = x;
    goal_msg.pose.pose.position.y = y;
    goal_msg.pose.pose.position.z = 0.0;

    // 统一朝向x正方向，如需按路径切向可再扩展
    tf2::Quaternion q;
    q.setRPY(0.0, 0.0, 0.0);
    goal_msg.pose.pose.orientation = tf2::toMsg(q);

    rclcpp_action::Client<NavigateToPose>::SendGoalOptions options;

    options.goal_response_callback =
      [this, x, y](std::shared_ptr<GoalHandleNav> goal_handle)
      {
        if (!goal_handle) {
          goal_in_progress_ = false;
          RCLCPP_ERROR(this->get_logger(), "Goal rejected: [%.2f, %.2f]", x, y);
          rclcpp::shutdown();
        } else {
          RCLCPP_INFO(this->get_logger(), "Goal accepted: [%.2f, %.2f]", x, y);
        }
      };

    options.result_callback =
      [this](const GoalHandleNav::WrappedResult & result)
      {
        goal_in_progress_ = false;

        if (result.code == rclcpp_action::ResultCode::SUCCEEDED) {
          const auto reached = waypoints_[current_index_];
          RCLCPP_INFO(
            this->get_logger(),
            "Reached waypoint %zu/%zu: [%.2f, %.2f]",
            current_index_ + 1, waypoints_.size(), reached.first, reached.second);
          ++current_index_;
        } else {
          RCLCPP_ERROR(
            this->get_logger(),
            "Navigation failed at waypoint %zu, code=%d",
            current_index_ + 1, static_cast<int>(result.code));
          rclcpp::shutdown();
        }
      };

    goal_in_progress_ = true;
    action_client_->async_send_goal(goal_msg, options);

    RCLCPP_INFO(
      this->get_logger(),
      "Sending waypoint %zu/%zu: [%.2f, %.2f]",
      current_index_ + 1, waypoints_.size(), x, y);
  }

  rclcpp_action::Client<NavigateToPose>::SharedPtr action_client_;
  rclcpp::TimerBase::SharedPtr timer_;

  std::vector<std::pair<double, double>> waypoints_;
  std::size_t current_index_ {0};
  bool goal_in_progress_ {false};
  bool finished_ {false};
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<WaypointNavigator>();
  rclcpp::spin(node);
  return 0;
}
