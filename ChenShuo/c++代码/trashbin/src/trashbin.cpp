#include "trashbin.hpp"

TrashList trashList;
FrameList frameList;

std::shared_mutex frameListMutex;
std::shared_mutex trashListMutex;

std::atomic<bool> isStandby(false);
std::atomic<bool> isRun(false);
std::atomic<bool> isFull(false);
std::atomic<bool> isWarning(false);
std::atomic<bool> isWarned(false);

Camera camera;
Serial serial;
cv::VideoCapture testVideo;
cv::VideoCapture displayVideo;

int rawW = 0; // 默认初始化为0
int rawH = 0; // 默认初始化为0

void init(const std::string &DisplayVideoPath, const std::string &TtyName, const speed_t &BaudRate)
{
    trashList = TrashList();
    frameList = FrameList();
    camera = Camera();
    camera.open();
    camera.getWidth(rawW);
    camera.getHeight(rawH);
    serial = Serial(TtyName, BaudRate);

    displayVideo = cv::VideoCapture(DisplayVideoPath);
    if (!displayVideo.isOpened())
    {
        std::cerr << "显示器：打开宣传视频失败" << std::endl;
    }
#ifndef NDEBUG
    std::cout << "初始化成功" << std::endl;
#endif
}

void initTest(const std::string &DisplayVideoPath, const std::string &TtyName, const speed_t &BaudRate,
              const std::string &TestVideoPath)
{
    testVideo = cv::VideoCapture(TestVideoPath);
    cv::Mat fetch_img;
    int frame_idx = 0;
    if (!testVideo.isOpened())
    {
        (testVideo.isOpened() && "读取器：打开测试视频失败");
    }
    rawW = testVideo.get(cv::CAP_PROP_FRAME_WIDTH);
    rawH = testVideo.get(cv::CAP_PROP_FRAME_HEIGHT);
    isStandby.store(true, std::memory_order_release);
    isWarned.store(false, std::memory_order_release);
    isWarning.store(false, std::memory_order_release);
    isRun.store(true, std::memory_order_release);
    isFull.store(false, std::memory_order_release);
    serial = Serial(TtyName, BaudRate);
    displayVideo = cv::VideoCapture(DisplayVideoPath);
    if (!displayVideo.isOpened())
    {
        std::cerr << "显示器：打开宣传视频失败" << std::endl;
    }

#ifndef NDEBUG
    std::cout << "初始化成功" << std::endl;
#endif
}

void fetchImg()
{
    camera.start();
    cv::Mat fetch_img;
    int frame_idx = 0;
    while (isRun.load(std::memory_order_acquire))
    {
#ifndef NDEBUG
        auto start = std::chrono::high_resolution_clock::now();
#endif
        fetch_img = camera.getOneFrame();
        auto temp = new Frame();
        temp->idx = frame_idx;
        temp->img = fetch_img.clone();
        temp->isDisplayed = false;
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        frameList.append(temp);
        lock.unlock();
        frame_idx++;
#ifndef NDEBUG
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        CAMERA_INFO("采集一帧所需时间（ms）：" + std::to_string(duration.count()));
#endif
    }
    camera.stop();
    camera.close();
}

void fetchTestImg()
{
    cv::Mat fetch_img;
    int frame_idx = 0;
    while (isRun.load(std::memory_order_acquire))
    {
#ifndef NDEBUG
        auto start = std::chrono::high_resolution_clock::now();
#endif
        testVideo >> fetch_img;
        if (fetch_img.empty())
            break;
        auto temp = new Frame();
        temp->idx = frame_idx;
        temp->img = fetch_img.clone();
        temp->isDisplayed = false;
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        frameList.append(temp);
        lock.unlock();
        frame_idx++;
        std::this_thread::sleep_for(std::chrono::microseconds(200));
#ifndef NDEBUG
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        if (frame_idx % 100 == 0)
            std::cout << "读取一帧所需时间（us）：" + std::to_string(duration.count()) << std::endl;
#endif
    }
    testVideo.release();
}

