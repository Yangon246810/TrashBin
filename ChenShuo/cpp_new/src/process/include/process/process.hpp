#include "interface/srv/classify_fixed.hpp"
#include "interface/srv/classify_normal.hpp"

class ProcessNode : public rclcpp::Node
{
public:
    ProcessNode();
    void process();

private:
    rclcpp::Client<interface::srv::Classify_normal>::SharedPtr NNClient;
    rclcpp::Client<interface::srv::Classify_fixed>::SharedPtr traditionalClient;
    rclcpp::Subscription<realsense2_camera_msgs::msg::RGBD>::SharedPtr rgbdSubscriber;
    std::thread process_thread;
    sensor_msgs::msg::Image::SharedPtr received_rgb;
    sensor_msgs::msg::Image::SharedPtr received_depth;
    std::mutex rgb_mutex;
    std::mutex depth_mutex;
};
