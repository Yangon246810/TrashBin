#include "rclcpp/rclcpp.hpp"
#include <thread>
#include "std_srvs/srv/set_bool.hpp"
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
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr isStandbyService;
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr isFullService;
    rclcpp::Service<interface::srv::Display>::SharedPtr trashListService;
    std::vector<interface::srv::Display::Request> trashList;

    std::thread process;
    bool isStandby = true;
    bool isFull = false;
    std::string videoPath;
    cv::Mat rgb;
};