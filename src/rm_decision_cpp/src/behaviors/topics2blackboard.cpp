#include "rm_decision_cpp/behaviors/topics2blackboard.hpp"

namespace rm_decision
{
    Topics2Blackboard::Topics2Blackboard(const std::string &name, const BT::NodeConfig &config,
                                         std::shared_ptr<rclcpp::Node> node)
        : BT::SyncActionNode(name, config), node_(node)
    {
        // 1. 订阅裁判系统数据 (Topic名称建议在参数服务器配置)
        game_status_sub_ = node_->create_subscription<rm_interfaces::msg::GameStatus>(
            "referee/game_status", 10, std::bind(&Topics2Blackboard::game_status_cb, this, std::placeholders::_1));

        robot_status_sub_ = node_->create_subscription<rm_interfaces::msg::RobotStatus>(
            "referee/robot_status", 10, std::bind(&Topics2Blackboard::robot_status_cb, this, std::placeholders::_1));

        hurt_data_sub_ = node_->create_subscription<rm_interfaces::msg::HurtData>(
            "referee/hurt_data", 10, std::bind(&Topics2Blackboard::hurt_data_cb, this, std::placeholders::_1));

        projectile_sub_ = node_->create_subscription<rm_interfaces::msg::ProjectileAllowance>(
            "referee/projectile_allowance", 10, std::bind(&Topics2Blackboard::projectile_cb, this, std::placeholders::_1));

        event_data_sub_ = node_->create_subscription<rm_interfaces::msg::EventData>(
            "referee/event_data", 10, std::bind(&Topics2Blackboard::event_data_cb, this, std::placeholders::_1));

        // 2. 订阅外部感知/底盘反馈
        autoaim_sub_ = node_->create_subscription<auto_aim_interfaces::msg::Status>(
            "/auto_aim/status", rclcpp::SensorDataQoS(),
            [this](const auto_aim_interfaces::msg::Status::SharedPtr msg)
            {
                setOutput("autoaim_is_locked", msg->is_locked);
            });

        // 订阅slam_toolbox发布的/pose话题（PoseWithCovarianceStamped）
        self_pose_sub_ = node_->create_subscription<geometry_msgs::msg::PoseWithCovarianceStamped>(
            "/pose", 10, [this](const geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg)
            { 
                // 转换为PoseStamped输出到黑板
                geometry_msgs::msg::PoseStamped pose_stamped;
                pose_stamped.header = msg->header;
                pose_stamped.pose = msg->pose.pose;  // 提取内层pose
                setOutput("self_pose", pose_stamped); 
            });

        // 3. 初始发布者
        auto_aim_info_pub_ = node_->create_publisher<rm_interfaces::msg::AutoAimInfo>("auto_aim/info", 10);

        // 4. 初始化所有黑板变量的默认值（避免行为树启动时使用未初始化的变量）
        setOutput("robot_id", 0);
        setOutput("is_red_team", false);
        setOutput("current_HP", static_cast<uint16_t>(400));
        setOutput("maximum_HP", static_cast<uint16_t>(400));
        setOutput("armor_id", 0);
        setOutput("HP_deduction_reason", 0);
        setOutput("last_hurt_timestamp", 0.0);
        setOutput("projectile_allowance_17mm", static_cast<uint16_t>(0));
        setOutput("remaining_gold_coin", static_cast<uint16_t>(0));
        setOutput("game_progress", 0); // 0=未开始
        setOutput("stage_remain_time", static_cast<uint16_t>(0));
        setOutput("center_gain_point_status", 0);
        setOutput("supply_zone_occupation", false);
        setOutput("autoaim_is_locked", false);
        setOutput("chassis_spin_state", false);
    }

