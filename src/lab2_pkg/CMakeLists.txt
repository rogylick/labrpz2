cmake_minimum_required(VERSION 3.16)
project(lab2_pkg)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(PCL REQUIRED COMPONENTS common)
find_package(lab2_interfaces REQUIRED)

include_directories(include ${PCL_INCLUDE_DIRS})

add_executable(data_filter src/data_filter.cpp)
ament_target_dependencies(data_filter rclcpp std_msgs lab2_interfaces)

add_executable(reset_filter_client src/reset_filter_client.cpp)
ament_target_dependencies(reset_filter_client rclcpp lab2_interfaces)

add_executable(array_processor src/array_processor.cpp)
ament_target_dependencies(array_processor rclcpp rclcpp_action lab2_interfaces)

add_library(point_cloud_components SHARED src/point_cloud_components.cpp)
ament_target_dependencies(point_cloud_components rclcpp rclcpp_components sensor_msgs pcl_conversions)
target_link_libraries(point_cloud_components ${PCL_LIBRARIES})
rclcpp_components_register_nodes(point_cloud_components
  "lab2_namespace::CloudPublisher"
  "lab2_namespace::CloudSubscriber"
)

install(TARGETS data_filter reset_filter_client array_processor
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS point_cloud_components
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin
)

install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

ament_package()
