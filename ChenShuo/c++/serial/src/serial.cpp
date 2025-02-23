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

// 这个data必须是字符串
bool Serial::sendData(const char *data, int size)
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
bool Serial::receiveData(char *data, int size)
{
    ssize_t receive_data = read(fd, data, size);
    tcflush(fd, TCIFLUSH);
    if (receive_data <= 0)
        return false;
    else
    {
        data[size] = '\0';
        return true;
    }
}

bool Serial::blockSend(const char *data, int size, std::chrono::milliseconds timeout)
{
    while (!sendData(data, size))
        ;
    auto start = std::chrono::high_resolution_clock::now();
    char temp[size + 1];
    while (1)
    {
        while (!receiveData(temp, size))
        {
            SERIAL_ERROR("没有收到回传");
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        SERIAL_INFO("收到回传" + std::string(temp));
        if (!strcmp(data, temp))
            return true;
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        if (duration > timeout)
            return false;
    }
    // while (1)
    // {
    //     if (receiveData(temp, size))
    //     {
    //         std::cout << "blockSend中" << std::string(temp) << std::endl;
    //         // 没有下面这句delay就不行，非常离谱
    //         std::this_thread::sleep_for(std::chrono::milliseconds(50));
    //         if (!strcmp(data, temp))
    //             return true;
    //     };
    //     auto end = std::chrono::high_resolution_clock::now();
    //     auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    //     if (duration > timeout)
    //         return false;
    // }
}