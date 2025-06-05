#include "rclcpp/rclcpp.hpp"
#include "classify/classify.hpp"

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ClassifyNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}