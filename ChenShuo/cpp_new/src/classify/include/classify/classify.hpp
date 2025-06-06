#include "interface/srv/classify_fixed.hpp"
#include "interface/srv/classify_normal.hpp"


class ClassifyNode : public rclcpp::Node
{
public:
    ClassifyNode();

private:
    rclcpp::Service<interface::srv::Classify_normal>::SharedPtr NNService;
    rclcpp::Service<interface::srv::Classify_fixed>::SharedPtr traditionalService;
    rclcpp::Subscription<realsense2_camera_msgs::msg::RGBD>::SharedPtr rgbdInitSubscriber;
    rclcpp::CallbackGroup::SharedPtr callbackGroup;
    int rawW;
    int rawH;
    float confLimit;
    float nmsLimit;
    std::string engineSavePath;
    std::string ClassSavePath;
    std::vector<cv::Mat> initRGBImages;
    std::vector<cv::Mat> initDepthImages;
    cv::Mat RGBBackgroundImage;
    cv::Mat DepthBackgroundImage;
};