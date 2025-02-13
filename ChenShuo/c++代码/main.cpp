#include "trashbin.hpp"

int main(int argc, char **argv)
{
    TrashBin mytrashbin = TrashBin();
    std::thread thread_classify(std::bind(&TrashBin::classify, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
                                          std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6),
                                "images", "output0",
                                "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/ref/model.engine",
                                "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/labels.txt",
                                0.3, 0.35);
    std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, &mytrashbin, std::placeholders::_1, std::placeholders::_2,std::placeholders::_3), 10000.f, 16.f,0.6);
    std::thread thread_match(std::bind(&TrashBin::match, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
                                       std::placeholders::_3, std::placeholders::_4,std::placeholders::_5, std::placeholders::_6,
                                       std::placeholders::_7, std::placeholders::_8),
                             0.5, 100, 0.7, 1.4,0.75, 80, 0.8, 1.25);
    std::thread thread_message(std::bind(&TrashBin::message, &mytrashbin, std::placeholders::_1, std::placeholders::_2), "/dev/ttyUSB0", B115200);
    std::thread thread_display(std::bind(&TrashBin::display, &mytrashbin, std::placeholders::_1),
                               "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/standby.mp4");
    thread_fetchImg.join();
    thread_classify.join();
    thread_match.join();
    thread_message.join();
    thread_display.join();
    return 0;
}
