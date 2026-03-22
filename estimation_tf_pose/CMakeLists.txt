cmake_minimum_required(VERSION 3.8)
project(estimation_tf_pose)

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)

# 声明消息
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/PoseMsg.msg"
  DEPENDENCIES std_msgs geometry_msgs
)

ament_package()
