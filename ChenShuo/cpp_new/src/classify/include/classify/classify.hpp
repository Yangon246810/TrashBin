#include "interface/srv/classify_fixed.hpp"
#include "interface/srv/classify_normal.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include <opencv2/opencv.hpp>

class ClassifyNode : public rclcpp::Node
{
public:
    ClassifyNode();

private:
    rclcpp::Service<interface::srv::ClassifyNormal>::SharedPtr NNService;
    rclcpp::Service<interface::srv::ClassifyFixed>::SharedPtr traditionalService;
    rclcpp::Subscription<realsense2_camera_msgs::msg::RGBD>::SharedPtr rgbdInitSubscriber;
    rclcpp::CallbackGroup::SharedPtr callbackGroup;
    int rawW;
    int rawH;
    float confLimit;
    float nmsLimit;
    unsigned int init_num;
    int rgb_threshold;
    float depth_threshold;
    int rgb_blur_size;
    int rgb_morphologyEx_size;
    int depth_blur_size;
    int depth_morphologyEx_size;
    int rgb_min_area = 100;
    int depth_min_area = 100;
    int mix_min_area = 100;
    std::string engineSavePath;
    std::string ClassSavePath;
    std::vector<cv::Mat> initRGBImages;
    std::vector<cv::Mat> initDepthImages;
    cv::Mat RGBBackgroundImage = cv::Mat::zeros(rawH, rawW, CV_8UC3);      // RGB8
    cv::Mat DepthBackgroundImage = cv::Mat::zeros(rawH, rawW, CV_32FC1);   // 32FC1
};