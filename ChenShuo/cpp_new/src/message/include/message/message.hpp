#include "rclcpp/rclcpp.hpp"
#include "interface/srv/send.hpp"
#include "std_msgs/msg/bool.hpp"
#include <thread>
#include "serial.hpp"

class MessageNode : public rclcpp::Node
{
public:
    MessageNode();

private:
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isFullMonitorPublisher;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isRunMonitorPublisher;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isFinishMonitorPublisher;
    rclcpp::Service<interface::srv::Send>::SharedPtr sendDataServer;
    std::thread process;
    Serial serial;
    void receive();
};
