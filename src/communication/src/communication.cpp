// ==================== Communication Node ====================
// 统一通信节点，使用 rm_interfaces 消息格式
// 发布话题符合 topics2blackboard 订阅需求

#include "rclcpp/rclcpp.hpp"
#include "common/protocol_rs_v2.h"
#include <geometry_msgs/msg/twist.hpp>
#include <std_msgs/msg/u_int8.hpp>
#include <std_msgs/msg/bool.hpp>

// 使用 rm_interfaces 消息
#include "rm_interfaces/msg/game_status.hpp"
#include "rm_interfaces/msg/robot_status.hpp"
#include "rm_interfaces/msg/hurt_data.hpp"
#include "rm_interfaces/msg/projectile_allowance.hpp"
#include "rm_interfaces/msg/event_data.hpp"

#define SERIAL_DEVICE "/dev/referee_system"

// ==================== CommunicationNode ====================
class CommunicationNode : public ProtocolRS, public rclcpp::Node
{
public:
  CommunicationNode()
      : ProtocolRS(SERIAL_DEVICE), Node("communication_node")
  {
    // 初始化订阅者和发布者
    initSubscribers();
    initPublishers();

    RCLCPP_INFO(this->get_logger(), "CommunicationNode initialized with rm_interfaces");
  }

private:
  // ========== 初始化订阅者（ROS2 → 串口）==========
  void initSubscribers()
  {
    // 底盘速度控制
    sub_cmd_vel_ = this->create_subscription<geometry_msgs::msg::Twist>(
        "cmd_vel", 10,
        std::bind(&CommunicationNode::onCmdVel, this, std::placeholders::_1));

    // // 底盘小陀螺模式切换
    // sub_chassis_mode_ = this->create_subscription<std_msgs::msg::UInt8>(
    //     "chassis/mode_cmd", 10,
    //     std::bind(&CommunicationNode::onChassisMode, this, std::placeholders::_1));

    // // 大云台扫描控制
    // sub_gimbal_scan_ = this->create_subscription<std_msgs::msg::Bool>(
    //     "gimbal/scan_cmd", 10,
    //     std::bind(&CommunicationNode::onGimbalScan, this, std::placeholders::_1));

    // // 哨兵姿态控制
    // sub_sentry_mode_ = this->create_subscription<std_msgs::msg::UInt8>(
    //     "/sentry_mode", 10,
    //     std::bind(&CommunicationNode::onSentryMode, this, std::placeholders::_1));

    // 哨兵小陀螺，大云台，超级电容总控
    sub_robot_spin_mode_ = this->create_subscription<std_msgs::msg::UInt8>(
        "robot/spin_mode", 10,
        std::bind(&CommunicationNode::onRobotSpinMode, this, std::placeholders::_1));
  }

