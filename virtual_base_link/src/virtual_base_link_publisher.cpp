#include "rclcpp/rclcpp.hpp"
#include "tf2_ros/buffer.h"
#include "tf2_ros/transform_listener.h"
#include "tf2_ros/transform_broadcaster.h"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2/LinearMath/Matrix3x3.h"
#include "geometry_msgs/msg/transform_stamped.hpp"

/**
 * @brief Virtual Base Link Publisher
 *
 * This node publishes a virtual base link frame that does not rotate with the turret/platform.
 * The virtual_base_link maintains the same x, y, z position as base_link but keeps a fixed yaw.
 * This allows Nav2 to generate navigation commands in a fixed reference frame while the actual
 * base_link rotates due to turret/platform rotation.
 *
 * The decoupling between navigation (virtual_base_link) and actual rotation (base_link)
 * prevents spiral/curved trajectories when the platform rotates during navigation.
 */
class VirtualBaseLinkPublisher : public rclcpp::Node
{
public:
    VirtualBaseLinkPublisher() : Node("virtual_base_link_publisher")
    {
        // Create TF listener and broadcaster
        tf_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
        tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_, this, false);
        tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(this);

        // Parameters
        this->declare_parameter<std::string>("parent_frame", "odom");
        this->declare_parameter<std::string>("child_frame", "virtual_base_link");
        this->declare_parameter<std::string>("base_link_frame", "base_link");
        this->declare_parameter<double>("publish_rate", 50.0);
        this->declare_parameter<bool>("preserve_roll_pitch", false);

        parent_frame_ = this->get_parameter("parent_frame").as_string();
        child_frame_ = this->get_parameter("child_frame").as_string();
        base_link_frame_ = this->get_parameter("base_link_frame").as_string();
        double publish_rate = this->get_parameter("publish_rate").as_double();
        preserve_roll_pitch_ = this->get_parameter("preserve_roll_pitch").as_bool();

        // Create timer for publishing TF
        auto period = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::duration<double>(1.0 / publish_rate));
        timer_ = this->create_wall_timer(
            period, std::bind(&VirtualBaseLinkPublisher::publishVirtualBaseLink, this));

        RCLCPP_INFO(this->get_logger(), "=== Virtual Base Link Publisher ===");
        RCLCPP_INFO(this->get_logger(), "Parent frame: %s", parent_frame_.c_str());
        RCLCPP_INFO(this->get_logger(), "Child frame (virtual): %s", child_frame_.c_str());
        RCLCPP_INFO(this->get_logger(), "Tracking from: %s", base_link_frame_.c_str());
        RCLCPP_INFO(this->get_logger(), "Publish rate: %.1f Hz", publish_rate);
        RCLCPP_INFO(this->get_logger(), "Preserve roll/pitch: %s",
                    preserve_roll_pitch_ ? "yes" : "no (yaw only)");
        RCLCPP_INFO(this->get_logger(), "=====================================");
    }

private:
    void publishVirtualBaseLink()
    {
        try
        {
            // Get the transform from parent_frame to base_link_frame
            geometry_msgs::msg::TransformStamped transform =
                tf_buffer_->lookupTransform(parent_frame_, base_link_frame_,
                                            tf2::TimePointZero);

            // Extract position
            double x = transform.transform.translation.x;
            double y = transform.transform.translation.y;
            double z = transform.transform.translation.z;

            // Extract orientation
            tf2::Quaternion q(
                transform.transform.rotation.x,
                transform.transform.rotation.y,
                transform.transform.rotation.z,
                transform.transform.rotation.w);

            tf2::Matrix3x3 m(q);
            double roll, pitch, yaw;
            m.getRPY(roll, pitch, yaw);

            // Apply fixed -90 degree yaw offset
            const double yaw_offset = -M_PI / 2.0;  // -90 degrees in radians

            // Create new quaternion based on preserve_roll_pitch setting
            tf2::Quaternion q_virtual;
            if (preserve_roll_pitch_)
            {
                // Keep roll and pitch, apply yaw offset
                q_virtual.setRPY(roll, pitch, yaw_offset);
            }
            else
            {
                // Only preserve position, use identity rotation with yaw offset
                q_virtual.setRPY(0.0, 0.0, yaw_offset);
            }

            // Create and publish the virtual base link transform
            geometry_msgs::msg::TransformStamped virtual_transform;
            virtual_transform.header.stamp = this->now();
            virtual_transform.header.frame_id = parent_frame_;
            virtual_transform.child_frame_id = child_frame_;

            virtual_transform.transform.translation.x = x;
            virtual_transform.transform.translation.y = y;
            virtual_transform.transform.translation.z = z;

            virtual_transform.transform.rotation.x = q_virtual.getX();
            virtual_transform.transform.rotation.y = q_virtual.getY();
            virtual_transform.transform.rotation.z = q_virtual.getZ();
            virtual_transform.transform.rotation.w = q_virtual.getW();

            tf_broadcaster_->sendTransform(virtual_transform);
        }
        catch (const tf2::TransformException &ex)
        {
            RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(),
                                 5000, // Throttle to once every 5 seconds
                                 "Transform error: %s", ex.what());
        }
    }

    std::shared_ptr<tf2_ros::Buffer> tf_buffer_;
    std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
    std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::string parent_frame_;
    std::string child_frame_;
    std::string base_link_frame_;
    bool preserve_roll_pitch_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VirtualBaseLinkPublisher>());
    rclcpp::shutdown();
    return 0;
}
