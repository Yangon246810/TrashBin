#include "logger.hpp"
#include <vector>
#include <string>
#include <termios.h> // 终端控制
#include <cstring>
#include <chrono>

#define ERROR "e"
#define WARNING "w"
#define FINISH "f"
#define FULLYLOADED "m"
#define UNLOADED "u"
#define STOP "s"
#define SINGLE "q"
#define READY "r"

#define HARMFUL "1"
#define KITCHEN "2"
#define OTHER "3"
#define RECYCLABLE "4"

class Serial
{
public:
    static std::vector<std::string> autoSearch();
    Serial() = default;
    bool init(const std::string & TtyName, const speed_t& BaudRate);
    bool deinit();
    ~Serial() = default;
    bool sendData(const char* data,int size);
    bool receiveData(char* data,int size);
    bool blockSend(const char* data,int size,std::chrono::milliseconds timeout);
private:
    std::string ttyName;
    int fd;

};