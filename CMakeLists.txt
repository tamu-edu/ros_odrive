cmake_minimum_required(VERSION 3.8)
project(odrive_can)

include(CTest)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/ControlMessage.msg"
  "msg/ControllerStatus.msg"
  "msg/ODriveStatus.msg"
  "msg/ODriveStatusAdvanced.msg"
  "msg/ControlVelocityGains.msg"
  "msg/ControlPositionGain.msg"
  "msg/ControlTrajVelLim.msg"
  "msg/ControlTrajAccelLims.msg"
  "msg/RebootMessage.msg"
  "srv/AxisState.srv" 
  "srv/Estop.srv" 
  "srv/ClearErrors.srv" 
  "srv/ValueAccess.srv"

  
)
ament_export_dependencies(rosidl_default_runtime)

include_directories(include)

add_executable(odrive_can_node 
  src/epoll_event_loop.cpp
  src/socket_can.cpp
  src/odrive_can_node.cpp
  src/main.cpp
  include/odrive_can_node.hpp)

ament_target_dependencies(odrive_can_node
  rclcpp
)

target_compile_features(odrive_can_node PRIVATE cxx_std_20)

if(BUILD_TESTING)
  add_executable(value_access_protocol_test test/value_access_protocol_test.cpp)
  target_include_directories(value_access_protocol_test PRIVATE include)
  target_compile_features(value_access_protocol_test PRIVATE cxx_std_20)
  add_test(NAME value_access_protocol_test COMMAND value_access_protocol_test)
endif()

install(
  TARGETS odrive_can_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME} rosidl_typesupport_cpp)

target_link_libraries(odrive_can_node "${cpp_typesupport_target}")

ament_package()
