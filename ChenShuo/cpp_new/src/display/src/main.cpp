#include "rclcpp/rclcpp.hpp"
#include "display/display.hpp" // Make sure this header defines MessageNode

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<DisplayNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}