#include "trashbin.hpp"

TrashBin::TrashBin(const std::string &EngineSavePath,
                   const std::string &ClassSavePath, const speed_t &BaudRate)
{
    camera = Camera();
    camera.open();
    int w, h;
    camera.getWidth(w);
    camera.getHeight(h);
    classifier = Classifier(w, h, EngineSavePath, ClassSavePath);
    serial = Serial(Serial::autoSearch()[0], BaudRate);
}

TrashBin::TrashBin(const std::string &EngineSavePath, const std::string &ClassSavePath, const speed_t &BaudRate, const std::string &TestVideoPath)
{
    cv::VideoCapture testVideo(TestVideoPath);
    cv::Mat fetch_img;
    int frame_idx = 0;
    assert(testVideo.isOpened() && "读取器：打开测试视频失败");
    classifier = Classifier(testVideo.get(cv::CAP_PROP_FRAME_WIDTH), testVideo.get(cv::CAP_PROP_FRAME_HEIGHT), EngineSavePath, ClassSavePath);
    serial = Serial(Serial::autoSearch()[0], BaudRate);
}

void TrashBin::fetchImg()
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
        temp->hasDisplay = false;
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

void TrashBin::fetchTestImg()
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
        temp->hasDisplay = false;
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        frameList.append(temp);
        lock.unlock();
        frame_idx++;
#ifndef NDEBUG
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "读取一帧所需时间（us）：" + std::to_string(duration.count()) << std::endl;
#endif
    }
    testVideo.release();
}

