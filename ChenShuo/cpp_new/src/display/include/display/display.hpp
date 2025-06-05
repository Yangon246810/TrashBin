#include "rclcpp/rclcpp.hpp"
#include <thread>
#include "std_srvs/srv/set_bool.hpp"
#include "interface/srv/display.hpp"

class DisplayNode : public rclcpp::Node
{
public:
    DisplayNode();

private:
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr isStandbyService;
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr isFullService;
    rclcpp::Service<interface::srv::Display>::SharedPtr trashListService;

    std::vector<interface::srv::Display::Request> trashList;

    bool isStandby = true;
    bool isFull = false;
};