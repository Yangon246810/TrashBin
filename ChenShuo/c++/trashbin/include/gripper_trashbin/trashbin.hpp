#include <vector>
#include <assert.h>
#include <thread>
#include <functional>
#include <chrono>
#include "serial.hpp"
#include "data/new.hpp"
#include "hik_camera/camera.hpp"
#include "tensorrt_classifier/classifier.hpp"
#include "trashbin.hpp"

class gripperTrashBin final : public TrashBin
{
public:
    struct Trash
    {
        std::vector<Classifier::Result> result;
        
    };

    struct Frame
    {
        cv::Mat img;
        std::vector<Classifier::Result> results;
        int idx;
        bool isDisplayed;
        bool isProcessed;
        bool isDecided;
    };

    std::list<Trash> trashList;
    std::list<Frame> frameList;

    conveyorTrashBin(const std::string &param_file);

    void run() override;

private:
    void fetchImg();
    void classify(const std::string &EngineSavePath, const std::string &ClassSavePath);
    void match();
    void message(const std::string &TtyName, const speed_t &BaudRate);
    void display(const std::string &DisplayVideoPath);
    void show();
    // cv::CommandManager pParser;
    std::shared_mutex frameListMutex;
    std::shared_mutex trashListMutex;

    std::atomic<bool> isCameraInit;
    std::atomic<bool> isClassifierInit;
    std::atomic<bool> isSerialInit;
    std::atomic<bool> isDisplayerInit;

    std::atomic<int> mode;
    std::atomic<int> lastMode;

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
};