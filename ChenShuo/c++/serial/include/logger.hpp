#include <iostream>

#define RESET "\033[0m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"

#define SERIAL_ERROR(msg) std::cerr << RED << "[SERIAL]" << msg << RESET << std::endl
#define SERIAL_WARNING(msg) std::cout << YELLOW << "[SERIAL]" << msg << RESET << std::endl
#define SERIAL_INFO(msg) std::cout << BLUE << "[SERIAL]" << msg << RESET << std::endl