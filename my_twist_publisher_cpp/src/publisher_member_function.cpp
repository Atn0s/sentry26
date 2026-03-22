#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <stdlib.h>
#include <time.h>
#include <random>
#include <iostream>


class MinimalPublisher : public rclcpp::Node
{
public:
    MinimalPublisher()
    : Node("minimal_publisher")
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);
        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(20),
            std::bind(&MinimalPublisher::timer_callback, this));
    }

private:
    void timer_callback()
    {
        std::random_device rd;  // 真随机数生成器
        std::mt19937 gen(rd()); // Mersenne Twister 引擎
        std::uniform_int_distribution<> dis(0.0, 5.0);  // 生成 0 到 99 之间的整数
        auto message = geometry_msgs::msg::Twist();
        message.linear.x = 0.5; // 设置线速度
        message.linear.y = 0.0; // 设置线速度
        message.linear.z = 0.0; // 设置线速度
        message.angular.z = 0.0; // 设置角速度
        RCLCPP_INFO(this->get_logger(), "x: %.2f, y: %.2f, z: %.2f, az: %.2f", message.linear.x, message.linear.y, message.linear.z, message.angular.z);
        publisher_->publish(message);
    }
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MinimalPublisher>());
    rclcpp::shutdown();
    return 0;
}