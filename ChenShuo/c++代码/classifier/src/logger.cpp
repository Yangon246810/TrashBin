#include <classifier.hpp>
#include <NvInfer.h>
#include <iostream>

#define RESET "\033[0m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define WHITE "\033[37m"

void Classifier::CLogger::log(Severity severity, char const *msg) noexcept
{
    switch (severity)
    {
    case Severity::kINTERNAL_ERROR:
        std::cout << RED << "[TENSORRT]" << msg << RESET << std::endl;
        break;
    case Severity::kERROR:
        std::cout << RED << "[TENSORRT]" << msg << RESET << std::endl;
        break;
    case Severity::kWARNING:
        std::cout << YELLOW << "[TENSORRT]" << msg << RESET << std::endl;
        break;
    case Severity::kINFO:
        std::cout << WHITE << "[TENSORRT]" << msg << RESET << std::endl;
        break;
    case Severity::kVERBOSE:
        std::cout << WHITE << "[TENSORRT]" << msg << RESET << std::endl;
        break;
    }
}