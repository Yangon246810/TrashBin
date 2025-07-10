#include "serial.hpp"
#include <thread>
#include <utility>
#include <vector>

#define HEAD 0xfe
#define TAIL 0xff

enum Action : char
{
    ACTION_THROW = 0,
    ACTION_GRAB = 1,
    ACTION_PUSH = 2,
};

enum Type : char
{
    TYPE_RECYCLABLE = 0,
    TYPE_OTHER = 1,
    TYPE_HARMFUL = 2,
    TYPE_KITCHEN = 3,
};

struct SendDataBag
{
    Action action;
    float depth;
    float direction;
    Type type;
    float width;
    float start[2];
    float end[2];
} __attribute__((packed));

enum Feedback : char
{
    FEEDBACK_RUN = 0,
    FEEDBACK_FINISH = 1,
    FEEDBACK_FULLYLOADED = 2,
    FEEDBACK_UNLOADED = 3,
    FEEDBACK_STOP = 4,
};

struct ReceiveDataBag
{
    Feedback feedback;
} __attribute__((packed));

int main(int argc, char **argv)
{
    // auto result = Serial::autoSearch();
    // SERIAL_INFO("使用串口：" + result[0]);
    // Serial myserial = Serial();
    // myserial.init(result[0], B115200);

    Serial myserial = Serial();
    myserial.init("/dev/ttyUSB0", B115200);

    // 发

    SendDataBag test_send_data_bag{
        .action = ACTION_THROW,
        .depth = 0.2,
        .direction = 0.5,
        .type = TYPE_HARMFUL,
        .width = 0.3,
        .start = {0.1, 0.2},
        .end = {0.4, 0.5},
    };

    while (!myserial.sendDataBag(HEAD, TAIL, test_send_data_bag))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        SERIAL_ERROR("发送失败，正在重试...");
    }

    SERIAL_INFO("发送成功");
    // SERIAL_INFO("内容如下：");
    // SERIAL_INFO("方向: " + std::to_string(test_send_data_bag.direction) +
    //             ", 类型: " + std::to_string(test_send_data_bag.type) +
    //             ", 宽度: " + std::to_string(test_send_data_bag.width) +
    //             ", 起点: (" + std::to_string(test_send_data_bag.start[0]) + ", " + std::to_string(test_send_data_bag.start[1]) + ")" +
    //             ", 终点: (" + std::to_string(test_send_data_bag.end[0]) + ", " + std::to_string(test_send_data_bag.end[1]) + ")");

    // 收
    std::vector<ReceiveDataBag> test_receive_results;
    while (test_receive_results.empty())
    {
        test_receive_results = myserial.receiveDataBag<ReceiveDataBag>(HEAD, TAIL);

    }

    SERIAL_INFO("接收成功");
    // SERIAL_INFO("接收到的数据包数量: " + std::to_string(test_receive_results.size()) + "内容如下：");
    for (const auto &result : test_receive_results)
    {
        switch (result.feedback)
        {
        case FEEDBACK_RUN:
            SERIAL_INFO("反馈: RUN");
            break;
        case FEEDBACK_FINISH:
            SERIAL_INFO("反馈: FINISH");
            break;
        case FEEDBACK_FULLYLOADED:
            SERIAL_INFO("反馈: FULLY LOADED");
            break;
        case FEEDBACK_UNLOADED:
            SERIAL_INFO("反馈: UNLOADED");
            break;
        case FEEDBACK_STOP:
            SERIAL_INFO("反馈: STOP");
            break;
        default:
            SERIAL_WARNING("未知反馈接收");
        }
    }

    myserial.deinit();
}