    BT::PortsList Topics2Blackboard::providedPorts()
    {
        return {
            BT::OutputPort<int>("robot_id"),
            BT::OutputPort<bool>("is_red_team"),
            BT::OutputPort<std::uint16_t>("current_HP"),
            BT::OutputPort<std::uint16_t>("maximum_HP"),
            BT::OutputPort<int>("armor_id"),
            BT::OutputPort<int>("HP_deduction_reason"),
            BT::OutputPort<double>("last_hurt_timestamp"),
            BT::OutputPort<std::uint16_t>("projectile_allowance_17mm"),
            BT::OutputPort<std::uint16_t>("remaining_gold_coin"),
            BT::OutputPort<int>("game_progress"),
            BT::OutputPort<std::uint16_t>("stage_remain_time"),
            BT::OutputPort<int>("center_gain_point_status"),
            BT::OutputPort<bool>("supply_zone_occupation"),
            BT::OutputPort<bool>("autoaim_is_locked"),
            BT::OutputPort<bool>("chassis_spin_state"),
            BT::OutputPort<geometry_msgs::msg::PoseStamped>("self_pose")};
    }

    // 0x0001
    void Topics2Blackboard::game_status_cb(const rm_interfaces::msg::GameStatus::SharedPtr msg)
    {
        setOutput("game_progress", static_cast<int>(msg->game_progress));
        setOutput("stage_remain_time", msg->stage_remain_time);
        current_game_progress_ = msg->game_progress;
        publishGameInfoToAutoAim(); // 每次游戏状态更新时发布综合信息给自瞄模块
    }

    // 0x0201 - 核心：机器人基本状态与阵营识别
    void Topics2Blackboard::robot_status_cb(const rm_interfaces::msg::RobotStatus::SharedPtr msg)
    {
        setOutput("robot_id", static_cast<int>(msg->robot_id));
        setOutput("current_HP", msg->current_hp); // 代码中建议小写接口对应协议的大写HP
        setOutput("maximum_HP", msg->max_hp);

        // 官方规则：1-99为红方，101-199为蓝方
        bool is_red = (msg->robot_id < 100);
        if (is_red != is_red_team_)
        {
            is_red_team_ = is_red;
            publishGameInfoToAutoAim(); // 阵营变化时也更新自瞄模块的相关信息
        }
        setOutput("is_red_team", is_red);
    }

    // 0x0206 - 受击逻辑
    void Topics2Blackboard::hurt_data_cb(const rm_interfaces::msg::HurtData::SharedPtr msg)
    {
        setOutput("armor_id", static_cast<int>(msg->armor_id));
        setOutput("HP_deduction_reason", static_cast<int>(msg->hurt_type));
        // 更新受击瞬间的ROS系统时间
        setOutput("last_hurt_timestamp", node_->now().seconds());
    }

    // 0x0208 - 资源管理
    void Topics2Blackboard::projectile_cb(const rm_interfaces::msg::ProjectileAllowance::SharedPtr msg)
    {
        setOutput("projectile_allowance_17mm", msg->projectile_allowance_17mm);
        setOutput("remaining_gold_coin", msg->remaining_gold_coin);
    }

    // 0x0101 - 场地交互与占点逻辑位运算
    void Topics2Blackboard::event_data_cb(const rm_interfaces::msg::EventData::SharedPtr msg)
    {
        // 1. 解析中心增益点 (Control Zone) - bit 23-24
        // 0:未占领, 1:己方占领, 2:对方占领, 3:双方占领
        setOutput("center_gain_point_status", static_cast<int>(msg->center_buff_occupation));

        // 2. 解析己方补给区占领状态 - bit 2
        setOutput("supply_zone_occupation", msg->supply_3_occupation);
    }

    void Topics2Blackboard::publishGameInfoToAutoAim()
    {
        // 这个函数可以在每次相关数据更新时调用，发布一个综合的AutoAimInfo消息
        rm_interfaces::msg::AutoAimInfo info;
        info.game_progress = current_game_progress_;
        info.is_red_team = is_red_team_;
        auto_aim_info_pub_->publish(info);
    }

    BT::NodeStatus Topics2Blackboard::tick()
    {
        // SyncActionNode 通常在 tick 周期内只需确保数据更新
        // 如果需要检查裁判系统是否在线，可以在此增加超时判断
        return BT::NodeStatus::SUCCESS;
    }

} // namespace rm_decision