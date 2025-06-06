#include "message/message.hpp"
#include <cstdlib>
#include "std_msgs/msg/bool.hpp"

MessageNode::MessageNode() : Node("message_node")
{
    // 初始化串口
    serial.init("/dev/ttyUSB0", B115200); // Example TTY name and baud rate
    RCLCPP_INFO(this->get_logger(), "Message Node started");
    // 串口收相关的几个发布者
    isFullMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_full_monitor", 10);
    isRunMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_run_monitor", 10);
    isFinishMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_finish_monitor", 10);
    // 发相关的服务者
    // 创建一个服务者
    sendDataServer = this->create_service<interface::srv::Send>(
        "send_data",
        [this](
            const std::shared_ptr<interface::srv::Send::Request> request,
            std::shared_ptr<interface::srv::Send::Response> response)
        {
            SendDataBag data;
            data.action = static_cast<Action>(request->action);
            data.direction = request->direction;
            data.type = static_cast<Type>(request->type);
            data.width = request->width;
            data.start[0] = request->start_x;
            data.start[1] = request->start_y;
            data.end[0] = request->end_x;
            data.end[1] = request->end_y;
            // 发送数据到串口
            int fail_times = 0;
            int max_fail_time = 10;
            response->success = true;
            while (!serial.sendDataBag<SendDataBag>(HEAD, TAIL, data))
            {
                fail_times++;
                SERIAL_ERROR("Failed to send data over serial.");
                if (fail_times >= max_fail_time)
                {
                    response->success = false;
                    return;
                }
                rclcpp::sleep_for(std::chrono::milliseconds(5));
            }
            // 这里可以添加服务处理逻辑
            while (!response->success)
            {
                auto receive_results = serial.receiveDataBag<ReceiveDataBag>(HEAD, TAIL);
                if (!receive_results.empty())
                {
                    for (const auto &result : receive_results)
                    {
                        std_msgs::msg::Bool msg;
                        if (result.feedback == FEEDBACK_FINISH)
                        {
                            response->success = true;
                            break;
                        }
                    }
                }
            }
        });
    // 收电控信号的循环
    process = std::thread(&MessageNode::receive, this);
    process.detach();
}

void MessageNode::receive()
{
    while (true)
    {
        auto receive_results = serial.receiveDataBag<ReceiveDataBag>(HEAD, TAIL);
        if (!receive_results.empty())
        {
            for (const auto &result : receive_results)
            {
                std_msgs::msg::Bool msg;
                switch (result.feedback)
                {
                case FEEDBACK_RUN:
                    msg.data = true;
                    isRunMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: RUN");
                    break;
                case FEEDBACK_FINISH:
                    break;
                case FEEDBACK_FULLYLOADED:
                    msg.data = true;
                    isFullMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: FULLY LOADED");
                    break;
                case FEEDBACK_UNLOADED:
                    msg.data = false;
                    isFullMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: UNLOADED");
                    break;
                case FEEDBACK_STOP:
                    SERIAL_INFO("Feedback: STOP");
                    serial.deinit();
                    {
                        int ret = std::system("source kill.sh");
                        if (ret != 0)
                        {
                            SERIAL_ERROR("Failed to execute kill.sh script.");
                        }
                        else
                        {
                            SERIAL_INFO("kill.sh script executed successfully.");
                        }
                    }
                    rclcpp::shutdown();
                    break;
                default:
                    SERIAL_WARNING("Unknown feedback received.");
                    break;
                }
            }
        }
    }
}
