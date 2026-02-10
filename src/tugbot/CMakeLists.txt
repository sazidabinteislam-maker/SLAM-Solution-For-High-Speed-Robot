cmake_minimum_required(VERSION 3.8)
project(tugbot)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(message_filters REQUIRED)
find_package(cv_bridge REQUIRED)
# uncomment the following section in order to fill in
# further dependencies manually.
# find_package(<dependency> REQUIRED)


install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}/
)

install(DIRECTORY config world
  DESTINATION share/${PROJECT_NAME}/
)

install(DIRECTORY map
  DESTINATION share/${PROJECT_NAME}/
)

install(PROGRAMS
  scripts/set_initial_pose.py
  DESTINATION lib/${PROJECT_NAME}
)

#odom to tf node add
add_executable(odom_to_tf src/odom_to_tf.cpp)
add_executable(sync_camera src/sync_camera_topics.cpp)

ament_target_dependencies(sync_camera
  rclcpp
  sensor_msgs
  message_filters
  cv_bridge
)

ament_target_dependencies(odom_to_tf
  rclcpp
  nav_msgs
  tf2_ros
  tf2_geometry_msgs
  geometry_msgs
)

# Install executable
install(TARGETS
  odom_to_tf
  DESTINATION lib/${PROJECT_NAME}
)


install(TARGETS
  sync_camera
  DESTINATION lib/${PROJECT_NAME}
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
