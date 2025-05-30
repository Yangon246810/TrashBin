#include "serial.hpp"
#include <fcntl.h>  // 文件控制选项
#include <unistd.h> // POSIX标准函数
#include <thread>

bool Serial::init(const std::string &TtyName, const speed_t &BaudRate)
{
    fd = open(TtyName.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1)
    {
        SERIAL_ERROR("串口不存在");
        return false;
    }
    ttyName = TtyName;

    termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty))
    {
        SERIAL_ERROR("串口配置失败");
        return false;
    }
    cfmakeraw(&tty);
    cfsetospeed(&tty, BaudRate);
    cfsetispeed(&tty, BaudRate);
    tty.c_cflag &= ~PARENB; // 无奇偶校验
    tty.c_cflag &= ~CSTOPB; // 1位停止位
    tty.c_cflag &= ~CSIZE;  // 清除数据位掩码
    tty.c_cflag |= CS8;     // 8位数据位
    tty.c_cc[VMIN] = 0;     // 非阻塞模式
    tty.c_cc[VTIME] = 10;   // 超时时间

    if (tcsetattr(fd, TCSANOW, &tty))
    {
        SERIAL_ERROR("串口配置失败");
        return false;
    }
    tcflush(fd, TCIFLUSH);
    tcflush(fd, TCOFLUSH);
    if (!isatty(fd))
    {
        SERIAL_ERROR("串口配置失败，不是串口文件");
        return false;
    }
    SERIAL_INFO("串口配置成功");
    return true;
}

bool Serial::deinit()
{
    SERIAL_INFO("串口关闭fd：" + std::to_string(fd));
    close(fd);
    return true;
}

bool Serial::sendData(const void *data, int size)
{
    ssize_t send_data = write(fd, data, size);
    tcflush(fd, TCOFLUSH);
    if (send_data != size)
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
        {
            // 非阻塞模式下，数据暂时无法发送，可以稍后重试
            SERIAL_ERROR("串口发送阻塞，稍后重试");
        }
        else if (errno == EBADF)
        {
            // 其他错误
            SERIAL_ERROR("无效的文件描述符");
        }
        else
        {
            // 其他错误
            SERIAL_ERROR("串口发送失败");
        }
        return false;
    }
    else
        return true;
}

// 这个data要预留\0的位置
bool Serial::receiveData(void *data, int size)
{
    ssize_t receive_data = read(fd, data, size);
    tcflush(fd, TCIFLUSH);
    if (receive_data <= 0)
        return false;
    else
        return true;
}

// 阻塞收发字符串，带超时机制，
bool Serial::blockSendStr(const char *data, int size, std::chrono::milliseconds timeout)
{
    while (!sendData(reinterpret_cast<void*>(data), size))
        ;
    auto start = std::chrono::high_resolution_clock::now();
    char temp[size];
    while (1)
    {
        while (!receiveData(reinterpret_cast<void*>(temp), size))
        {
            SERIAL_ERROR("没有收到回传");
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            if (duration > timeout)
                return false;
        }
        SERIAL_INFO("收到回传" + std::string(temp,size));
        if (!strcmp(data, temp))
            return true;
        else
            return false;
    }
}

template <typename T>
bool Serial::sendDataBag(const char head,const char tail,const T &data){
    const void *data = reinterpret_cast<const void *>(&data);
    constexpr int size_bag = sizeof(data)+2;
    std::vector<char> data_bag(size_bag);
    data_bag[0] = head;
    data_bag[size_bag - 1] = tail;
    std::memcpy(data_bag.data() + 1, data, sizeof(data));
    return sendData(data_bag, size_bag);
}

template <typename T>
std::vector<T> Serial::receiveDataBag(const char head,const char tail,int throughput=256)
{
    constexpr int size = sizeof(T);
    constexpr int size_bag = size + 2;
    char data[throughput];
    receiveData(data, throughput);
    std::vector<T> data_bags;
    for(int i = 0; i < throughput+1-size_bag; ++i)
    {
        if (data[i] == head && data[i+size+1] == tail)
        {
            T temp;
            std::memcpy(&temp, data + i + 1, size);
            data_bags.push_back(std::move(temp));
            return data_bags;
        }
    }
    return data_bags;
}