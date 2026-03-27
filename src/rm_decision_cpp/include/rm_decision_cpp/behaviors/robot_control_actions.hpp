#ifndef RM_DECISION_CPP__BEHAVIORS__ROBOT_CONTROL_ACTIONS_HPP_
#define RM_DECISION_CPP__BEHAVIORS__ROBOT_CONTROL_ACTIONS_HPP_

#include <rclcpp/rclcpp.hpp>
#include "behaviortree_cpp/action_node.h"
#include "std_msgs/msg/bool.hpp"
#include "std_msgs/msg/u_int8.hpp"

namespace rm_decision
{

    /**
     * @brief 设置底盘模式节点
     * 输入端口 "mode": 0 为普通随动/导航模式, 1 为小陀螺模式
     */
    class SetChassisMode : public BT::SyncActionNode
    {
    public:
        SetChassisMode(const std::string &name, const BT::NodeConfig &config,
                       std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();
        BT::NodeStatus tick() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp::Publisher<std_msgs::msg::UInt8>::SharedPtr chassis_mode_pub_;
    };

    /**
     * @brief 设置超级电容模式节点
     * 输入端口 "mode": 0 关闭超级电容, 1 开启超级电容
     */
    class SetSupercapacitorMode : public BT::SyncActionNode
    {
    public:
        SetSupercapacitorMode(const std::string &name, const BT::NodeConfig &config,
                              std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();
        BT::NodeStatus tick() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp::Publisher<std_msgs::msg::UInt8>::SharedPtr supercapacitor_mode_pub_;
    };

    /**
     * @brief 设置云台扫描状态节点
     * 输入端口 "enable": true 开启大云台匀速自旋搜敌, false 停止自旋交给自瞄控制
     */
    class SetGimbalScan : public BT::SyncActionNode
    {
    public:
        SetGimbalScan(const std::string &name, const BT::NodeConfig &config,
                      std::shared_ptr<rclcpp::Node> node);

        static BT::PortsList providedPorts();
        BT::NodeStatus tick() override;

    private:
        std::shared_ptr<rclcpp::Node> node_;
        rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr gimbal_scan_pub_;
    };

} // namespace rm_decision

#endif