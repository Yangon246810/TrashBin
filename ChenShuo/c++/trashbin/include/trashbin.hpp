#include <vector>
#include <assert.h>
#include "classifier.hpp"
#include "serial.hpp"
#include "camera.hpp"
#include <shared_mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <chrono>

class TrashBin
{
public:
    struct Trash
    {
        std::vector<Classifier::Result> result;
        // 在每次确定被update的时候都会重新计算这个值，结果是除了-1（填充）之外的最大次数类别
        int c;
        // 检测到的垃圾序号，包括了误识别的
        int idx;
        // 发送的垃圾序号，也是显示的
        int sendIdx;
        int lostNum;
        // 已经完成的且已经跟丢的，判为消失
        bool isVanish;
        // 消失超过一段时间，判为跟丢
        bool isLost;
        // 放一个新的有效垃圾时会被置true
        bool isUpdate;
        // 次数够多且已经到传送带中后端的，判为可以发送
        bool canSend;
        // 能够发送，串口发完的置已经发送
        bool isSend;
        // 已经完成的且已经跟丢的，判为消失
        bool isFinish;
        // 已经完成，且串口发完的置发送完成
        bool sentFinish;
        Trash *nextTrash;
        Trash *lastTrash;
    };

    class TrashList
    {
    private:
        Trash *head;
        Trash *tail;

    public:
        TrashList();
        ~TrashList();

        inline Trash *getHead() { return head; }
        inline Trash *getTail() { return tail; }

        void append(Trash *NewTrash);
        void show();
        void pop();
    } trashList;

    struct Frame
    {
        cv::Mat img;
        std::vector<Classifier::Result> results;
        int idx;
        bool isDisplayed;
        bool isProcessed;
        bool isDecided;
        Frame *nextFrame;
        Frame *lastFrame;
    };

    class FrameList
    {
    private:
        Frame *head;
        Frame *tail;

    public:
        FrameList();
        ~FrameList();

        inline Frame *getHead() { return head; }
        inline Frame *getTail() { return tail; }

        void append(Frame *NewFrame);
        void pop();
    } frameList;

    TrashBin();
    TrashBin(const std::string &TestVideoPath);
    void fetchImg(const float &ExposureTime, const float &Gain, const float &Gamma);
    void fetchTestImg();
    void classify(const char *InputName, const char *OutputName, const std::string &EngineSavePath,
                  const std::string &ClassSavePath, const float &nms_limit, const float &conf_limit);
    void match(const float &MatchIouLimit, const float &MatchDistanceLimit, const float &MatchMaxAreaPro, const float &MatchMinAreaPro);
    void message(const std::string &TtyName, const speed_t &BaudRate);
    void display(const std::string &DisplayVideoPath);
    void run();
    ~TrashBin();

private:
    // cv::CommandManager pParser;
    std::shared_mutex frameListMutex;
    std::shared_mutex trashListMutex;

    std::atomic<bool> isCameraInit;
    std::atomic<bool> isClassifierInit;
    std::atomic<bool> isSerialInit;
    std::atomic<bool> isDisplayerInit;
    std::atomic<bool> isStandby;
    std::atomic<bool> isRun;
    std::atomic<bool> isFull;
    std::atomic<int> mode;
    std::atomic<int> lastMode;

    Camera *camera;
    cv::VideoCapture testVideo;
    int rawW;
    int rawH;
};