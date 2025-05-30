#include "logger.hpp"
#include <vector>
#include <string>
#include <termios.h> // 终端控制
#include <cstring>
#include <chrono>

#define ERROR 'e'
#define WARNING 'w'
#define FINISH 'f'
#define FULLYLOADED 'm'
#define UNLOADED 'u'
#define STOP 's'
#define SINGLE 'q'
#define READY 'r'

#define HARMFUL 'H'
#define KITCHEN 'K'
#define OTHER 'O'
#define RECYCLABLE 'R'

class Serial
{
public:
    static std::vector<std::string> autoSearch();
    Serial() = default;
    bool init(const std::string &TtyName, const speed_t &BaudRate);
    bool deinit();
    ~Serial() = default;
    bool sendData(const void *data, int size);
    bool receiveData(void *data, int size);
    bool blockSendStr(const char *data, int size, std::chrono::milliseconds timeout) template <typename T>
    bool sendDataBag(const char head, const char tail, const T &data);
    template <typename T>
    std::vector<T> receiveDataBag(const char head, const char tail, int throughput = 256);

private:
    std::string ttyName;
    int fd;
};