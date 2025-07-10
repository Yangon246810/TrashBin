#include <iostream>

#define RESET "\033[0m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"

#define CAMERA_ERROR(msg) std::cerr << RED << "[CAMERA]" << msg << RESET << std::endl
#define CAMERA_WARNING(msg) std::cout << YELLOW << "[CAMERA]" << msg << RESET << std::endl
#define CAMERA_INFO(msg) std::cout << BLUE << "[CAMERA]" << msg << RESET << std::endl