#include <vector>
#include <assert.h>
#include "classifier.hpp"
#include "serial.hpp"
#include "camera.hpp"
#include <shared_mutex>
#include <atomic>
#include <thread>
#include <functional>

#pragma once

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
};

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
};

extern TrashList trashList;

extern FrameList frameList;

extern std::shared_mutex frameListMutex;
extern std::shared_mutex trashListMutex;

extern std::atomic<bool> isStandby;
extern std::atomic<bool> isRun;
extern std::atomic<bool> isFull;
extern std::atomic<bool> isWarning;
extern std::atomic<bool> isWarned;

extern Camera camera;
extern Serial serial;
extern cv::VideoCapture testVideo;
extern cv::VideoCapture displayVideo;
extern int rawW;
extern int rawH;

void init(const std::string &DisplayVideoPath, const std::string &TtyName, const speed_t &BaudRate);
void initTest(const std::string &DisplayVideoPath, const std::string &TtyName, const speed_t &BaudRate,
              const std::string &TestVideoPath);
void fetchImg();
void fetchTestImg();
void classify(const char *InputName, const char *OutputName, const std::string &EngineSavePath,
              const std::string &ClassSavePath, const float &nms_limit, const float &conf_limit);
void match(const float &MatchIouLimit, const float &MatchDistanceLimit);
void message();
void display();
void run();
void deinit();
