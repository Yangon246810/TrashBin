#include "rclcpp/rclcpp.hpp"
#include "classifier.hpp"
#include "classify/classify.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include "interface/msg/trash.hpp"
#include <cv_bridge/cv_bridge.h>

ClassifyNode::ClassifyNode() : Node("classify_node", "trashbin/classify")
{
    this->declare_parameter<int>("init_num", 5);
    this->declare_parameter<int>("rgb_threshold", 50);
    this->declare_parameter<float>("depth_threshold", 0.0003);
    this->declare_parameter<int>("rgb_blur_size", 5);
    this->declare_parameter<int>("rgb_morphologyEx_size", 5);
    this->declare_parameter<int>("depth_blur_size", 5);
    this->declare_parameter<int>("depth_morphologyEx_size", 5);
    this->declare_parameter<int>("raw_w", 1280);
    this->declare_parameter<int>("raw_h", 720);
    this->declare_parameter<float>("conf_limit", 0.5);
    this->declare_parameter<float>("nms_limit", 0.3);
    this->declare_parameter<int>("rgb_min_area", 100);
    this->declare_parameter<int>("depth_min_area", 100);
    this->declare_parameter<int>("mix_min_area", 100);
    this->declare_parameter<std::string>("engine_save_path", "/path/to/engine.onnx");
    this->declare_parameter<std::string>("class_save_path", "/path/to/classes.txt");
    init_num = this->get_parameter("init_num").as_int();
    rgb_threshold = this->get_parameter("rgb_threshold").as_int();
    depth_threshold = this->get_parameter("depth_threshold").as_double();
    rgb_blur_size = this->get_parameter("rgb_blur_size").as_int();
    rgb_morphologyEx_size = this->get_parameter("rgb_morphologyEx_size").as_int();
    depth_blur_size = this->get_parameter("depth_blur_size").as_int();
    depth_morphologyEx_size = this->get_parameter("depth_morphologyEx_size").as_int();
    rgb_min_area = this->get_parameter("rgb_min_area").as_int();
    depth_min_area = this->get_parameter("depth_min_area").as_int();
    mix_min_area = this->get_parameter("mix_min_area").as_int();
    rawW = this->get_parameter("raw_w").as_int();
    rawH = this->get_parameter("raw_h").as_int();
    nmsLimit = this->get_parameter("nms_limit").as_double();
    confLimit = this->get_parameter("conf_limit").as_double();
    engineSavePath = this->get_parameter("engine_save_path").as_string();
    ClassSavePath = this->get_parameter("class_save_path").as_string();

    Classifier classifier(
        "images", "output0", rawW, rawH,
        engineSavePath, ClassSavePath);

    rgbdInitSubscriber = this->create_subscription<realsense2_camera_msgs::msg::RGBD>(
        "/camera/camera/color/image_rect_raw", 10,
        [this](const realsense2_camera_msgs::msg::RGBD::SharedPtr msg)
        {
            if (initRGBImages.size() < init_num)
            {
                initRGBImages.push_back(cv_bridge::toCvCopy(msg->rgb, "rgb8")->image);
                RCLCPP_INFO(this->get_logger(), "Init RGB background image");
            }
            if (initRGBImages.size() == init_num)
            {
                // 计算前5张图像的平均值
                cv::Mat avg = cv::Mat::zeros(initRGBImages[0].size(), initRGBImages[0].type());
                for (const auto &img : initRGBImages)
                {
                    avg += img;
                }
                RGBBackgroundImage = avg / init_num;
            }

            if (initDepthImages.size() < init_num)
            {
                initDepthImages.push_back(cv_bridge::toCvCopy(msg->depth, "32FC1")->image);
                RCLCPP_INFO(this->get_logger(), "Init Depth background image");
            }
            if (initDepthImages.size() == init_num)
            {
                // 计算前5张图像的平均值
                cv::Mat avg = cv::Mat::zeros(initDepthImages[0].size(), initDepthImages[0].type());
                for (const auto &img : initDepthImages)
                {
                    avg += img;
                }
                DepthBackgroundImage = avg / init_num;
            }
        });
    RCLCPP_INFO(this->get_logger(), "Classify Node started");
    callbackGroup = this->create_callback_group(rclcpp::CallbackGroupType::Reentrant);
    NNService = this->create_service<interface::srv::ClassifyNormal>(
        "nn_service",
        [this, &classifier](const std::shared_ptr<interface::srv::ClassifyNormal::Request> request,
                            std::shared_ptr<interface::srv::ClassifyNormal::Response> response)
        {
            auto rgb = cv_bridge::toCvCopy(request->rgb, "rgb8")->image;
            cv::Mat bgr;
            cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
            auto raw_results = classifier.getAllResults(bgr, nmsLimit, confLimit);
            auto normal_results = classifier.pickNormalResults(raw_results, nmsLimit, confLimit);
            for (auto raw_result : raw_results)
            {
                std::string type;
                switch (raw_result.id)
                {
                case 0:
                    type = "battery";
                    break;
                case 1:
                    type = "medicine";
                    break;
                case 2:
                    type = "plastic_bottle";
                    break;
                case 3:
                    type = "metal";
                    break;
                case 4:
                    type = "potato";
                    break;
                case 5:
                    type = "carrot";
                    break;
                case 6:
                    type = "daikon";
                    break;
                case 7:
                    type = "brick";
                    break;
                case 8:
                    type = "cobblestone";
                    break;
                case 9:
                    type = "cup";
                    break;
                case 10:
                    type = "ceramic";
                    break;
                case 11:
                    type = "drug_package";
                    break;
                case 12:
                    type = "carton";
                    break;
                case 13:
                    type = "timber";
                    break;
                case 14:
                    type = "glass";
                    break;
                case 15:
                    type = "plastic_bag";
                    break;
                case 16:
                    type = "tissue";
                    break;
                case 17:
                    type = "vegetable";
                    break;
                case 18:
                    type = "paperbark";
                    break;
                case 19:
                    type = "paper";
                    break;
                default:
                    type = "unknown";
                    break;
                }
                interface::msg::Trash trash;
                trash.x = raw_result.x;
                trash.y = raw_result.y;
                trash.w = raw_result.w;
                trash.h = raw_result.h;
                trash.conf = raw_result.conf;
                trash.type = type;
                trash.depth = 0;
                trash.direction = 0;
                trash.area = raw_result.w * raw_result.h;
                trash.min_diameter = std::min(raw_result.w, raw_result.h);
                response->raw_results.push_back(trash);
            }
            for (auto normal_result : normal_results)
            {
                std::string type;
                switch (normal_result.id)
                {
                case 0:
                    type = "battery";
                    break;
                case 1:
                    type = "medicine";
                    break;
                case 2:
                    type = "plastic_bottle";
                    break;
                case 3:
                    type = "metal";
                    break;
                case 4:
                    type = "potato";
                    break;
                case 5:
                    type = "carrot";
                    break;
                case 6:
                    type = "daikon";
                    break;
                case 7:
                    type = "brick";
                    break;
                case 8:
                    type = "cobblestone";
                    break;
                case 9:
                    type = "cup";
                    break;
                case 10:
                    type = "ceramic";
                    break;
                case 11:
                    type = "drug_package";
                    break;
                case 12:
                    type = "carton";
                    break;
                case 13:
                    type = "timber";
                    break;
                case 14:
                    type = "glass";
                    break;
                case 15:
                    type = "plastic_bag";
                    break;
                case 16:
                    type = "tissue";
                    break;
                case 17:
                    type = "vegetable";
                    break;
                case 18:
                    type = "paperbark";
                    break;
                case 19:
                    type = "paper";
                    break;
                default:
                    type = "unknown";
                    break;
                }
                interface::msg::Trash trash;
                trash.x = normal_result.x;
                trash.y = normal_result.y;
                trash.w = normal_result.w;
                trash.h = normal_result.h;
                trash.conf = normal_result.conf;
                trash.type = type;
                trash.depth = 0;
                trash.direction = 0;
                trash.area = normal_result.w * normal_result.h;
                trash.min_diameter = std::min(normal_result.w, normal_result.h);
                response->normal_results.push_back(trash);
            }
        },
        rmw_qos_profile_services_default,
        callbackGroup);
    traditionalService = this->create_service<interface::srv::ClassifyFixed>(
        "traditional_service",
        [this](const std::shared_ptr<interface::srv::ClassifyFixed::Request> request,
               std::shared_ptr<interface::srv::ClassifyFixed::Response> response)
        {
            auto rgb = cv_bridge::toCvCopy(request->rgb, "rgb8")->image;
            auto depth = cv_bridge::toCvCopy(request->depth, "32FC1")->image;
// 把大于1的变成1（白色），随后进行闭运算
            cv::Mat rgb_diff, rgb_sum, rgb_blur, rgb_morph, rgb_mask;
            cv::absdiff(RGBBackgroundImage, rgb, rgb_diff);
            cv::Mat rgb_channels[3];
            cv::split(rgb_diff, rgb_channels);
            rgb_sum = rgb_channels[0] + rgb_channels[1] + rgb_channels[2];
            cv::GaussianBlur(rgb_sum, rgb_blur, cv::Size(rgb_blur_size, rgb_blur_size), 0);
            cv::threshold(rgb_blur, rgb_mask, rgb_threshold, 255, cv::THRESH_BINARY);
            cv::morphologyEx(rgb_mask, rgb_morph, cv::MORPH_CLOSE, cv::Mat(), cv::Point(-1, -1), rgb_morphologyEx_size);

            cv::Mat depth_diff, depth_mask,depth_blur, depth_morph;
            cv::subtract(DepthBackgroundImage, depth, depth_diff);
            cv::GaussianBlur(depth_diff, depth_blur, cv::Size(depth_blur_size, depth_blur_size), 0);
            cv::threshold(depth_blur, depth_mask, depth_threshold, 255, cv::THRESH_BINARY);
            cv::morphologyEx(depth_mask, depth_morph, cv::MORPH_CLOSE, cv::Mat(), cv::Point(-1, -1), depth_morphologyEx_size);
            cv::Mat combined_mask = depth_morph & rgb_morph;

            // 转换为sensor_msgs::msg::Image
            std_msgs::msg::Header header;
            header.stamp = this->now();
            header.frame_id = "tradition_classified_frame";

            // rgb_morph是单通道，类型为CV_8U
            sensor_msgs::msg::Image::SharedPtr rgb_morph_msg = cv_bridge::CvImage(header, "mono8", rgb_morph).toImageMsg();
            sensor_msgs::msg::Image::SharedPtr depth_morph_msg = cv_bridge::CvImage(header, "mono8", depth_morph).toImageMsg();
            sensor_msgs::msg::Image::SharedPtr combined_mask_msg = cv_bridge::CvImage(header, "mono8", combined_mask).toImageMsg();

            response->filtered_rgb = *rgb_morph_msg;
            response->filtered_depth = *depth_morph_msg;
            response->filtered_all = *combined_mask_msg;

            std::vector<std::vector<cv::Point>> rgb_contours;
            cv::findContours(combined_mask, rgb_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            for (const auto &contour : rgb_contours)
            {
                double area = cv::contourArea(contour);
                if (area > rgb_min_area)
                {
                    cv::RotatedRect ellipse = cv::fitEllipse(contour);
                    interface::msg::Trash trash;
                    trash.x = static_cast<float>(cv::boundingRect(contour).x);
                    trash.y = static_cast<float>(cv::boundingRect(contour).y);
                    trash.w = static_cast<float>(cv::boundingRect(contour).width);
                    trash.h = static_cast<float>(cv::boundingRect(contour).height);
                    trash.conf = 0.0f;
                    trash.type = "unknown";
                    trash.depth = depth_diff.at<float>(cv::Point2f(cv::boundingRect(contour).x, cv::boundingRect(contour).y));
                    trash.direction = ellipse.angle;
                    trash.area = area;
                    trash.min_diameter = std::min(ellipse.size.width, ellipse.size.height);
                    response->rgb_results.push_back(trash);
                }
            }
            std::vector<std::vector<cv::Point>> depth_contours;
            cv::findContours(combined_mask, depth_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            for (const auto &contour : depth_contours)
            {
                double area = cv::contourArea(contour);
                cv::RotatedRect ellipse = cv::fitEllipse(contour);
                if (area > depth_min_area)
                {
                    interface::msg::Trash trash;
                    trash.x = static_cast<float>(cv::boundingRect(contour).x);
                    trash.y = static_cast<float>(cv::boundingRect(contour).y);
                    trash.w = static_cast<float>(cv::boundingRect(contour).width);
                    trash.h = static_cast<float>(cv::boundingRect(contour).height);
                    trash.conf = 0.0f;
                    trash.type = "unknown";
                    trash.direction = ellipse.angle;
                    trash.area = area;
                    trash.min_diameter = std::min(ellipse.size.width, ellipse.size.height);
                    response->depth_results.push_back(trash);
                }
            }
            std::vector<std::vector<cv::Point>> all_contours;
            cv::findContours(combined_mask, all_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            for (const auto &contour : all_contours)
            {
                double area = cv::contourArea(contour);
                // minEnclosingEllipse()先不用
                cv::RotatedRect ellipse = cv::fitEllipse(contour);
                if (area > mix_min_area)
                {
                    interface::msg::Trash trash;
                    trash.x = static_cast<float>(cv::boundingRect(contour).x);
                    trash.y = static_cast<float>(cv::boundingRect(contour).y);
                    trash.w = static_cast<float>(cv::boundingRect(contour).width);
                    trash.h = static_cast<float>(cv::boundingRect(contour).height);
                    trash.conf = 0.0f;
                    trash.type = "unknown";
                    trash.direction = ellipse.angle;
                    trash.area = area;
                    trash.min_diameter = std::min(ellipse.size.width, ellipse.size.height);
                    response->mixed_results.push_back(trash);
                }
            }
        },
        rmw_qos_profile_services_default,
        callbackGroup);
}