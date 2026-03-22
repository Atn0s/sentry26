cmake_minimum_required(VERSION 3.8)
project(implemention)

# 编译选项
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 依赖
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(livox_ros_driver2 REQUIRED)
find_package(message_filters REQUIRED)
find_package(Eigen3 REQUIRED)

# 可执行文件
add_executable(implemention
  src/implemention.cpp
)

# 头文件
target_include_directories(implemention PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${EIGEN3_INCLUDE_DIR}
)

# 依赖链接
ament_target_dependencies(
  implemention
  rclcpp
  livox_ros_driver2
  message_filters
)

# 安装
install(TARGETS
  implemention
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
