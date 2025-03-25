#include "trashbin.hpp"

int main(int argc, char **argv)
{
    TrashBin mytrashbin = TrashBin("./src/param.yml");
    std::thread thread_classify(std::bind(&TrashBin::classify, &mytrashbin, std::placeholders::_1, std::placeholders::_2),
                                "./src/model.engine",
                                "./src/labels.txt");
    std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, &mytrashbin));
    std::thread thread_match(std::bind(&TrashBin::match, &mytrashbin));
    std::thread thread_message(std::bind(&TrashBin::message, &mytrashbin, std::placeholders::_1, std::placeholders::_2), "/dev/ttyUSB0", B115200);
    std::thread thread_display(std::bind(&TrashBin::display, &mytrashbin, std::placeholders::_1),
                               "./src/standby.avi");
    thread_fetchImg.join();
    thread_classify.join();
    thread_match.join();
    thread_message.join();
    thread_display.join();
    return 0;
}