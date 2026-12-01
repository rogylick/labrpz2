#include <chrono>
#include <memory>
#include <thread>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "lab2_interfaces/action/process_array.hpp"

class ArrayProcessorServer : public rclcpp::Node {
public:
  using ProcessArray = lab2_interfaces::action::ProcessArray;
  using GoalHandle = rclcpp_action::ServerGoalHandle<ProcessArray>;

  ArrayProcessorServer() : Node("array_processor") {
    using namespace std::placeholders;

    action_server_ = rclcpp_action::create_server<ProcessArray>(
      this, "/process_array",
      std::bind(&ArrayProcessorServer::handle_goal, this, _1, _2),
      std::bind(&ArrayProcessorServer::handle_cancel, this, _1),
      std::bind(&ArrayProcessorServer::handle_accepted, this, _1));

    RCLCPP_INFO(this->get_logger(), "Action /process_array ready: square each array element");
  }

private:
  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID &, std::shared_ptr<const ProcessArray::Goal> goal) {
    if (goal->data.empty()) {
      return rclcpp_action::GoalResponse::REJECT;
    }
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
  }

  rclcpp_action::CancelResponse handle_cancel(const std::shared_ptr<GoalHandle>) {
    return rclcpp_action::CancelResponse::ACCEPT;
  }

  void handle_accepted(const std::shared_ptr<GoalHandle> goal_handle) {
    std::thread{std::bind(&ArrayProcessorServer::execute, this, goal_handle)}.detach();
  }

  void execute(const std::shared_ptr<GoalHandle> goal_handle) {
    const auto goal = goal_handle->get_goal();
    auto feedback = std::make_shared<ProcessArray::Feedback>();
    auto result = std::make_shared<ProcessArray::Result>();
    uint32_t total = static_cast<uint32_t>(goal->data.size());
    feedback->total_count = total;

    for (uint32_t i = 0; i < total; ++i) {
      if (goal_handle->is_canceling()) {
        result->processed_count = i;
        goal_handle->canceled(result);
        RCLCPP_WARN(this->get_logger(), "Action CANCELED at %u/%u", i, total);
        return;
      }

      if (goal->delay_ms > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(goal->delay_ms));
      }

      double val = goal->data[i];
      result->processed_data.push_back(val * val);
      feedback->processed_count = i + 1;
      feedback->progress = (static_cast<float>(i + 1) / static_cast<float>(total)) * 100.0f;
      goal_handle->publish_feedback(feedback);
      RCLCPP_INFO(this->get_logger(), "Progress: %u/%u (%.1f%%)",
                  i + 1, total, feedback->progress);
    }

    if (rclcpp::ok()) {
      result->processed_count = total;
      goal_handle->succeed(result);
      RCLCPP_INFO(this->get_logger(), "Action SUCCEEDED: %u elements", total);
    }
  }

  rclcpp_action::Server<ProcessArray>::SharedPtr action_server_;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ArrayProcessorServer>());
  rclcpp::shutdown();
  return 0;
}
