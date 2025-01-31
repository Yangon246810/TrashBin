#include "trashbin.hpp"

int main(int argc, char **argv)
{
    TrashBin mytrashbin("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/垃圾分类.mp4",
                        "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/test.engine",
                        "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/trashbin/test/labels.txt",
                        B115200, "/home/shuo/Desktop/test/trash_classification/资料/垃圾分类.mp4");

    std::thread thread_fetchTestImg(std::bind(&TrashBin::fetchTestImg, &mytrashbin));
    thread_fetchTestImg.join();
    // std::thread thread_classify(std::bind(&TrashBin::classify, &mytrashbin, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
    //                             "images", "output0", 0.3, 0.7);
    // thread_classify.join();
    // std::thread thread_match(std::bind(&TrashBin::match, &mytrashbin, std::placeholders::_1, std::placeholders::_2), 0.5, 200);
    // thread_match.join();
    // std::thread thread_message(std::bind(&TrashBin::message, &mytrashbin));
    // thread_message.join();
    // std::thread thread_display(std::bind(&TrashBin::display, &mytrashbin));
    // thread_display.join();
}