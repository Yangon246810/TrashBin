#include <opencv2/opencv.hpp>
#include <shared_mutex>
#include <atomic>

class TrashBin
{
public:
    void run();
    virtual ~TrashBin() = default;

private:
    std::atomic<bool> isStandby;
    std::atomic<bool> isRun;
    std::atomic<bool> isFull;

    cv::VideoCapture testVideo;
    template <typename T>
    inline void readParam(cv::FileNode paramNode, T &param)
    {
        paramNode.isNone() ? void(0) : paramNode >> param;
    }
};