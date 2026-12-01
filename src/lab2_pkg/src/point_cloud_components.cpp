#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_components/register_node_macro.hpp"
#include "lab2_pkg/point_cloud_adapter.hpp"

using namespace std::chrono_literals;

namespace lab2_namespace {

class CloudPublisher : public rclcpp::Node {
public:
  using AdaptedType = rclcpp::TypeAdapter<pcl::PointCloud<pcl::PointXYZ>, sensor_msgs::msg::PointCloud2>;

  explicit CloudPublisher(const rclcpp::NodeOptions & options)
  : Node("cloud_publisher", options), seq_(0) {
    pub_ = this->create_publisher<AdaptedType>("/point_cloud", 10);
    timer_ = this->create_wall_timer(500ms, std::bind(&CloudPublisher::on_timer, this));
    RCLCPP_INFO(this->get_logger(), "Cloud publisher ready; intra_process=%s",
                options.use_intra_process_comms() ? "true" : "false");
  }

private:
  void on_timer() {
    auto cloud = std::make_unique<pcl::PointCloud<pcl::PointXYZ>>();
    cloud->width = 1000;
    cloud->height = 1;
    cloud->is_dense = true;
    cloud->points.resize(1000);

    for (size_t i = 0; i < 1000; ++i) {
      cloud->points[i].x = static_cast<float>(i) * 0.01f;
      cloud->points[i].y = static_cast<float>(seq_);
      cloud->points[i].z = 1.0f;
    }
    cloud->header.seq = ++seq_;

    RCLCPP_INFO(this->get_logger(), "CLOUD_PUB seq=%u points=%zu object=%p data=%p to_ros=%lu from_ros=%lu",
                seq_, cloud->points.size(), static_cast<void*>(cloud.get()),
                static_cast<void*>(cloud->points.data()),
                lab2_adapter_stats::to_ros_calls.load(), lab2_adapter_stats::from_ros_calls.load());

    pub_->publish(std::move(cloud));
  }

  rclcpp::Publisher<AdaptedType>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  uint32_t seq_;
};

class CloudSubscriber : public rclcpp::Node {
public:
  using AdaptedType = rclcpp::TypeAdapter<pcl::PointCloud<pcl::PointXYZ>, sensor_msgs::msg::PointCloud2>;

  explicit CloudSubscriber(const rclcpp::NodeOptions & options)
  : Node("cloud_subscriber", options) {
    sub_ = this->create_subscription<AdaptedType>(
      "/point_cloud", 10,
      [this](std::unique_ptr<pcl::PointCloud<pcl::PointXYZ>> cloud) {
        bool valid = (cloud->points.size() == 1000);
        RCLCPP_INFO(this->get_logger(), "CLOUD_SUB seq=%u points=%zu object=%p data=%p valid=%s to_ros=%lu from_ros=%lu",
                    cloud->header.seq, cloud->points.size(), static_cast<void*>(cloud.get()),
                    static_cast<void*>(cloud->points.data()), valid ? "true" : "false",
                    lab2_adapter_stats::to_ros_calls.load(), lab2_adapter_stats::from_ros_calls.load());
      });
    RCLCPP_INFO(this->get_logger(), "Cloud subscriber ready; intra_process=%s",
                options.use_intra_process_comms() ? "true" : "false");
  }

private:
  rclcpp::Subscription<AdaptedType>::SharedPtr sub_;
};

}  // namespace lab2_namespace

RCLCPP_COMPONENTS_REGISTER_NODE(lab2_namespace::CloudPublisher)
RCLCPP_COMPONENTS_REGISTER_NODE(lab2_namespace::CloudSubscriber)
