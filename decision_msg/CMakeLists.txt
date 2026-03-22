cmake_minimum_required(VERSION 3.8)
project(decision_msg)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_msgs REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/FireCmdL.msg"
  "msg/FireCmdR.msg"
  "msg/EnemyColor.msg"
  "msg/EnemyInfo.msg"
  "msg/EnemyInfoLeft.msg"
  "msg/EnemyInfoRight.msg"
  "msg/BestTaskIndex.msg"
  "msg/AllowedAmmo.msg"
  "msg/AllPosition.msg"
  "msg/AllRobotHealth.msg"
  "msg/AmmoPurchase.msg"
  "msg/BuffPositionDetection.msg"
  "msg/CommandData.msg"
  "msg/GimbalState.msg"
  "msg/GimbalRotation.msg"
  "msg/OmnDetectionResult.msg"
  "msg/OmnDetection.msg"
  "msg/RaceState.msg"
  "msg/RemoteRecovery.msg"
  "msg/RobotBuff.msg"
  "msg/RobotCapability.msg"
  "msg/RobotData.msg"
  "msg/RobotPosition.msg"
  "msg/TradeData.msg"
  "msg/SentryCmd.msg"
  DEPENDENCIES std_msgs geometry_msgs
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
