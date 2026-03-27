#include <rclcpp/rclcpp.hpp>
#include <livox_ros_driver2/msg/custom_msg.hpp>
#include <livox_ros_driver2/msg/custom_point.hpp>
#include <message_filters/subscriber.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <message_filters/synchronizer.h>
#include <Eigen/Dense>
#include <Eigen/Geometry>

class MergeCloudCustomNode : public rclcpp::Node
{
public:
    MergeCloudCustomNode() : Node("merge_cloud_custom_node")
    {
        // 声明参数
        this->declare_parameter<std::string>("cloud1_topic", "/livox/lidar_192_168_1_118");
        this->declare_parameter<std::string>("cloud2_topic", "/livox/lidar_192_168_1_110");
        this->declare_parameter<std::string>("output_topic", "/livox/lidar");
        this->declare_parameter<std::string>("frame_id", "lidar");

        // Cloud1 变换参数（欧拉角单位：弧度，平移单位：米）
        this->declare_parameter<double>("cloud1_roll", 0.0);
        this->declare_parameter<double>("cloud1_pitch", 1.57);
        this->declare_parameter<double>("cloud1_yaw", 3.14);
        this->declare_parameter<double>("cloud1_tx", -0.21);
        this->declare_parameter<double>("cloud1_ty", 0.0);
        this->declare_parameter<double>("cloud1_tz", -0.21);

        // Cloud2 变换参数（欧拉角单位：弧度，平移单位：米）
        this->declare_parameter<double>("cloud2_roll", 0.0);
        this->declare_parameter<double>("cloud2_pitch", 0.0);
        this->declare_parameter<double>("cloud2_yaw", 0.0);
        this->declare_parameter<double>("cloud2_tx", 0.0);
        this->declare_parameter<double>("cloud2_ty", 0.0);
        this->declare_parameter<double>("cloud2_tz", 0.0);

        // Cloud_world 变换参数（欧拉角单位：弧度，平移单位：米）-0.086 0.149 0.27 0 0.785 1.57
        this->declare_parameter<double>("cloud_world_roll", 0.0);
        this->declare_parameter<double>("cloud_world_pitch", 0.785);
        this->declare_parameter<double>("cloud_world_yaw", 1.57);
        this->declare_parameter<double>("cloud_world_tx", -0.086);
        this->declare_parameter<double>("cloud_world_ty", 0.149);
        this->declare_parameter<double>("cloud_world_tz", 0.27);

        // 获取参数
        std::string cloud1_topic = this->get_parameter("cloud1_topic").as_string();
        std::string cloud2_topic = this->get_parameter("cloud2_topic").as_string();
        std::string output_topic = this->get_parameter("output_topic").as_string();
        frame_id_ = this->get_parameter("frame_id").as_string();

        // 获取变换参数
        roll1_ = this->get_parameter("cloud1_roll").as_double();
        pitch1_ = this->get_parameter("cloud1_pitch").as_double();
        yaw1_ = this->get_parameter("cloud1_yaw").as_double();
        tx1_ = this->get_parameter("cloud1_tx").as_double();
        ty1_ = this->get_parameter("cloud1_ty").as_double();
        tz1_ = this->get_parameter("cloud1_tz").as_double();

        roll2_ = this->get_parameter("cloud2_roll").as_double();
        pitch2_ = this->get_parameter("cloud2_pitch").as_double();
        yaw2_ = this->get_parameter("cloud2_yaw").as_double();
        tx2_ = this->get_parameter("cloud2_tx").as_double();
        ty2_ = this->get_parameter("cloud2_ty").as_double();
        tz2_ = this->get_parameter("cloud2_tz").as_double();

        roll_world_ = this->get_parameter("cloud_world_roll").as_double();
        pitch_world_ = this->get_parameter("cloud_world_pitch").as_double();
        yaw_world_ = this->get_parameter("cloud_world_yaw").as_double();
        tx_world_ = this->get_parameter("cloud_world_tx").as_double();
        ty_world_ = this->get_parameter("cloud_world_ty").as_double();
        tz_world_ = this->get_parameter("cloud_world_tz").as_double();

        // 计算变换矩阵
        computeTransformMatrix(transform1_, roll1_, pitch1_, yaw1_, tx1_, ty1_, tz1_);
        computeTransformMatrix(transform2_, roll2_, pitch2_, yaw2_, tx2_, ty2_, tz2_);
        computeTransformMatrix(transform_world_, roll_world_, pitch_world_, yaw_world_, tx_world_, ty_world_, tz_world_);

        // 订阅两个 Livox CustomMsg 话题
        cloud1_sub_.subscribe(this, cloud1_topic);
        cloud2_sub_.subscribe(this, cloud2_topic);

        // 使用 ApproximateTime 同步器
        sync_ = std::make_shared<message_filters::Synchronizer<SyncPolicy>>(
            SyncPolicy(10), cloud1_sub_, cloud2_sub_);
        sync_->registerCallback(
            std::bind(&MergeCloudCustomNode::syncCallback, this,
                      std::placeholders::_1, std::placeholders::_2));

        // 发布合并后的 CustomMsg 点云
        merged_cloud_pub_ = this->create_publisher<livox_ros_driver2::msg::CustomMsg>(
            output_topic, 10);

        RCLCPP_INFO(this->get_logger(), "Merge Cloud Custom Node initialized");
        RCLCPP_INFO(this->get_logger(), "Subscribing to: %s and %s",
                    cloud1_topic.c_str(), cloud2_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "Publishing to: %s", output_topic.c_str());
    }

private:
    void syncCallback(
        const livox_ros_driver2::msg::CustomMsg::ConstSharedPtr &cloud1_msg,
        const livox_ros_driver2::msg::CustomMsg::ConstSharedPtr &cloud2_msg)
    {
        // 创建输出消息
        auto merged_msg = std::make_unique<livox_ros_driver2::msg::CustomMsg>();
        auto merged_msg_filtered = std::make_unique<livox_ros_driver2::msg::CustomMsg>();

        // 使用较早的时间戳作为基准时间
        uint64_t base_timebase = std::min(cloud1_msg->timebase, cloud2_msg->timebase);
        merged_msg->timebase = base_timebase;
        merged_msg->header.stamp = this->now();
        merged_msg->header.frame_id = frame_id_;
        merged_msg->lidar_id = 0; // 合并后使用统一的 lidar_id

        merged_msg_filtered->timebase = base_timebase;
        merged_msg_filtered->header.stamp = merged_msg->header.stamp;
        merged_msg_filtered->header.frame_id = frame_id_;
        merged_msg_filtered->lidar_id = 0; // 合并后使用统一的 lidar_id

        // 计算时间偏移量
        int64_t time_offset1 = static_cast<int64_t>(cloud1_msg->timebase - base_timebase);
        int64_t time_offset2 = static_cast<int64_t>(cloud2_msg->timebase - base_timebase);

        // 预留空间
        merged_msg->points.reserve(cloud1_msg->point_num + cloud2_msg->point_num);
        merged_msg_filtered->points.reserve(cloud1_msg->point_num + cloud2_msg->point_num);

        // 处理第一个点云
        for (const auto &point : cloud1_msg->points)
        {
            livox_ros_driver2::msg::CustomPoint transformed_point;
            transformPoint(point, transformed_point, transform1_);

            // 调整时间偏移
            transformed_point.offset_time = point.offset_time + time_offset1;

            merged_msg->points.push_back(transformed_point);
        }

        // 处理第二个点云
        for (const auto &point : cloud2_msg->points)
        {
            livox_ros_driver2::msg::CustomPoint transformed_point;
            transformPoint(point, transformed_point, transform2_);

            // 调整时间偏移
            transformed_point.offset_time = point.offset_time + time_offset2;

            merged_msg->points.push_back(transformed_point);
        }

        // //滤除圆柱
        // for (const auto &point : merged_msg->points)
        // {
        //     if(filter(point))
        //         continue;
        //     merged_msg_filtered->points.push_back(point);
            
        // }

        // // 设置点云总数
        // merged_msg_filtered->point_num = merged_msg_filtered->points.size();
        merged_msg->point_num = merged_msg->points.size();

        // 发布合并后的点云
        merged_cloud_pub_->publish(std::move(merged_msg));

        RCLCPP_DEBUG(this->get_logger(),
                     "Published merged cloud with %u points (cloud1: %u, cloud2: %u)",
                     merged_msg_filtered->point_num, cloud1_msg->point_num, cloud2_msg->point_num);
    }