  // ========== 初始化发布者（串口 → ROS2）==========
  void initPublishers()
  {
    // 创建发布器（匹配 topics2blackboard 订阅话题）
    pub_game_status_ = this->create_publisher<rm_interfaces::msg::GameStatus>(
        "referee/game_status", 10);
    pub_robot_status_ = this->create_publisher<rm_interfaces::msg::RobotStatus>(
        "referee/robot_status", 10);
    pub_hurt_data_ = this->create_publisher<rm_interfaces::msg::HurtData>(
        "referee/hurt_data", 10);
    pub_projectile_allowance_ = this->create_publisher<rm_interfaces::msg::ProjectileAllowance>(
        "referee/projectile_allowance", 10);
    pub_event_data_ = this->create_publisher<rm_interfaces::msg::EventData>(
        "referee/event_data", 10);

    // 创建定时器（50ms = 20Hz）
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(50),
        std::bind(&CommunicationNode::publishRefereeSysData, this));
  }

  // ========== 订阅回调（接收控制命令并发送到串口）==========
  void onCmdVel(const geometry_msgs::msg::Twist::SharedPtr msg)
  {
    msg_move_cmd_t move_cmd;
    move_cmd.vx = static_cast<float>(msg->linear.x * 2.0);
    move_cmd.vy = static_cast<float>(-msg->linear.y * 2.0); // +0.0f 消除 IEEE 754 负零(-0.0f)
    move_cmd.vw = static_cast<float>(msg->angular.z * 2.0);
    move_cmd.top_flag = 0;

    rs_send(MSG_MOVE_CMD_ID, (uint8_t *)&move_cmd, sizeof(msg_move_cmd_t));
  }

  // void onChassisMode(const std_msgs::msg::UInt8::SharedPtr msg)
  // {
  //   uint8_t mode = msg->data; // 0: Normal, 1: Gyro
  //   chassis_mode_cmd_t chassis_mode_cmd;
  //   chassis_mode_cmd.chassis_mode = mode;
  //   rs_send(MSG_CHASSIS_MODE_ID, (uint8_t *)&chassis_mode_cmd, sizeof(chassis_mode_cmd_t));
  // }

  // void onGimbalScan(const std_msgs::msg::Bool::SharedPtr msg)
  // {
  //   uint8_t enable = msg->data ? 1 : 0;
  //   gimbal_mode_cmd_t gimbal_mode_cmd;
  //   gimbal_mode_cmd.gimbal_mode = enable;
  //   rs_send(MSG_GIMBAL_MODE_ID, (uint8_t *)&gimbal_mode_cmd, sizeof(gimbal_mode_cmd_t));
  // }

  // void onSentryMode(const std_msgs::msg::UInt8::SharedPtr msg)
  // {
  //   uint32_t posture = msg->data;
  //   // 确保姿态值在合法范围内 (1: 进攻, 2: 防御, 3: 移动)
  //   if (posture < 1 || posture > 3)
  //     posture = 3;

  //   // 构造发送包，将目标姿态放到 bit 21-22 位置，其他位默认设为 0
  //   uint32_t local_sentry_cmd = (posture << 21);

  //   sentry_cmd_t sentry_cmd_pack;
  //   sentry_cmd_pack.sentry_cmd = local_sentry_cmd;
  //   rs_send(SENTRY_CMD_ID, (uint8_t *)&sentry_cmd_pack, sizeof(sentry_cmd_t));
  // }

  void onRobotSpinMode(const std_msgs::msg::UInt8::SharedPtr msg)
  {
    uint8_t mode = msg->data; // bit0: chassis mode, bit1: gimbal scan, bit2: supercap mode
    robot_spin_cmd_t robot_spin_cmd;
    robot_spin_cmd.robot_spin_mode = mode;
    for(int i = 0; i < 10;i++)
    {
      rs_send(ROBOT_SPIN_CMD_ID, (uint8_t *)&robot_spin_cmd, sizeof(robot_spin_cmd_t));
      rclcpp::sleep_for(std::chrono::milliseconds(50)); // 10ms 间隔发送，确保命令被接收
      RCLCPP_INFO(this->get_logger(), "Sent robot_spin_mode command: 0x%02X", mode);
    }
  }

  // ========== 定时器回调（读取串口数据并发布到 ROS2）==========
  void publishRefereeSysData()
  {
    // 发布所有裁判系统消息
    publishGameStatus();
    publishRobotStatus();
    publishHurtData();
    publishProjectileAllowance();
    publishEventData();
  }

  void publishGameStatus()
  {
    game_status_t data;
    getGameStatus(data); // 线程安全读取

    auto msg = rm_interfaces::msg::GameStatus();
    msg.header.stamp = this->now();         // 设置时间戳
    msg.header.frame_id = "referee_system"; // 设置坐标系
    msg.game_type = data.game_type;
    msg.game_progress = data.game_progress;
    msg.stage_remain_time = data.stage_remain_time;
    msg.sync_time_stamp = data.SyncTimeStamp;

    pub_game_status_->publish(msg);
  }

  void publishRobotStatus()
  {
    robot_status_t data;
    getRobotStatus(data);

    auto msg = rm_interfaces::msg::RobotStatus();
    msg.robot_id = data.robot_id;
    msg.robot_level = data.robot_level;
    msg.current_hp = data.current_HP;
    msg.max_hp = data.maximum_HP;
    msg.shooter_barrel_cooling_value = data.shooter_barrel_cooling_value;
    msg.shooter_barrel_heat_limit = data.shooter_barrel_heat_limit;
    msg.chassis_power_limit = data.chassis_power_limit;
    msg.power_management_gimbal_output = data.power_management_gimbal_output;
    msg.power_management_chassis_output = data.power_management_chassis_output;
    msg.power_management_shooter_output = data.power_management_shooter_output;

    pub_robot_status_->publish(msg);
  }

  void publishHurtData()
  {
    hurt_data_t data;
    getHurtData(data);

    auto msg = rm_interfaces::msg::HurtData();
    msg.armor_id = data.armor_id;
    msg.hurt_type = data.HP_deduction_reason; // 字段名映射

    pub_hurt_data_->publish(msg);
  }

  void publishProjectileAllowance()
  {
    projectile_allowance_t data;
    getProjectileAllowance(data);

    auto msg = rm_interfaces::msg::ProjectileAllowance();
    msg.projectile_allowance_17mm = data.projectile_allowance_17mm;
    msg.projectile_allowance_42mm = data.projectile_allowance_42mm;
    msg.remaining_gold_coin = data.remaining_gold_coin;

    pub_projectile_allowance_->publish(msg);
  }

  void publishEventData()
  {
    event_data_t data;
    getEventData(data);

    auto msg = rm_interfaces::msg::EventData();
    // 解析事件位域（仅 RMUL 适用字段）
    msg.supply_3_occupation = (data.event_data >> 2) & 0x01;     // bit 2: 己方补给区占领状态
    msg.center_buff_occupation = (data.event_data >> 23) & 0x03; // bit 23-24: 中心增益点占领状态 (0-3)

    pub_event_data_->publish(msg);
  }

