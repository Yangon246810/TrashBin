#include "message/message.hpp"
#include <cstdlib>
#include "std_msgs/msg/bool.hpp"

MessageNode::MessageNode() : Node("message_node", "trashbin/message")
{
    this->declare_parameter<int>("max_fail_time", 10);
    this->get_parameter("max_fail_time", this->max_fail_time);
    this->declare_parameter<std::string>("kill_path", "default");
    this->get_parameter("kill_path", kill_path);
    this->declare_parameter<std::string>("serial_name", "/dev/ttyUSB0");
    this->get_parameter("serial_name", serial_name);
    // 初始化串口
    while (!serial.init(serial_name, B115200))
    {
        rclcpp::sleep_for(std::chrono::milliseconds(500));
    }
    RCLCPP_INFO(this->get_logger(), "Message Node started");
    // 串口收相关的几个发布者
    isFullMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_full_monitor", 10);
    isRunMonitorPublisher = this->create_publisher<std_msgs::msg::Bool>("is_run_monitor", 10);
    // 发相关的服务者,发送数据
    sendDataServer = this->create_service<interface::srv::Send>(
        "send_data",
        [this](
            const std::shared_ptr<interface::srv::Send::Request> request,
            std::shared_ptr<interface::srv::Send::Response> response)
        {
            SendDataBag data;
            data.action = static_cast<Action>(request->action);
            data.depth = request->depth;
            data.direction = request->direction;
            data.type = static_cast<Type>(request->type);
            data.width = request->width;
            data.start[0] = request->start_x;
            data.start[1] = request->start_y;
            data.end[0] = request->end_x;
            data.end[1] = request->end_y;
            // 发送数据到串口
            int fail_times = 0;
            while (!serial.sendDataBag<SendDataBag>(HEAD, TAIL, data))
            {
                fail_times++;
                SERIAL_ERROR("Failed to send data over serial.");
                if (fail_times >= this->max_fail_time)
                {
                    response->success = false;
                    return;
                }
                rclcpp::sleep_for(std::chrono::milliseconds(5));
            }
            SERIAL_INFO("Data sent successfully over serial.");
            // 这里可以添加服务处理逻辑
            response->success = false;
            auto start_time = std::chrono::steady_clock::now();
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
                auto current_time = std::chrono::steady_clock::now();
                auto elapsed_time = std::chrono::duration_cast<std::chrono::seconds>(current_time - start_time);
                if (elapsed_time.count() > 5) // 超时5秒
                {
                    SERIAL_ERROR("Timeout waiting for feedback.");
                    response->success = false;
                    break;
                }
            }
        });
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
                // 在收发阶段处理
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
                        int ret = std::system((std::string("source ") + kill_path).c_str());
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
