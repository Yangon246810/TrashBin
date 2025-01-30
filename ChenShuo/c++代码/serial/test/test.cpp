#include "serial.hpp"

int main(int argc, char **argv)
{
    auto result = Serial::autoSearch();
    Serial myserial = Serial(result[0], B115200);

    // 发
    myserial.sendData(HARMFUL, 1);
    SERIAL_INFO("发送成功");

    // 收
    char receive_data[2];
    while (!myserial.receiveData(receive_data, 1));
    if(strcmp(receive_data, HARMFUL)) SERIAL_INFO("接收成功");

    // 阻塞收发
    SERIAL_INFO("阻塞收发");
    bool ret = myserial.blockSend(ERROR, 1, std::chrono::milliseconds(15000));
    if (ret)
    {
        SERIAL_INFO("阻塞收发成功");
    }
    else
    {
        SERIAL_INFO("阻塞收发失败");
    }
}
