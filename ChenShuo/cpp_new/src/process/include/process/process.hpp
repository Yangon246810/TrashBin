#include "interface/srv/classify_fixed.hpp"
#include "interface/srv/classify_normal.hpp"
#include "interface/srv/send.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include "interface/msg/trash.hpp"
#include "process/databag.hpp"
#include <opencv2/opencv.hpp>

class ProcessNode : public rclcpp::Node
{
public:
    ProcessNode();
    void process();
    struct Trash
    {
        float x;
        float y;
        float w;
        float h;
        float conf;
        bool is_normal;
        std::string type;
        float direction;
        float min_diameter;
        bool is_finished = false;
    };

private:
    rclcpp::Client<interface::srv::ClassifyNormal>::SharedPtr NNClient;
    rclcpp::Client<interface::srv::ClassifyFixed>::SharedPtr traditionalClient;
    rclcpp::Client<interface::srv::Send>::SharedPtr sendClient;
    rclcpp::Subscription<realsense2_camera_msgs::msg::RGBD>::SharedPtr rgbdSubscriber;
    std::thread process_thread;
    sensor_msgs::msg::Image::SharedPtr received_rgb;
    sensor_msgs::msg::Image::SharedPtr received_depth;
    std::mutex rgbd_mutex;

    struct Gimbal
    {
        float start_angle;
        float end_angle;
        Type type;
        std::vector<cv::RotatedRect> contours;
    };
    cv::Mat mask;
    cv::Mat init;
    std::pair<float, float> center;
    float min_r;
    float max_r;
    Gimbal gimbals[4]; // 0: recyclable, 1: harmful, 2: kitchen, 3: other
    using recyclable_gimbal = Gimbal[0];
    using other_gimbal = Gimbal[1];
    using kitchen_gimbal = Gimbal[2];
    using harmful_gimbal = Gimbal[3];

    std::pair<float, float> startPoint;

    Type strType2charType(std::string type);
    bool hasTrash();
    bool isSteady();
    Type inWhichGimbal(ProcessNode::Trash trash);
    std::vector<Trash> getOneFrameResults();
    std::pair<float, float> searchEnd(const Trash &trash, const Type &type);
    void minDisGrab(std::vector<ProcessNode::Trash> &trashes_to_send, std::pair<float, float> &start_point);
    void ProcessNode::minDisGrab(std::vector<ProcessNode::Trash> &trashes_to_send, std::pair<float, float> &start_point, Type type);
    static float calculateIOU(const interface::msg::Trash &a, const interface::msg::Trash &b);
    static float calculateDistance(const interface::msg::Trash &a, const interface::msg::Trash &b);
};
