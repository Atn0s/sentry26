#include <rclcpp/rclcpp.hpp>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>
#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/groot2_publisher.h"

// 导入所有自定义行为节点
#include "rm_decision_cpp/behaviors/topics2blackboard.hpp"
#include "rm_decision_cpp/behaviors/nav2pose.hpp"
#include "rm_decision_cpp/behaviors/health_status_monitor.hpp"
#include "rm_decision_cpp/behaviors/patrol_move.hpp"
#include "rm_decision_cpp/behaviors/robot_control_actions.hpp"
#include "rm_decision_cpp/behaviors/sentry_decision_cmd.hpp"
#include "rm_decision_cpp/behaviors/wait_until_full_hp.hpp"

using namespace rm_decision;

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("sentry_tree_node");

  // 1. 初始化 TF2 (虽然部分节点下放，但导航和定位仍需 TF)
  auto tf_buffer = std::make_shared<tf2_ros::Buffer>(node->get_clock());
  auto tf_listener = std::make_shared<tf2_ros::TransformListener>(*tf_buffer);

  // 2. 声明与获取参数
  node->declare_parameter<std::string>("tree_xml_path", "");
  node->declare_parameter<int>("tick_period_ms", 50); // 默认 20Hz 决策频率
  node->declare_parameter<int>("groot_port", 5555);

  std::string tree_xml_path = node->get_parameter("tree_xml_path").as_string();
  int tick_period_ms = node->get_parameter("tick_period_ms").as_int();
  int groot_port = node->get_parameter("groot_port").as_int();

  if (tree_xml_path.empty())
  {
    RCLCPP_ERROR(node->get_logger(), "Tree XML path is empty! Please set 'tree_xml_path' param.");
    return 1;
  }

  // 3. 注册行为树节点
  BT::BehaviorTreeFactory factory;

  // 数据流节点
  factory.registerNodeType<Topics2Blackboard>("Topics2Blackboard", node);

  // 条件监控节点
  factory.registerNodeType<HealthStatusMonitor>("HealthStatusMonitor");

  // 简单条件节点 (使用 Lambda 快速注册)
  factory.registerSimpleCondition("IsEnemyLocked", [&](BT::TreeNode &bt_node)
                                  {
    auto locked = bt_node.getInput<bool>("autoaim_is_locked");
    return (locked && locked.value()) ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE; });

  // 导航与移动节点
  factory.registerNodeType<Nav2Pose>("Nav2Pose", node);
  factory.registerNodeType<PatrolMove>("PatrolMove", node);

  // 底盘与云台控制节点
  factory.registerNodeType<SetChassisMode>("SetChassisMode", node);
  factory.registerNodeType<SetGimbalScan>("SetGimbalScan", node);
  factory.registerNodeType<SetSupercapacitorMode>("SetSupercapacitorMode", node);

  // 2026 裁判系统指令节点
  factory.registerNodeType<SentryDecisionCmd>("SentryDecisionCmd", node);

  // 等待回血节点
  factory.registerNodeType<WaitUntilFullHP>("WaitUntilFullHP");

  // 4. 加载并创建树
  auto tree = factory.createTreeFromFile(tree_xml_path);

  // 5. 启动 Groot2 实时可视化调试
  RCLCPP_INFO(node->get_logger(), "Starting Groot2 publisher on port %d", groot_port);
  BT::Groot2Publisher publisher(tree, groot_port);

  // 6. 主循环
  RCLCPP_INFO(node->get_logger(), "Sentry Behavior Tree initialized. Ticking at %d ms.", tick_period_ms);

  rclcpp::WallRate loop_rate{std::chrono::milliseconds(tick_period_ms)};

  while (rclcpp::ok())
  {
    // 处理所有 ROS 2 订阅回调 (更新 Blackboard 数据源)
    rclcpp::spin_some(node);

    // 运行行为树的一次 Tick
    // 注意：由于使用了 Parallel 和 Reactive 节点，每一帧都会重新评估高优先级分支
    tree.tickOnce();

    loop_rate.sleep();
  }

  rclcpp::shutdown();
  return 0;
}