    bool filter(const auto point)
    {
        livox_ros_driver2::msg::CustomPoint transformed_point;
        transformPoint(point, transformed_point, transform_world_);
        if((transformed_point.x * transformed_point.x + transformed_point.y * transformed_point.y < 0.35 * 0.35) && transformed_point.z > -0.5 && transformed_point.z < 0.8)
            return true;
        return false;
    }

    // 对单个点进行坐标变换
    void transformPoint(
        const livox_ros_driver2::msg::CustomPoint &point_in,
        livox_ros_driver2::msg::CustomPoint &point_out,
        const Eigen::Matrix4d &transform)
    {
        // 转换为齐次坐标
        Eigen::Vector4d point_in_vec(point_in.x, point_in.y, point_in.z, 1.0);

        // 应用变换
        Eigen::Vector4d point_out_vec = transform * point_in_vec;

        // 设置变换后的坐标
        point_out.x = static_cast<float>(point_out_vec(0));
        point_out.y = static_cast<float>(point_out_vec(1));
        point_out.z = static_cast<float>(point_out_vec(2));

        // 保持其他属性不变
        point_out.offset_time = point_in.offset_time;
        point_out.reflectivity = point_in.reflectivity;
        point_out.tag = point_in.tag;
        point_out.line = point_in.line;
    }

