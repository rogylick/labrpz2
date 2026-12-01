#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "lab2_interfaces/srv/reset_filter.hpp"

using namespace std::chrono_literals;

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("reset_filter_client");

  node->declare_parameter<int>("timeout_ms", 1000);
  int timeout_ms = node->get_parameter("timeout_ms").as_int();

  auto client = node->create_client<lab2_interfaces::srv::ResetFilter>("/reset_filter");

  if (!client->wait_for_service(2s)) {
    RCLCPP_ERROR(node->get_logger(), "Service /reset_filter not available");
    rclcpp::shutdown();
    return 1;
  }

  auto request = std::make_shared<lab2_interfaces::srv::ResetFilter::Request>();
  auto future_and_id = client->async_send_request(request);

  auto status = rclcpp::spin_until_future_complete(
    node, future_and_id.future, std::chrono::milliseconds(timeout_ms));

  if (status == rclcpp::FutureReturnCode::SUCCESS) {
    auto resp = future_and_id.future.get();
    RCLCPP_INFO(node->get_logger(), "success=%s previous_count=%lu message=%s",
                resp->success ? "true" : "false", resp->previous_count, resp->message.c_str());
    rclcpp::shutdown();
    return 0;
  } else if (status == rclcpp::FutureReturnCode::TIMEOUT) {
    client->remove_pending_request(future_and_id.request_id);
    RCLCPP_ERROR(node->get_logger(), "Response timeout after %d ms; pending request removed", timeout_ms);
    rclcpp::shutdown();
    return 3;
  }

  rclcpp::shutdown();
  return 2;
}