void TrashBin::classify(const char *InputName, const char *OutputName, const float &nms_limit, const float &conf_limit)
{
    classifier.init(InputName, OutputName);
    Frame *processed_frame;
    // 获取首帧有效帧
    while (isRun.load(std::memory_order_acquire))
    {
        std::shared_lock<std::shared_mutex> lock(frameListMutex);
        if (frameList.getHead())
        {
            processed_frame = frameList.getHead();
            lock.unlock();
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
        processed_frame->results = raw_results;
        lock.unlock();
        // 如果出现多垃圾现象，置标志位
        isWarned.store(isWarning.load(std::memory_order_acquire), std::memory_order_release);
        if (raw_results.size() > 1)
            isWarning.store(true, std::memory_order_release);
        else
            isWarning.store(false, std::memory_order_release);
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

void TrashBin::match(const float &MatchIouLimit, const float &MatchDistanceLimit)
{
    Frame *processed_frame;
    // 获得第一个有效且已分类处理的帧
    while (isRun.load(std::memory_order_acquire))
    {
        std::shared_lock<std::shared_mutex> lock(frameListMutex);
        if (frameList.getHead())
        {
            if (!processed_frame->results.empty())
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
        Trash *to_match_trash;
        // classify完跳出阻塞，开始match
        std::shared_lock<std::shared_mutex> lock(trashListMutex);
        to_match_trash = trashList.getTail();
        lock.unlock();
        // ————————————————————————————————————————————匹配————————————————————————————————————————————
        // 如果垃圾链表为空：初始化
        if (!to_match_trash)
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
                trashList.append(temp);
            }
            to_match_trash = trashList.getTail();
            lock.unlock();
        }
        // 如果不为空：直接配对，降序排序，所以先排已经在队列内的，再排没在队列内的
        else
        {
            for (auto result : processed_frame->results)
            {
                // 重新置零
                std::shared_lock<std::shared_mutex> lock(trashListMutex);
                to_match_trash = trashList.getTail();
                lock.unlock();
                bool is_matched = false;
                // 轮询到已消失的垃圾或已经没有上一项，如果找到匹配项
                while (!(to_match_trash->isVanish || to_match_trash->lastTrash == nullptr))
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
                    std::unique_lock<std::shared_mutex> lock(frameListMutex);
                    trashList.append(temp);
                    lock.unlock();
                }
            }
        }
        // ————————————————————————————————————————————决策————————————————————————————————————————————
        // 垃圾链表
        std::unique_lock<std::shared_mutex> lock(trashListMutex);
        Trash *to_decide_trash = trashList.getHead();
        while (to_decide_trash)
        {
            if (to_decide_trash->isFinish)
            {
                trashList.pop();
                to_decide_trash = trashList.getHead();
                continue;
            }
            if (!to_decide_trash->isUpdate)
            {
                to_decide_trash->vanishNum++;
            }
            else
            {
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
            to_decide_trash->isUpdate = false;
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
        lock.unlock();
        // 帧链表
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        Frame *to_decide_frame = frameList.getHead();
        while (to_decide_frame)
        {
            if (to_decide_frame->hasDisplay)
            {
                frameList.pop();
                to_decide_frame = frameList.getHead();
                continue;
            }
            else
            {
                break;
            }
        }
        lock.unlock();
        // 如果没有下一有效且已分类处理的帧，卡死，1ms检查一次
        while (isRun.load(std::memory_order_acquire))
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            if (processed_frame->nextFrame)
            {
                if (!processed_frame->results.empty())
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
void TrashBin::message()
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
        std::unique_lock<std::shared_mutex> lock(trashListMutex);
        sent_trash = trashList.getHead();
        while (true)
        {
            if (sent_trash->canSend and !sent_trash->isSend)
            {
                switch (sent_trash->c)
                {
                case 0:
                case 1:
                case 11:
                case 12:
                    serial.sendData(HARMFUL, 1);
                    char ret[2];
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
                    char ret[2];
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
                    char ret[2];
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
                    char ret[2];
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
            }
            else if (!sent_trash->canSend and sent_trash->nextTrash == nullptr)
            {
                break;
            }
            else
                sent_trash = sent_trash->nextTrash;
        }
        lock.unlock();
        // 多垃圾预警
        if (isWarning.load(std::memory_order_acquire) && !isWarned.load(std::memory_order_acquire))
            serial.blockSend(WARNING, 1, std::chrono::milliseconds(1000));
    }
    serial.~Serial();
}

void TrashBin::display()
{
    cv::VideoCapture video(displayVideoPath);
    if (!video.isOpened())
    {
        std::cout << "显示器：打开宣传视频失败" << std::endl;
    }

    cv::Mat result_img;
    int h;
    camera.getHeight(h);
    cv::Mat data_img = cv::Mat::ones(h, 200, CV_8UC3) * 255;
    while (isRun.load(std::memory_order_acquire))
    {
        if (isStandby.load(std::memory_order_acquire))
        {

            auto fps = video.get(cv::CAP_PROP_FPS);
            cv::Mat frame;
            while (isStandby.load(std::memory_order_acquire))
            {
                video >> frame;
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

            // 取最后一个已经有处理结果的
            std::unique_lock<std::shared_mutex> lock(frameListMutex);
            auto displaying_frame = frameList.getTail();
            // 卡死，保证有一个已经有处理结果的有效帧
            while (isRun.load(std::memory_order_acquire))
            {
                std::shared_lock<std::shared_mutex> lock(frameListMutex);
                if (frameList.getHead())
                {
                    if (!displaying_frame->results.empty())
                    {
                        displaying_frame = frameList.getHead();
                        raw_img = displaying_frame->img;
                        lock.unlock();
                        break;
                    }
                }
                lock.unlock();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            displaying_frame = frameList.getTail();
            while (displaying_frame)
            {
                if (!displaying_frame->results.empty())
                {
                    raw_img = displaying_frame->img;
                    while (!displaying_frame->hasDisplay && displaying_frame)
                    {
                        displaying_frame->hasDisplay = true;
                        displaying_frame = displaying_frame->lastFrame;
                    }
                }
                else
                {
                    displaying_frame = displaying_frame->lastFrame;
                }
            }
            lock.unlock();

            // 比较粗暴的写法，每一次都全部重写
            Trash *processed_trash = trashList.getHead();
            int start_row = 30;
            std::shared_lock<std::shared_mutex> lock(trashListMutex);
            while (processed_trash)
            {
                std::string text = std::to_string(processed_trash->idx) + " " + classifier.labels.at(processed_trash->c) + " 1 " +
                                   (processed_trash->isFinish ? "OK!" : " ");
                cv::putText(data_img, text, cv::Point(10, start_row), 1, 1, cv::Scalar(0, 0, 0));
                if (processed_trash->nextTrash)
                    processed_trash = processed_trash->nextTrash;
            }
            lock.unlock();
            if (isFull.load(std::memory_order_acquire))
                cv::putText(data_img, "已满载", cv::Point(10, 10), 1, 1, cv::Scalar(0, 0, 0));
            cv::hconcat(std::vector<cv::Mat>{raw_img, data_img}, result_img);
            cv::imshow("display", result_img);
            cv::waitKey(20);
        }
    }
    video.release();
}

TrashBin::~TrashBin()
{
    frameList.~FrameList();
    trashList.~TrashList();
}

void TrashBin::run()
{
    std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, this));
    thread_fetchImg.join();
    std::thread thread_classify(std::bind(&TrashBin::classify, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
                                "images", "output0", 0.3, 0.7);
    thread_classify.join();
    std::thread thread_match(std::bind(&TrashBin::match, this, std::placeholders::_1, std::placeholders::_2), 0.5, 500);
    thread_match.join();
    std::thread thread_message(std::bind(&TrashBin::message, this));
    thread_message.join();
    std::thread thread_display(std::bind(&TrashBin::display, this));
    thread_display.join();
}
