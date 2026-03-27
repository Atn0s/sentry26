#include "rm_decision_cpp/behaviors/robot_control_actions.hpp"

namespace rm_decision
{

    // ================= SetChassisMode 实现 =================

    SetChassisMode::SetChassisMode(const std::string &name, const BT::NodeConfig &config,
                                   std::shared_ptr<rclcpp::Node> node)
        : BT::SyncActionNode(name, config), node_(node)
    {
        // 创建底盘模式发布者，建议 Topic 名称与电控协议一致
        chassis_mode_pub_ = node_->create_publisher<std_msgs::msg::UInt8>("chassis/mode_cmd", 10);
    }

    BT::PortsList SetChassisMode::providedPorts()
    {
        return {
            BT::InputPort<int>("mode", "0: Normal, 1: Gyro"),
            BT::OutputPort<bool>("chassis_spin_state", "Current chassis spin state (true: gyro mode, false: normal mode)")};
    }

    BT::NodeStatus SetChassisMode::tick()
    {
        int mode = 0;
        if (!getInput("mode", mode))
        {
            return BT::NodeStatus::FAILURE;
        }

        // 发布底盘模式命令到电控
        std_msgs::msg::UInt8 msg;
        msg.data = mode;
        chassis_mode_pub_->publish(msg);

        // 同步更新黑板中的底盘状态（mode == 1 表示小陀螺模式）
        bool is_gyro_mode = (mode == 1);
        setOutput("chassis_spin_state", is_gyro_mode);

        // RCLCPP_INFO(node_->get_logger(), "Decision: Set Chassis Mode to %s (spin_state: %s)",
        //             (mode == 1 ? "GYRO" : "NORMAL"),
        //             (is_gyro_mode ? "true" : "false"));
        return BT::NodeStatus::SUCCESS;
    }

    SetSupercapacitorMode::SetSupercapacitorMode(const std::string &name, const BT::NodeConfig &config,
                                                 std::shared_ptr<rclcpp::Node> node)
        : BT::SyncActionNode(name, config), node_(node)
    {
        // 创建超级电容模式发布者
        supercapacitor_mode_pub_ = node_->create_publisher<std_msgs::msg::UInt8>("chassis/supercapacitor_cmd", 10);
    }

    BT::PortsList SetSupercapacitorMode::providedPorts()
    {
        return {BT::InputPort<int>("mode", "0: Disable, 1: Enable")};
    }

    BT::NodeStatus SetSupercapacitorMode::tick()
    {
        int mode = 0;
        if (!getInput("mode", mode))
        {
            return BT::NodeStatus::FAILURE;
        }

        // 发布超级电容模式命令到电控
        std_msgs::msg::UInt8 msg;
        msg.data = mode;
        supercapacitor_mode_pub_->publish(msg);

        // RCLCPP_INFO(node_->get_logger(), "Decision: Set Supercapacitor Mode to %s",
        //             (mode == 1 ? "ENABLE" : "DISABLE"));
        return BT::NodeStatus::SUCCESS;
    }

    // ================= SetGimbalScan 实现 =================

    SetGimbalScan::SetGimbalScan(const std::string &name, const BT::NodeConfig &config,
                                 std::shared_ptr<rclcpp::Node> node)
        : BT::SyncActionNode(name, config), node_(node)
    {
        // 创建云台扫描开关发布者
        gimbal_scan_pub_ = node_->create_publisher<std_msgs::msg::Bool>("gimbal/scan_cmd", 10);
    }

    BT::PortsList SetGimbalScan::providedPorts()
    {
        return {BT::InputPort<bool>("enable", "True to start 360 scan, False to stop")};
    }

    BT::NodeStatus SetGimbalScan::tick()
    {
        bool enable = false;
        if (!getInput("enable", enable))
        {
            return BT::NodeStatus::FAILURE;
        }

        std_msgs::msg::Bool msg;
        msg.data = enable;
        gimbal_scan_pub_->publish(msg);

        // RCLCPP_INFO(node_->get_logger(), "Decision: %s Gimbal Scan", (enable ? "ENABLE" : "DISABLE"));
        return BT::NodeStatus::SUCCESS;
    }

} // namespace rm_decision