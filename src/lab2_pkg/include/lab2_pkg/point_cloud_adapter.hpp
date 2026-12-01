#ifndef LAB2_PKG__POINT_CLOUD_ADAPTER_HPP_
#define LAB2_PKG__POINT_CLOUD_ADAPTER_HPP_

#include <atomic>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl_conversions/pcl_conversions.h>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp/type_adapter.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

namespace lab2_adapter_stats {
inline std::atomic<uint64_t> to_ros_calls{0};
inline std::atomic<uint64_t> from_ros_calls{0};
}

template<>
struct rclcpp::TypeAdapter<pcl::PointCloud<pcl::PointXYZ>, sensor_msgs::msg::PointCloud2> {
  using is_specialized = std::true_type;
  using custom_type = pcl::PointCloud<pcl::PointXYZ>;
  using ros_message_type = sensor_msgs::msg::PointCloud2;

  static void convert_to_ros_message(const custom_type & source, ros_message_type & destination) {
    uint64_t n = lab2_adapter_stats::to_ros_calls.fetch_add(1) + 1;
    pcl::toROSMsg(source, destination);
    RCLCPP_INFO(rclcpp::get_logger("point_cloud_adapter"),
                "ADAPTER to_ros=%lu from_ros=%lu", n, lab2_adapter_stats::from_ros_calls.load());
  }

  static void convert_to_custom(const ros_message_type & source, custom_type & destination) {
    uint64_t n = lab2_adapter_stats::from_ros_calls.fetch_add(1) + 1;
    pcl::fromROSMsg(source, destination);
    RCLCPP_INFO(rclcpp::get_logger("point_cloud_adapter"),
                "ADAPTER to_ros=%lu from_ros=%lu", lab2_adapter_stats::to_ros_calls.load(), n);
  }
};

#endif