    // 计算变换矩阵（欧拉角 + 平移）
    void computeTransformMatrix(
        Eigen::Matrix4d &transform,
        double roll, double pitch, double yaw,
        double tx, double ty, double tz)
    {
        // 使用 ZYX 欧拉角顺序（yaw-pitch-roll）创建旋转矩阵
        Eigen::AngleAxisd rollAngle(roll, Eigen::Vector3d::UnitX());
        Eigen::AngleAxisd pitchAngle(pitch, Eigen::Vector3d::UnitY());
        Eigen::AngleAxisd yawAngle(yaw, Eigen::Vector3d::UnitZ());

        Eigen::Quaterniond q = yawAngle * pitchAngle * rollAngle;
        Eigen::Matrix3d rotationMatrix = q.toRotationMatrix();

        // 构建 4x4 变换矩阵
        transform = Eigen::Matrix4d::Identity();
        transform.block<3, 3>(0, 0) = rotationMatrix;
        transform(0, 3) = tx;
        transform(1, 3) = ty;
        transform(2, 3) = tz;
    }

    // 定义同步策略
    typedef message_filters::sync_policies::ApproximateTime<
        livox_ros_driver2::msg::CustomMsg, livox_ros_driver2::msg::CustomMsg>
        SyncPolicy;

    // 订阅器
    message_filters::Subscriber<livox_ros_driver2::msg::CustomMsg> cloud1_sub_;
    message_filters::Subscriber<livox_ros_driver2::msg::CustomMsg> cloud2_sub_;

    // 同步器
    std::shared_ptr<message_filters::Synchronizer<SyncPolicy>> sync_;

    // 发布器
    rclcpp::Publisher<livox_ros_driver2::msg::CustomMsg>::SharedPtr merged_cloud_pub_;

    // 变换矩阵
    Eigen::Matrix4d transform1_;
    Eigen::Matrix4d transform2_;
    Eigen::Matrix4d transform_world_;

    // 变换参数
    double roll1_, pitch1_, yaw1_, tx1_, ty1_, tz1_;
    double roll2_, pitch2_, yaw2_, tx2_, ty2_, tz2_;
    double roll_world_, pitch_world_, yaw_world_, tx_world_, ty_world_, tz_world_;

    // 坐标系名称
    std::string frame_id_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MergeCloudCustomNode>());
    rclcpp::shutdown();
    return 0;
}