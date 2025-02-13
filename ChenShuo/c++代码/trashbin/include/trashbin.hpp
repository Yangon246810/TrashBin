#include <vector>
#include <assert.h>
#include "classifier.hpp"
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
        int sendIdx;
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
        void show();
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

    TrashBin();
    TrashBin(const std::string &TestVideoPath);
    void fetchImg(const float &ExposureTime, const float &Gain, const float &Gamma);
    void fetchTestImg();
    void classify(const char *InputName, const char *OutputName, const std::string &EngineSavePath,
                  const std::string &ClassSavePath, const float &nms_limit, const float &conf_limit);
    void match(const float &MatchIouLimit1, const float &MatchDistanceLimit1, const float &MatchMaxAreaPro1, const float &MatchMinAreaPro1,
               const float &MatchIouLimit2, const float &MatchDistanceLimit2, const float &MatchMaxAreaPro2, const float &MatchMinAreaPro2);
    void message(const std::string &TtyName, const speed_t &BaudRate);
    void display(const std::string &DisplayVideoPath);
    void run();
    ~TrashBin();

private:
    // cv::CommandManager pParser;
    std::shared_mutex frameListMutex;
    std::shared_mutex trashListMutex;

    std::atomic<bool> isInit;
    std::atomic<bool> isStandby;
    std::atomic<bool> isRun;
    std::atomic<bool> isFull;
    std::atomic<int> mode;
    std::atomic<int> lastMode;

    Camera *camera;
    cv::VideoCapture testVideo;
    cv::VideoCapture displayVideo;
    int rawW;
    int rawH;
};