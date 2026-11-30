cmake_minimum_required(VERSION 3.8)
project(slam_demo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)

# Create executable
add_executable(sensor_prep
  src/main.cpp
  src/sensor_prep.cpp
)

# Include directories
target_include_directories(sensor_prep PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# Link the ROS 2 dependencies through their exported CMake targets.
# ament_target_dependencies() was deprecated in Kilted and removed in
# Lyrical; target_link_libraries() with the exported targets works in both
# distributions the examples are tested with, Jazzy and Lyrical.
target_link_libraries(sensor_prep PUBLIC
  rclcpp::rclcpp
  ${nav_msgs_TARGETS}
  ${sensor_msgs_TARGETS}
)

# Install targets
install(TARGETS sensor_prep
  DESTINATION lib/${PROJECT_NAME}
)

# Install headers
install(DIRECTORY include/
  DESTINATION include/
)

# The launch file, the filter configuration and the StrataSLAM profiles
install(DIRECTORY launch config profiles
  DESTINATION share/${PROJECT_NAME}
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
