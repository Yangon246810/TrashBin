#include "rclcpp/rclcpp.hpp"
#include "classifier.hpp"
#include "classify/classify.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include "interface/msg/trash.hpp"
#include <cv_bridge/cv_bridge.h>

ClassifyNode::ClassifyNode() : Node("classify_node")
{
    this->declare_parameter<int>("raw_w", 1280);
    this->declare_parameter<int>("raw_h", 720);
    this->declare_parameter<std::string>("engine_save_path", "/path/to/engine.onnx");
    this->declare_parameter<std::string>("class_save_path", "/path/to/classes.txt");
    rawW = this->get_parameter("raw_w").as_int();
    rawH = this->get_parameter("raw_h").as_int();
    engineSavePath = this->get_parameter("engine_save_path").as_string();
    ClassSavePath = this->get_parameter("class_save_path").as_string();

    Classifier classifier(
        "images", "output0", rawW, rawH,
        engineSavePath, ClassSavePath);

    rgbdInitSubscriber = this->create_subscription<realsense2_camera_msgs::msg::RGBD>(
        "/camera/camera/color/image_raw", 10,
        [this](const realsense2_camera_msgs::msg::RGBD::SharedPtr msg)
        {
            if (initRGBImages.size() < 5)
            {
                initRGBImages.push_back(cv_bridge::toCvCopy(msg->rgb, "bgr8")->image);
                RCLCPP_INFO(this->get_logger(), "Init RGB background image");
            }
            if (initRGBImages.size() == 5)
            {
                // 计算前5张图像的平均值
                cv::Mat avg = cv::Mat::zeros(initRGBImages[0].size(), initRGBImages[0].type());
                for (const auto &img : initRGBImages)
                {
                    avg += img / initRGBImages.size();
                }
                RGBBackgroundImage = avg.clone();
            }

            if (initDepthImages.size() < 5)
            {
                initDepthImages.push_back(cv_bridge::toCvCopy(msg->depth, "32FC1")->image);
                RCLCPP_INFO(this->get_logger(), "Init Depth background image");
            }
            if (initDepthImages.size() == 5)
            {
                // 计算前5张图像的平均值
                cv::Mat avg = cv::Mat::zeros(initDepthImages[0].size(), initDepthImages[0].type());
                for (const auto &img : initDepthImages)
                {
                    avg += img / initDepthImages.size();
                }
                DepthBackgroundImage = avg.clone();
            }
        });
    RCLCPP_INFO(this->get_logger(), "Classify Node started");

    NNService = this->create_service<interface::srv::Classify_normal>(
        "nn_service",
        [this](const std::shared_ptr<interface::srv::Classify_normal::Request> request,
               std::shared_ptr<interface::srv::Classify_normal::Response> response)
        {
            auto raw_results = this->classifier.getAllResult(cv_bridge::toCvCopy(request->rgb));
            auto normal_results = this->classifier.getNormalResult(raw_results, nmsLimit, confLimit);
            for (auto raw_result : raw_results)
            {
                response->raw_results.push_back(interface::msg::Trash{raw_result.x, raw_result.y, raw_result.w, raw_result.h, raw_result.conf, raw_result.id});
            }
            for (auto normal_result : normal_results)
            {
                response->normal_results.push_back(interface::msg::Trash{normal_result.x, normal_result.y, normal_result.w, normal_result.h, normal_result.conf, normal_result.id});
            }
        });
    traditionalService = this->create_service<interface::srv::Classify_fixed>(
        "traditional_service",
        [this](const std::shared_ptr<interface::srv::Classify_fixed::Request> request,
               std::shared_ptr<interface::srv::Classify_fixed::Response> response)
        {
            auto rgb = cv_bridge::toCvCopy(request->rgb, "bgr8")->image;
            auto depth = cv_bridge::toCvCopy(request->depth, "32FC1")->image;

            cv::Mat rgb_diff, rgb_sum, rgb_mask;
            cv::absdiff(rgb, RGBBackgroundImage, rgb_diff);
            cv::Mat rgb_channels[3];
            cv::split(rgb_diff, rgb_channels);
            rgb_sum = rgb_channels[0] + rgb_channels[1] + rgb_channels[2];
            cv::threshold(rgb_sum, rgb_mask, 30, 1, cv::THRESH_BINARY);

            cv::Mat depth_diff, depth_mask;
            cv::absdiff(depth, DepthBackgroundImage, depth_diff);
            cv::threshold(depth_diff, depth_mask, 0.0002, 1, cv::THRESH_BINARY);

            cv::Mat depth_blur, rgb_blur, depth_morph, rgb_morph;
            cv::GaussianBlur(depth_mask, depth_blur, cv::Size(5, 5), 0);
            cv::GaussianBlur(rgb_mask, rgb_blur, cv::Size(5, 5), 0);
            cv::morphologyEx(depth_blur, depth_morph, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 2);
            cv::morphologyEx(rgb_blur, rgb_morph, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 2);

            cv::Mat combined_mask = depth_morph & rgb_morph;
            std::vector<std::vector<cv::Point>> contours;
            cv::findContours(combined_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            for (const auto &contour : contours)
            {
                double area = cv::contourArea(contour);
                if (area > 100)
                {
                    
                }
            }
        });
}