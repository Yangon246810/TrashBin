#include "display/display.hpp"
#include <opencv2/freetype.hpp>
#include <cv_bridge/cv_bridge.h>

DisplayNode::DisplayNode() : Node("display_node", rclcpp::NodeOptions().namespace_("trashbin/display"))
{
    RCLCPP_INFO(this->get_logger(), "Display Node started");
    this->declare_parameter<std::string>("video_path", "default");
    videoPath = this->get_parameter("video_path").as_string();
    // 获取相机信息的服务
    cameraSubscriber = this->create_subscription<realsense2_camera_msgs::msg::RGBD>(
        "/camera/camera/color/image_raw",
        rclcpp::QoS(10),
        [this](const realsense2_camera_msgs::msg::RGBD::SharedPtr msg)
        {
            // 处理接收到的相机数据
            rgb = cv_bridge::toCvCopy(msg->rgb, "bgr8")->image;
            RCLCPP_INFO(this->get_logger(), "Received RGB image from camera");
        });

    // 改变显示器的是否待机状态的服务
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
    // 改变显示器的是否满载状态的服务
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
    // 更新垃圾列表的服务
    trashListService = this->create_service<interface::srv::Display>(
        "update_trash_list",
        [this](const std::shared_ptr<interface::srv::Display::Request> request,
               std::shared_ptr<interface::srv::Display::Response> response)
        {
            trashList.push_back(*request);
            RCLCPP_INFO(this->get_logger(), "Trash list updated via service");
            response->success = true;
        });
    process = std::thread(&DisplayNode::display, this);
    process.detach();
}

void DisplayNode::display()
{
    // 中文字体显示的设置
    int fontHeight = 20;
    int thickness = -1;
    int linestyle = 8;
    int baseline = 0;
    if (thickness > 0)
        baseline += thickness;
    cv::Ptr<cv::freetype::FreeType2> ft2 = cv::freetype::createFreeType2();
    ft2->loadFontData("/usr/share/fonts/truetype/arphic/uming.ttc", 0);

    cv::VideoCapture display_video(videoPath);
    cv::Mat frame;
    uint8_t fps;
    while (true)
    {
        if (isStandby)
        {
            fps = display_video.get(cv::CAP_PROP_FPS);
            display_video >> frame;
            if (frame.empty())
            {
                display_video.set(cv::CAP_PROP_POS_FRAMES, 0);
                break;
            }
        }
        else
        {
            cv::Mat data_img(640, 300, CV_8UC3, cv::Scalar(255, 255, 255));
            cv::resize(rgb, frame, cv::Size(640, 480));
            int start_row = 60;
            // 中文排头
            std::string title = "序号 垃圾种类 数量 分类结果";
            ft2->putText(data_img, title, cv::Point(10, 20), fontHeight,
                         cv::Scalar(0, 0, 0), thickness, linestyle, true);
            for (auto trash : trashList)
            {
                if (start_row + trash.idx * 30 > 480)
                    break;

                std::ostringstream text;
                text << std::setw(4) << std::left << std::to_string(trash->sendIdx)
                     << std::setw(8) << std::left << trash.type.data
                     << std::setw(4) << std::left << std::to_string(trash->num)
                     << std::setw(4) << std::left << (trash->is_success ? "OK!" : " ");
                ft2->putText(data_img, text.str(), cv::Point(10, start_row + trash.idx * 30), fontHeight,
                             cv::Scalar(0, 0, 0), thickness, linestyle, true);
            }
            cv::hconcat(std::vector<cv::Mat>{rgb, data_img}, frame);
        }
        if (isFull)
        {
            ft2->putText(frame, "已满载", cv::Point(10, 30), fontHeight,
                         cv::Scalar(0, 255, 255), thickness, linestyle, true);
        }
        cv::resize(frame, frame, cv::Size(1280, 720));
        cv::imshow("display", frame);
        cv::waitKey(int(1000.f / fps));
    }
}