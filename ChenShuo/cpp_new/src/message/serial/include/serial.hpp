#include "logger.hpp"
#include "databag.hpp"
#include <vector>
#include <string>
#include <termios.h> // 终端控制
#include <cstring>
#include <chrono>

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
    bool sendDataBag(const unsigned char head, const unsigned char tail, const T &send);
    template <typename T>
    std::vector<T> receiveDataBag(const unsigned char head, const unsigned char tail, int throughput = 256);

private:
    std::string ttyName;
    int fd;
};


template <typename T>
bool Serial::sendDataBag(const unsigned char head,const unsigned char tail,const T &send){
    const void *data = reinterpret_cast<const void *>(&send);
    constexpr int size_bag = sizeof(T)+2;
    std::vector<char> data_bag(size_bag);
    data_bag[0] = head;
    data_bag[size_bag - 1] = tail;
    std::memcpy(data_bag.data() + 1, data, sizeof(T));
    return sendData(data_bag.data(), size_bag);
}

template <typename T>
std::vector<T> Serial::receiveDataBag(const unsigned char head,const unsigned char tail,int throughput)
{
    constexpr int size = sizeof(T);
    constexpr int size_bag = size + 2;
    std::vector<unsigned char> data(throughput);
    receiveData(data.data(), throughput);
    std::vector<T> data_bags;
    for(int i = 0; i < throughput+1-size_bag; ++i)
    {
        if (data[i] == head && data[i+size+1] == tail)
        {
            T temp;
            std::memcpy(&temp, data.data() + i + 1, size);
            data_bags.push_back(std::move(temp));
            return data_bags;
        }
    }
    return data_bags;
}