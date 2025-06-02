#include "logger.hpp"
#include <vector>
#include <string>
#include <termios.h> // 终端控制
#include <cstring>
#include <chrono>

extern char ERROR = 'e';
extern char WARNING = 'w';
extern char FINISH = 'f';
extern char FULLYLOADED = 'm';
extern char UNLOADED = 'u';
extern char STOP = 's';
extern char SINGLE = 'q';
extern char READY = 'r';
extern char HARMFUL = 'H';
extern char KITCHEN = 'K';
extern char OTHER = 'O';
extern char RECYCLABLE = 'R';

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
    bool blockSendStr(const char *data, int size, std::chrono::milliseconds timeout);
    template <typename T>
    bool sendDataBag(const char head, const char tail, const T &data);
    template <typename T>
    std::vector<T> receiveDataBag(const char head, const char tail, int throughput = 256);

private:
    std::string ttyName;
    int fd;
};