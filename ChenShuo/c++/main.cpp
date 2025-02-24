#include "trashbin.hpp"

int main(int argc, char **argv)
{
    TrashBin mytrashbin = TrashBin();
    std::thread thread_classify(std::bind(&TrashBin::classify, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
                                          std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6),
                                "images", "output0",
                                "./src/model.engine",
                                "./src/labels.txt",
                                0.3, 0.5);
    std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, &mytrashbin, std::placeholders::_1, std::placeholders::_2,std::placeholders::_3), 15000.f, 12.f,0.6);
    std::thread thread_match(std::bind(&TrashBin::match, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
                                       std::placeholders::_3, std::placeholders::_4),
                             0.5, 80, 1.25, 0.8);
    std::thread thread_message(std::bind(&TrashBin::message, &mytrashbin, std::placeholders::_1, std::placeholders::_2), "/dev/ttyUSB0", B115200);
    std::thread thread_display(std::bind(&TrashBin::display, &mytrashbin, std::placeholders::_1),
                               "/home/jetson/Desktop/trash-classification/ChenShuo/c++/install/src/standby.avi");
    thread_fetchImg.join();
    thread_classify.join();
    thread_match.join();
    thread_message.join();
    thread_display.join();
    return 0;
}