private:
  // 订阅者
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_cmd_vel_;
  // rclcpp::Subscription<std_msgs::msg::UInt8>::SharedPtr sub_chassis_mode_;
  // rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_gimbal_scan_;
  // rclcpp::Subscription<std_msgs::msg::UInt8>::SharedPtr sub_sentry_mode_;
  rclcpp::Subscription<std_msgs::msg::UInt8>::SharedPtr sub_robot_spin_mode_;

  // 发布者
  rclcpp::Publisher<rm_interfaces::msg::GameStatus>::SharedPtr pub_game_status_;
  rclcpp::Publisher<rm_interfaces::msg::RobotStatus>::SharedPtr pub_robot_status_;
  rclcpp::Publisher<rm_interfaces::msg::HurtData>::SharedPtr pub_hurt_data_;
  rclcpp::Publisher<rm_interfaces::msg::ProjectileAllowance>::SharedPtr pub_projectile_allowance_;
  rclcpp::Publisher<rm_interfaces::msg::EventData>::SharedPtr pub_event_data_;

  // 定时器
  rclcpp::TimerBase::SharedPtr timer_;
};

// ==================== Main ====================
int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<CommunicationNode>();

  RCLCPP_INFO(node->get_logger(), "CommunicationNode spinning...");
  rclcpp::spin(node);

  rclcpp::shutdown();
  return 0;
}

/*
==================== 使用说明 ====================

【发布话题】（匹配 topics2blackboard 订阅）:
  - referee/game_status         (GameStatus)
  - referee/robot_status        (RobotStatus)
  - referee/hurt_data           (HurtData)
  - referee/projectile_allowance (ProjectileAllowance)
  - referee/event_data          (EventData)

【订阅话题】（接收控制命令）:
  - cmd_vel                     (geometry_msgs/Twist)

【线程安全保证】:
  ✅ rs_read() 线程写入 recv_buf_，使用 data_mutex_ 保护
  ✅ 所有 getData<T>() 读取时加锁，避免竞态条件

【内存管理】:
  ✅ 栈分配：所有数据结构在栈上，自动释放
  ✅ 无 malloc/free：完全避免内存泄洏

【编译依赖】:
  - rclcpp
  - geometry_msgs
  - rm_interfaces

==========================================
*/
