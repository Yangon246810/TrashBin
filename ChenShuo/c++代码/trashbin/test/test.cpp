#include "trashbin.hpp"

int main(int argc, char **argv)
{
    initTest(
        "trashbin/test/垃圾分类.mp4",
        "/dev/pts/5",
        B115200,
        "trashbin/test/test.mp4");

    std::thread thread_fetchTestImg(fetchTestImg);
    std::thread thread_classify(classify,
                                "images", "output0", "trashbin/test/test.engine",
                                "trashbin/test/labels.txt", 0.3, 0.7);
    std::thread thread_match(match, 0.5, 200);
    std::thread thread_message(message);
    std::thread thread_display(display);
    thread_fetchTestImg.join();
    thread_classify.join();
    thread_match.join();
    thread_message.join();
    thread_display.join();
}