#include "rclcpp/rclcpp.hpp"
#include <thread>
#include "std_msgs/msg/bool.hpp"
#include "interface/srv/display.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include <opencv2/opencv.hpp>

class DisplayNode : public rclcpp::Node
{
public:
    DisplayNode();
    void display();

private:
    rclcpp::Subscription<realsense2_camera_msgs::msg::RGBD>::SharedPtr cameraSubscriber;
    rclcpp::Subscription<interface::srv::Display::Request>::SharedPtr trashListSubscriber;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr isRunSubscriber;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr isFullSubscriber;
    rclcpp::Service<interface::srv::Display>::SharedPtr trashListService;
    std::vector<interface::srv::Display::Request> trashList;

    bool isStandby = true;
    bool isFull = false;
    std::string videoPath;
    cv::Mat bgr = cv::Mat(1280, 720, CV_8UC3, cv::Scalar(0, 0, 0));
};