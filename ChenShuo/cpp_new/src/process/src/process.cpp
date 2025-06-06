#include "rclcpp/rclcpp.hpp"
#include "classifier.hpp"
#include "process/process.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include "interface/msg/trash.hpp"
#include <cv_bridge/cv_bridge.h>

ProcessNode::ProcessNode() : Node("process_node")
{
    std::lock_guard<std::mutex> rgbd_lock(rgbd_mutex, std::defer_lock);
    traditionalClient = this->create_client<interface::srv::classify_fixed>("traditional_service");
    NNClient = this->create_client<interface::srv::classify_normal>("nn_service");
    rgbdSubscriber = this->create_subscription<realsense2_camera_msgs::msg::RGBD>(
        "rgbd", 10, [this](const realsense2_camera_msgs::msg::RGBD::SharedPtr msg)
        {
            rgbd_lock.lock();
            received_rgb = msg->rgb;
            received_depth = msg->depth;
            rgbd_lock.unlock(); });
}

ProcessNode::process()
{
    int batch = 0;
    while (true)
    {
        auto request1 = std::make_shared<interface::srv::Classify_normal::Request>();
        auto request2 = std::make_shared<interface::srv::Classify_fixed::Request>();
        rgbd.lock();
        while (!received_rgb || !received_depth)
        {
            rgbd.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        request1->rgb = *received_rgb;
        request2->rgb = *received_rgb;
        request2->depth = *received_depth;
        rgbd.unlock();

        auto future1 = NNClient->async_send_request(request1);
        auto future2 = traditionalClient->async_send_request(request2);

        if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future1) == rclcpp::FutureReturnCode::SUCCESS &&
            rclcpp::spin_until_future_complete(this->get_node_base_interface(), future2) == rclcpp::FutureReturnCode::SUCCESS)
        {
            auto result1 = future1.get();
            auto result2 = future2.get();

        }

        batch++;
    }
}