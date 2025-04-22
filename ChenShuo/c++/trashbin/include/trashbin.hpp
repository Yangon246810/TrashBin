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
        // 有效垃圾个数
        int validResultSize;
        // 在每次确定被update的时候都会重新计算这个值，结果是除了-1（填充）之外的最大次数类别
        int c;
        // 检测到的垃圾序号，包括了误识别的
        int idx;
        // 发送的垃圾序号，也是显示的
        int sendIdx;
        // 快掉落区域专用的消失数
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
        // 最新的有效垃圾
        Classifier::Result lastValidTrash;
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

    TrashBin(const std::string &param_file);
    void fetchImg();
    void classify(const std::string &EngineSavePath, const std::string &ClassSavePath);
    void match();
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
    // 相机相关参数
    int RawW = 1024;
    int RawH = 1280;
    float ExposureTime = 35000;
    float Gain = 6;
    float Gamma = 0.6;
    // 识别相关参数
    float nmsLimit = 0.3;
    float confLimit = 0.4;
    float minResultArea = 100;
    float maxResultArea = 368640;
    // 模式匹配参数
    int multiTrashTimesTh = 3;
    int singleTrashTimesTh = 3;
    int noTrashTimesTh = 25;
    // 匹配相关参数
    float MatchIouLimit = 0.5;
    int MatchDistanceLimit = 80;
    float MatchMaxAreaPro = 1.25;
    float MatchMinAreaPro = 0.8;
    // 决策相关参数
    // 可发送
    int SendValidResultNum = 8;
    int SendBoundaryPos = 610;
    // 已完成
    int LostBoundaryPos = 660;
    // padding长度
    int SingleModePaddingDis = 8;
    int MultiModePaddingDis = 4;
    // 已消失
    int SingleModeMaxLostNum = 12;
    int MultiModeMaxLostNum = 24;
    template <typename T>
    inline void readParam(cv::FileNode paramNode, T &param)
    {
        paramNode.isNone() ? void(0) : paramNode >> param;
    }
};