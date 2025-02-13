#include "trashbin.hpp"

int main(int argc, char **argv)
{
    // // socat -d -d pty,b115200 pty,b115200
    // // TrashBin mytrashbin("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/test.mp4");
    // // sudo chmod 666 /dev/ttyUSB0
    // TrashBin mytrashbin = TrashBin();
    // std::thread thread_classify(std::bind(&TrashBin::classify, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
    //                                       std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6),
    //                             "images", "output0",
    //                             "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/ref/model.engine",
    //                             "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/labels.txt",
    //                             0.3, 0.7);
    // // std::thread thread_fetchTestImg(std::bind(&TrashBin::fetchTestImg, &mytrashbin));
    // std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, &mytrashbin,std::placeholders::_1, std::placeholders::_2,std::placeholders::_3),30000.f,15.f,0.75);
    // std::thread thread_match(std::bind(&TrashBin::match, &mytrashbin, std::placeholders::_1, std::placeholders::_2,
    //                                    std::placeholders::_3, std::placeholders::_4),
    //                          0.5, 100, 0.8, 1.25);
    // std::thread thread_message(std::bind(&TrashBin::message, &mytrashbin, std::placeholders::_1, std::placeholders::_2), "/dev/ttyUSB0", B115200);
    // std::thread thread_display(std::bind(&TrashBin::display, &mytrashbin, std::placeholders::_1),
    //                            "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/standby.mp4");
    // thread_fetchImg.join();
    // thread_classify.join();
    // thread_match.join();
    // thread_message.join();
    // thread_display.join();
}