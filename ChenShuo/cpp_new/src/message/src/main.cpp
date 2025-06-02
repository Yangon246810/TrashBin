#include "rclcpp/rclcpp.hpp"
#include "message.hpp" // Make sure this header defines MessageNode

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MessageNode>());
    rclcpp::shutdown();
    return 0;
}