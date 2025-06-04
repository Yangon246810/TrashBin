#include "message.hpp"
#include <cstdlib>
#include "std_msgs/msg/bool.hpp"

void MessageNode::receive()
{
    while (true)
    {
        auto receive_results = serial.receiveDataBag<ReceiveDataBag>(HEAD, TAIL);
        if (!receive_results.empty())
        {
            for (const auto &result : receive_results)
            {
                switch (result.feedback)
                {
                case FEEDBACK_RUN:
                    std_msgs::msg::Bool msg;
                    msg.data = true;
                    isRunMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: RUN");
                    break;
                case FEEDBACK_FINISH:
                     std_msgs::msg::Bool msg;
                    msg.data = true;
                    isFinishMonitorPublisher->publish(msg);                   
                    SERIAL_INFO("Feedback: FINISH");
                    break;
                case FEEDBACK_FULLYLOADED:
                    std_msgs::msg::Bool msg;
                    msg.data = true;
                    isFullMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: FULLY LOADED");
                    break;
                case FEEDBACK_UNLOADED:
                    std_msgs::msg::Bool msg;
                    msg.data = false;
                    isFullMonitorPublisher->publish(msg);
                    SERIAL_INFO("Feedback: UNLOADED");
                    break;
                case FEEDBACK_STOP:
                    SERIAL_INFO("Feedback: STOP");
                    serial.deinit();
                    int ret = std::system("source kill.sh");
                    if (ret != 0)
                    {
                        SERIAL_ERROR("Failed to execute kill.sh script.");
                    }
                    else
                    {
                        SERIAL_INFO("kill.sh script executed successfully.");
                    }
                    rclcpp::shutdown();
                    break;
                default:
                    SERIAL_WARNING("Unknown feedback received.");
                }
            }
        }
    }
}
