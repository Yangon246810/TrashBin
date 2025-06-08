#include "rclcpp/rclcpp.hpp"
#include "interface/srv/send.hpp"
#include "std_msgs/msg/bool.hpp"
#include <thread>
#include "serial.hpp"
#include "databag.hpp"

class MessageNode : public rclcpp::Node
{
public:
    MessageNode();
    void receive();

private:
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isFullMonitorPublisher;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr isRunMonitorPublisher;
    rclcpp::Service<interface::srv::Send>::SharedPtr sendDataServer;
    Serial serial;
    int max_fail_time;
    std::string kill_path;
    std::string serial_name;
};
