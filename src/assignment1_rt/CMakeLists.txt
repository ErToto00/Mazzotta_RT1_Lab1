cmake_minimum_required(VERSION 3.8)
project(assignment1_rt)

# Default to C++14 or newer
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. Find ROS 2 dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "srv/SetDistanceThreshold.srv"
)

# 2. Build the C++ Node ui_node
add_executable(ui_node src/ui_node.cpp)
ament_target_dependencies(ui_node rclcpp geometry_msgs)

# 3. Install Rules
# Install the C++ executable
install(TARGETS ui_node
  DESTINATION lib/${PROJECT_NAME})

# Install the Python script distance_node
install(PROGRAMS
  scripts/distance_node.py
  DESTINATION lib/${PROJECT_NAME})
# Install the Python script turtle_spawn
install(PROGRAMS
  scripts/turtle_spawn.py
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}/
)

# 4. Finalize the package
ament_package()