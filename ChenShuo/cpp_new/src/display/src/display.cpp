#include "display/display.hpp"

DisplayNode::DisplayNode() : Node("display_node")
{
    RCLCPP_INFO(this->get_logger(), "Display Node started");

    isStandbyService = this->create_service<std_srvs::srv::SetBool>(
        "set_display_standby",
        [this](const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
               std::shared_ptr<std_srvs::srv::SetBool::Response> response)
        {
            isStandby = request->data;
            RCLCPP_INFO(this->get_logger(), "Set is_standby: %s", isStandby ? "true" : "false");
            response->success = true;
            response->message = "Standby state updated";
        });

    isFullService = this->create_service<std_srvs::srv::SetBool>(
        "set_display_full",
        [this](const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
               std::shared_ptr<std_srvs::srv::SetBool::Response> response)
        {
            isFull = request->data;
            RCLCPP_INFO(this->get_logger(), "Set is_full: %s", isFull ? "true" : "false");
            response->success = true;
            response->message = "Full state updated";
        });

    trashListService = this->create_service<interface::srv::Display>(
        "update_trash_list",
        [this](const std::shared_ptr<interface::srv::Display::Request> request,
               std::shared_ptr<interface::srv::Display::Response> response)
        {
            trashList.push_back(*request);
            RCLCPP_INFO(this->get_logger(), "Trash list updated via service");
            response->success = true;
        }
    );
}