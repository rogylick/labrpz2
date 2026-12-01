#include <algorithm>
#include <atomic>
#include <chrono>
#include <codecvt>
#include <cwctype>
#include <locale>
#include <memory>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp/qos_overriding_options.hpp"
#include "std_msgs/msg/string.hpp"
#include "lab2_interfaces/srv/reset_filter.hpp"

using namespace std::chrono_literals;

class DataFilterNode : public rclcpp::Node {
public:
  DataFilterNode() : Node("data_filter"), processed_count_(0) {
    this->declare_parameter<int>("reset_delay_ms", 0);

    rclcpp::QoS pub_qos(rclcpp::KeepLast(1));
    pub_qos.reliable();
    pub_qos.transient_local();

    rclcpp::PublisherOptions pub_options;
    pub_options.qos_overriding_options = rclcpp::QosOverridingOptions({
      rclcpp::QosPolicyKind::Depth,
      rclcpp::QosPolicyKind::Reliability,
      rclcpp::QosPolicyKind::Durability
    });

    pub_options.event_callbacks.matched_callback =
      [this](rclcpp::MatchedInfo & info) {
        if (info.current_count > 0 && !sub_) {
          sub_ = this->create_subscription<std_msgs::msg::String>(
            "/input_topic", rclcpp::QoS(10),
            std::bind(&DataFilterNode::on_message, this, std::placeholders::_1));
          RCLCPP_INFO(this->get_logger(), "Input subscription enabled: output has listeners.");
        } else if (info.current_count == 0 && sub_) {
          sub_.reset();
          RCLCPP_INFO(this->get_logger(), "Input subscription disabled: no output listeners.");
        }
      };

    pub_ = this->create_publisher<std_msgs::msg::String>(
      "/uppercase_topic", pub_qos, pub_options);

    srv_ = this->create_service<lab2_interfaces::srv::ResetFilter>(
      "/reset_filter",
      std::bind(&DataFilterNode::handle_reset, this, std::placeholders::_1, std::placeholders::_2));

srv_->configure_introspection(
      this->get_clock(),
      rclcpp::ServicesQoS(),
      RCL_SERVICE_INTROSPECTION_CONTENTS);


    RCLCPP_INFO(this->get_logger(), "Ready: input_topic -> /uppercase_topic. Waiting for output listeners.");
  }

private:
  static std::string to_upper_utf8(const std::string & input) {
    try {
      std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
      std::wstring wide = conv.from_bytes(input);
      std::locale loc("C.UTF-8");
      for (wchar_t & ch : wide) {
        ch = std::towupper(ch);
      }
      return conv.to_bytes(wide);
    } catch (...) {
      std::string out = input;
      std::transform(out.begin(), out.end(), out.begin(), ::toupper);
      return out;
    }
  }

  void on_message(const std_msgs::msg::String::SharedPtr msg) {
    std_msgs::msg::String out_msg;
    out_msg.data = to_upper_utf8(msg->data);
    pub_->publish(out_msg);
    processed_count_.fetch_add(1);
    RCLCPP_INFO(this->get_logger(), "Converted: '%s' -> '%s'",
                msg->data.c_str(), out_msg.data.c_str());
  }

  void handle_reset(
    const std::shared_ptr<lab2_interfaces::srv::ResetFilter::Request> /*request*/,
    std::shared_ptr<lab2_interfaces::srv::ResetFilter::Response> response) {
    int delay_ms = this->get_parameter("reset_delay_ms").as_int();
    if (delay_ms > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    uint64_t prev = processed_count_.exchange(0);
    response->success = true;
    response->previous_count = prev;
    response->message = "Processed message counter reset to zero";
    RCLCPP_INFO(this->get_logger(), "ResetFilter: previous_count=%lu, current_count=0", prev);
  }

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_;
  rclcpp::Service<lab2_interfaces::srv::ResetFilter>::SharedPtr srv_;
  std::atomic<uint64_t> processed_count_;
};

int main(int argc, char ** argv) {
  setlocale(LC_ALL, "C.UTF-8");
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<DataFilterNode>());
  rclcpp::shutdown();
  return 0;
}
