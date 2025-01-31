#include <opencv2/opencv.hpp>
#include <classifier.hpp>
#include <vector>
#include <assert.h>
#include "serial.hpp"
#include "camera.hpp"
#include <shared_mutex>
#include <atomic>
#include <thread>
#include <functional>

class TrashBin
{
public:
    struct Trash
    {
        std::vector<Classifier::Result> result;
        int c;
        int idx;
        int vanishNum;
        bool isVanish;
        bool isUpdate;
        bool canSend;
        bool isSend;
        bool isFinish;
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
        Trash *pop();
    } trashList;

    struct Frame
    {
        cv::Mat img;
        std::vector<Classifier::Result> results;
        int idx;
        bool isDisplayed;
        bool isProcessed;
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
        Frame *pop();
    } frameList;

    std::shared_mutex frameListMutex;
    std::shared_mutex trashListMutex;

    std::atomic<bool> isStandby;
    std::atomic<bool> isRun;
    std::atomic<bool> isFull;
    std::atomic<bool> isWarning;
    std::atomic<bool> isWarned;

    TrashBin() = delete;
    TrashBin(const std::string &DisplayVideoPath,const std::string &EngineSavePath, const std::string &ClassSavePath, const speed_t &BaudRate);
    TrashBin(const std::string &DisplayVideoPath,const std::string &EngineSavePath, const std::string &ClassSavePath, const speed_t &BaudRate, const std::string &TestVideoPath);
    void fetchImg();
    void fetchTestImg();
    void classify(const char *InputName, const char *OutputName, const float &nms_limit, const float &conf_limit);
    void match(const float &MatchIouLimit, const float &MatchDistanceLimit);
    void message();
    void display();
    void run();
    ~TrashBin();

private:
    Camera camera;
    Classifier classifier;
    Serial serial;
    cv::VideoCapture testVideo;
    cv::VideoCapture displayVideo;
};
