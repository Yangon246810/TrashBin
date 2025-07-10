#include "rclcpp/rclcpp.hpp"
#include "message/message.hpp" // Make sure this header defines MessageNode

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<MessageNode>();
    std::thread process(&MessageNode::receive, node);
    rclcpp::spin(node);
    process.join();
    rclcpp::shutdown();
    return 0;
}