void classify(const char *InputName, const char *OutputName, const std::string &EngineSavePath,
              const std::string &ClassSavePath, const float &nms_limit, const float &conf_limit)
{
    Classifier classifier = Classifier(InputName, OutputName, rawW, rawH, EngineSavePath, ClassSavePath);
    Frame *processed_frame;
    // 获取首帧有效帧
    while (isRun.load(std::memory_order_acquire))
    {
        std::shared_lock<std::shared_mutex> lock(frameListMutex);
        if (frameList.getHead())
        {
            processed_frame = frameList.getHead();
            lock.unlock();
            assert(processed_frame->idx == 0 && "分类器：获取的首个有效帧不是第一帧");
#ifndef NDEBUG
            std::cout << "分类器：获取第一帧有效帧" << std::endl;
#endif
            break;
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    while (isRun.load(std::memory_order_acquire))
    {
        // 直接分类（因为下面的阻塞已经确保了再进入循环时一定是一个还未处理分类的帧且不是空帧）
        auto raw_results = classifier.getResult(processed_frame->img, nms_limit, conf_limit);
        classifier.drawResults(raw_results, processed_frame->img);
        // sort方便后面匹配用，降序排序
        std::sort(raw_results.begin(), raw_results.end(), [](Classifier::Result a, Classifier::Result b)
                  { return a.x > b.x; });
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        processed_frame->isProcessed = true;
        processed_frame->results = raw_results;
        lock.unlock();
        // 如果出现多垃圾现象，置标志位
        isWarned.store(isWarning.load(std::memory_order_acquire), std::memory_order_release);
        if (raw_results.size() > 1)
        {
            isWarning.store(true, std::memory_order_release);
            isStandby.store(false, std::memory_order_release);
#ifndef NDEBUG
            std::cout << "完成一次分类，多垃圾，取消待机" << std::endl;
#endif
        }
        else if (raw_results.size() == 1)
        {
            isWarning.store(false, std::memory_order_release);
            isStandby.store(false, std::memory_order_release);
#ifndef NDEBUG
            std::cout << "完成一次分类，单垃圾，取消待机" << std::endl;
#endif
        }
        else
        {
            isWarning.store(false, std::memory_order_release);
#ifndef NDEBUG
            std::cout << "完成一次分类，无垃圾" << std::endl;
#endif
        }
        // 如果没有下一帧有效帧，卡死，1ms检查一次
        while (isRun.load(std::memory_order_acquire))
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            // 直到出现下一帧有效帧，跳出循环
            if (processed_frame->nextFrame)
            {
                processed_frame = processed_frame->nextFrame;
                lock.unlock();
                break;
            }
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    classifier.~Classifier();
}

void match(const float &MatchIouLimit, const float &MatchDistanceLimit)
{
    Frame *processed_frame;
    // 获得第一个有效且已分类处理的帧
    while (isRun.load(std::memory_order_acquire))
    {
        std::shared_lock<std::shared_mutex> lock(frameListMutex);
        if (frameList.getHead())
        {
            if (frameList.getHead()->isProcessed)
            {
                processed_frame = frameList.getHead();
                lock.unlock();
                break;
            }
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    while (isRun.load(std::memory_order_acquire))
    {

        // ————————————————————————————————————————————匹配————————————————————————————————————————————
        // 有垃圾才匹配
        if (!processed_frame->results.empty())
        // 如果垃圾链表为空：初始化
        {
            if (!trashList.getTail())
            {
                std::unique_lock<std::shared_mutex> lock(frameListMutex);
                for (auto result : processed_frame->results)
                {
                    Trash *temp = new Trash();
                    temp->result.push_back(result);
                    temp->c = result.id;
                    temp->canSend = false;
                    temp->isSend = false;
                    temp->isVanish = false;
                    temp->isFinish = false;
                    temp->isUpdate = true;
                    temp->idx = trashList.getTail()->idx + 1;
                    trashList.append(temp);
                }
                lock.unlock();
            }
            // 如果不为空：直接配对，降序排序，所以先排已经在队列内的，再排没在队列内的
            else
            {
                Trash *to_match_trash;
                for (auto result : processed_frame->results)
                {
                    // 重新置零
                    std::shared_lock<std::shared_mutex> lock(trashListMutex);
                    to_match_trash = trashList.getTail();
                    lock.unlock();
                    bool is_matched = false;
                    // 轮询到已消失的垃圾或已经没有上一项，如果找到匹配项
                    while (!(to_match_trash->isVanish || to_match_trash == nullptr))
                    {
                        if (to_match_trash->c == result.id &&
                            (Classifier::iou(to_match_trash->result[-1], result) >= MatchIouLimit ||
                             std::pow(std::pow((to_match_trash->result[-1].x - result.x), 2) + std::pow((to_match_trash->result[-1].y - result.y), 2), 0.5) <= MatchDistanceLimit))
                        {
                            to_match_trash->result.push_back(result);
                            to_match_trash->isUpdate = true;
                            to_match_trash = to_match_trash->lastTrash;
                            is_matched = true;
                            break;
                        }
                        to_match_trash = to_match_trash->lastTrash;
                    }
                    // 如果找不到匹配项
                    if (!is_matched)
                    {
                        Trash *temp = new Trash();
                        temp->c = result.id;
                        temp->canSend = false;
                        temp->isSend = false;
                        temp->isVanish = false;
                        temp->isFinish = false;
                        temp->isUpdate = true;
                        temp->result.push_back(result);
                        std::unique_lock<std::shared_mutex> lock(trashListMutex);
                        temp->idx = trashList.getTail()->idx + 1;
                        trashList.append(temp);
                        lock.unlock();
                    }
                }
            }
        }
        // ————————————————————————————————————————————决策————————————————————————————————————————————
        // 垃圾链表
        std::unique_lock<std::shared_mutex> lock1(trashListMutex);
        Trash *to_decide_trash = trashList.getHead();
        while (to_decide_trash)
        {
            // 没有更新的
            if (!to_decide_trash->isUpdate)
            {
                to_decide_trash->vanishNum++;
            }
            // 有更新的：重置更新标志位，重置类别
            else
            {
                to_decide_trash->isUpdate = false;
                std::map<int, int> freq_map;
                for (auto result : to_decide_trash->result)
                {
                    freq_map[result.id]++;
                }
                int max_freq_c = 0;
                int max_freq = 0;
                for (auto pair : freq_map)
                {
                    if (pair.second > max_freq)
                        max_freq_c = pair.first;
                }
                to_decide_trash->c = max_freq_c;
            }
            if (to_decide_trash->vanishNum >= 20)
            {
                to_decide_trash->isVanish = true;
            }
            if (to_decide_trash->isVanish)
            {
                to_decide_trash->canSend = true;
            }
            to_decide_trash = to_decide_trash->nextTrash;
        }
        lock1.unlock();
        // 帧链表
        std::unique_lock<std::shared_mutex> lock2(frameListMutex);
        Frame *to_decide_frame = frameList.getHead();
        while (to_decide_frame)
        {
            if (to_decide_frame->isDisplayed)
            {
                assert(to_decide_frame->isProcessed && "已经展示的图片还未分类，不能pop");
                frameList.pop();
                to_decide_frame = frameList.getHead();
                continue;
            }
            else
            {
                break;
            }
        }
        lock2.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        // 如果没有下一有效且已分类处理的帧，卡死，1ms检查一次
        while (isRun.load(std::memory_order_acquire))
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            if (processed_frame->nextFrame)
            {
                if (processed_frame->nextFrame->isProcessed)
                {
                    processed_frame = processed_frame->nextFrame;
                    lock.unlock();
                    break;
                }
            }
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}
void message()
{
    char receive[2];
    Trash *finished_trash;
    Trash *sent_trash;
    while (isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        // 读
        serial.receiveData(receive, 1);
        if (std::string(receive) == STOP)
        {
            SERIAL_INFO("收到：暂停");
            isRun.store(false, std::memory_order_release);
            break;
        }
        if (std::string(receive) == FINISH)
        {
            SERIAL_INFO("收到：完成");
            std::unique_lock<std::shared_mutex> lock(trashListMutex);
            finished_trash = trashList.getHead();
            while (finished_trash)
            {
                if (!finished_trash->isFinish)
                {
                    finished_trash->isFinish = true;
                    break;
                }
                finished_trash = finished_trash->nextTrash;
            }
            lock.unlock();
            continue;
        }
        if (std::string(receive) == FULLYLOADED)
        {
            SERIAL_INFO("收到：满载");
            isFull.store(true, std::memory_order_release);
            continue;
        }
        if (std::string(receive) == UNLOADED)
        {
            SERIAL_INFO("收到：空载");
            isFull.store(false, std::memory_order_release);
            continue;
        }
        // 写
        // 可发送垃圾处理
        // 未得到第一个有效垃圾之前->阻塞，每秒读一次直到获得第一个垃圾
        if (!trashList.getHead())
        {
            while (isRun.load(std::memory_order_acquire))
            {
                std::shared_lock<std::shared_mutex> lock(trashListMutex);
                if (trashList.getHead())
                {
#ifndef NDEBUG
                    std::cout << "串口：获得第一个有效垃圾" << std::endl;
#endif
                    lock.unlock();
                    break;
                }
                lock.unlock();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
        std::unique_lock<std::shared_mutex> lock(trashListMutex);
        sent_trash = trashList.getHead();
        while (sent_trash)
        {
            // 能发还没发的
            if (sent_trash->canSend && !sent_trash->isSend)
            {
                char ret[2];
                switch (sent_trash->c)
                {
                case 0:
                case 1:
                case 11:
                case 12:
                    serial.sendData(HARMFUL, 1);

                    while (!serial.receiveData(ret, 1))
                        ;
                    if (!strcmp(ret, HARMFUL))
                        serial.blockSend(ERROR, 1, std::chrono::milliseconds(1000));
                    else
                        sent_trash->isSend = true;
                    break;
                case 4:
                case 5:
                case 6:
                    serial.sendData(KITCHEN, 1);
                    while (!serial.receiveData(ret, 1))
                        ;
                    if (!strcmp(ret, KITCHEN))
                        serial.blockSend(ERROR, 1, std::chrono::milliseconds(1000));
                    else
                        sent_trash->isSend = true;
                    break;
                case 7:
                case 8:
                case 10:
                    serial.sendData(OTHER, 1);
                    while (!serial.receiveData(ret, 1))
                        ;
                    if (!strcmp(ret, OTHER))
                        serial.blockSend(ERROR, 1, std::chrono::milliseconds(1000));
                    else
                        sent_trash->isSend = true;
                    break;
                case 2:
                case 3:
                case 9:
                    serial.sendData(RECYCLABLE, 1);
                    while (!serial.receiveData(ret, 1))
                        ;
                    if (!strcmp(ret, RECYCLABLE))
                        serial.blockSend(ERROR, 1, std::chrono::milliseconds(1000));
                    else
                        sent_trash->isSend = true;
                    break;
                default:
                    break;
                }
                SERIAL_INFO("串口：发送垃圾 序号 " + std::to_string(sent_trash->idx) + " 类别 " + std::to_string(sent_trash->c));
            }
            else
            {
                sent_trash = sent_trash->nextTrash;
#ifndef NDEBUG
                std::cout << "串口：检测不到可发送的垃圾" << std::endl;
#endif
            }
        }
        lock.unlock();
        // 多垃圾预警
        if (isWarning.load(std::memory_order_acquire) && !isWarned.load(std::memory_order_acquire))
        {
            SERIAL_INFO("发送：多垃圾预警");
            serial.blockSend(WARNING, 1, std::chrono::milliseconds(1000));
        }
    }
    serial.~Serial();
}

void display()
{

    auto fps = displayVideo.get(cv::CAP_PROP_FPS);
    cv::Mat result_img;
    int h;
    camera.getHeight(h);
    cv::Mat data_img = cv::Mat::ones(h, 300, CV_8UC3) * 255;
    while (isRun.load(std::memory_order_acquire))
    {
        if (isStandby.load(std::memory_order_acquire))
        {
            cv::Mat frame;
            while (isStandby.load(std::memory_order_acquire))
            {
                displayVideo >> frame;
                if (frame.empty())
                {
                    break;
                }
                cv::imshow("display", frame);
                cv::waitKey(int(1000.f / fps));
            }
        }
        else
        {
            cv::Mat raw_img;
            Frame *displaying_frame;
            std::shared_lock<std::shared_mutex> lock1(frameListMutex);
            displaying_frame = frameList.getTail();
            lock1.unlock();
            while (displaying_frame)
            {
                if (displaying_frame->isProcessed)
                {
                    raw_img = displaying_frame->img;
                    break;
                }
                displaying_frame = displaying_frame->lastFrame;
            }
            // 比较粗暴的写法，每一次都全部重写
            Trash *processed_trash = trashList.getHead();
            int start_row = 30;
            std::shared_lock<std::shared_mutex> lock2(trashListMutex);
            while (processed_trash)
            {
                std::string text = std::to_string(processed_trash->idx) + " " + std::to_string(processed_trash->c) + " 1 " +
                                   (processed_trash->isFinish ? "OK!" : " ");
                cv::putText(data_img, text, cv::Point(10, start_row), 1, 1, cv::Scalar(0, 0, 0));
                start_row += 20;
                processed_trash = processed_trash->nextTrash;
            }
            lock2.unlock();
            if (isFull.load(std::memory_order_acquire))
                cv::putText(data_img, "已满载", cv::Point(10, 10), 1, 1, cv::Scalar(0, 0, 0));
            cv::hconcat(std::vector<cv::Mat>{raw_img, data_img}, result_img);
            cv::imshow("display", result_img);
            cv::waitKey(20);
            displaying_frame->isDisplayed;
        }
    }
    displayVideo.release();
}

void deinit()
{
    frameList.~FrameList();
    trashList.~TrashList();
}

void run()
{
    // std::thread thread_fetchImg(std::bind(&fetchImg, this));
    // thread_fetchImg.join();
    // std::thread thread_classify(std::bind(&classify, this, std::placeholders::_1, std::placeholders::_2),
    //                             0.3, 0.7);
    // thread_classify.join();
    // std::thread thread_match(std::bind(&match, this, std::placeholders::_1, std::placeholders::_2), 0.5, 500);
    // thread_match.join();
    // std::thread thread_message(std::bind(&message, this));
    // thread_message.join();
    // std::thread thread_display(std::bind(&display, this));
    // thread_display.join();
}
