#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/bool.hpp"
#include "interface/send.hpp"
#include <thread>
#include "serial.hpp"

class MessageNode : public rclcpp::Node
{
public:
    MessageNode() : Node("message_node")
    {
        // 初始化串口
        serial.init("/dev/ttyUSB0", B115200); // Example TTY name and baud rate
        RCLCPP_INFO(this->get_logger(), "Message Node started");
        // 收电控信号的循环
        process = std::thread(&MessageNode::receive, this);
        // 串口收相关的几个发布者
        isFullMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_full_monitor", 10);
        isRunMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_run_monitor", 10);
        isFinishMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_finish_monitor", 10);
        // 发相关的服务者
        // 创建一个服务者
        sendDataServer = this->create_service<interface::send>(
            "send_data",
            [this](
                const std::shared_ptr<interface::send::Request> request,
                std::shared_ptr<interface::send::Response> response)
            {
                SendDataBag data;
                data.action = request->action;
                data.direction = request->direction;
                data.type = request->type;
                data.width = request->width;
                data.start = std::make_pair<float, float>(request->start_x, request->start_y);
                data.end = std::make_pair<float, float>(request->end_x, request->end_y);
                // 发送数据到串口
                int fail_times = 0;
                int max_fail_time = 10;
                while (!serial.sendDataBag<SendDataBag>(head, tail, data))
                {
                    fail_times++;
                    SERIAL_ERROR("Failed to send data over serial.");
                    if (fail_times >= max_fail_time)
                    {
                        response->success = false;
                        break;
                    }
                    rclcpp::sleep_for(std::chrono::milliseconds(5));
                }
                // 这里可以添加服务处理逻辑
                response->success = true;
            });
    }

private:
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isFullMonitorPublisher;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isRunMonitorPublisher;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isFinishMonitorPublisher;
    rclcpp::Service<interface::send>::SharedPtr sendDataServer;
    std::thread process;
    Serial serial;
    void receive();
};
