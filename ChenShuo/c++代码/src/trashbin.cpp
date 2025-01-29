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

void TrashBin::fetchImg()
{
    camera.start();
    cv::Mat fetch_img;
    int frame_idx = 0;
    while (isRun.load(std::memory_order_acquire))
    {

        fetch_img = camera.getOneFrame();
        auto temp = new Frame();
        temp->idx = frame_idx;
        temp->img = fetch_img;
        temp->hasDisplay = false;
        frameList.append(temp);
        frame_idx++;
    }
    camera.stop();
    camera.close();
}

void TrashBin::fetchTestImg()
{
    cv::VideoCapture video(testVideoPath);
    cv::Mat fetch_img;
    int frame_idx = 0;
    if (!video.isOpened())
    {
        std::cout << "读取器：打开测试视频失败" << std::endl;
    }
    while (true)
    {
        video >> fetch_img;
        if (fetch_img.empty())
            break;
        auto temp = new Frame();
        temp->idx = frame_idx;
        temp->img = fetch_img;
        temp->hasDisplay = false;
        frameList.append(temp);
        frame_idx++;
    }
}

void TrashBin::classify(const char *InputName, const char *OutputName, const float &nms_limit, const float &conf_limit)
{
    classifier.init(InputName, OutputName);
    Frame *processed_frame;
    while (true)
    {
        std::shared_lock<std::shared_mutex> lock(frameListMutex);
        if (frameList.getHead())
        {
            lock.unlock();
            break;
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    std::unique_lock<std::shared_mutex> lock(frameListMutex);
    processed_frame = frameList.getHead();
    lock.unlock();
    while (isRun.load(std::memory_order_acquire))
    {
        auto raw_results = classifier.getResult(processed_frame->img, nms_limit, conf_limit);
        classifier.drawResults(raw_results, processed_frame->img);
        // sort方便后面匹配用，升序排序
        std::sort(raw_results.begin(), raw_results.end(), [](Classifier::Result a, Classifier::Result b)
                  { return a.x < b.x; });
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        processed_frame->results = raw_results;
        lock.unlock();
        if (raw_results.size() > 1)
            isWarning.store(true, std::memory_order_release);
        else
            isWarning.store(false, std::memory_order_release);
        while (true)
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            if (processed_frame->nextFrame)
            {
                lock.unlock();
                break;
            }
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        processed_frame = processed_frame->nextFrame;
    }
}

void TrashBin::match()
{
    Frame *processed_frame;
    // 获得第一个有效帧
    while (true)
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
        // 如果未classify就阻塞
        while (true)
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            if (!processed_frame->results.empty())
            {
                lock.unlock();
                break;
            }
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        Trash *to_match_trash;
        // classify完跳出阻塞，开始match
        {
            std::shared_lock<std::shared_mutex> lock(trashListMutex);
            to_match_trash = trashList.getTail();
        }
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
                trashList.append(temp);
            }
            to_match_trash = trashList.getTail();
            lock.unlock();
        }
        else
        {
            // 如果不为空：直接配对
            for (auto result : processed_frame->results)
            {
                // 重新置零
                {
                    std::shared_lock<std::shared_mutex> lock(trashListMutex);
                    to_match_trash = trashList.getTail();
                }
                bool is_matched = false;
                // 轮询到已消失的垃圾或已经没有上一项，如果找到匹配项
                while (!(to_match_trash->isVanish || to_match_trash->lastTrash == nullptr))
                {
                    if (to_match_trash->c == result.id && Classifier::iou(to_match_trash->result[-1], result) > 0.5)
                    {
                        to_match_trash->result.push_back(result);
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
                    temp->result.push_back(result);
                    std::unique_lock<std::shared_mutex> lock(frameListMutex);
                    trashList.append(temp);
                    lock.unlock();
                }
            }
        }
        std::unique_lock<std::shared_mutex> lock(trashListMutex);
        Trash* to_decide_trash = trashList.getHead();
        while(to_decide_trash->isFinish){
            trashList.pop();
            to_decide_trash = trashList.getHead();
        }
        while (!to_decide_trash)
        {
            if (to_decide_trash->vanishNum > 10)
                to_decide_trash->isVanish = true;
            if (to_decide_trash->isVanish)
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
                to_decide_trash->canSend = true;
            }
            to_decide_trash = to_decide_trash->nextTrash;
        }
        lock.unlock();
        // 如果没有下一帧，卡死
        while (true)
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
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
                    serial.receiveData(ret, 1);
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
                    serial.receiveData(ret, 1);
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
                    serial.receiveData(ret, 1);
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
                    serial.receiveData(ret, 1);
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
        if (isWarning.load(std::memory_order_acquire))
            serial.blockSend(WARNING, 1, std::chrono::milliseconds(1000));
    }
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
            {
                std::unique_lock<std::shared_mutex> lock(frameListMutex);
                raw_img = frameList.getTail()->img;
                frameList.getTail()->hasDisplay = true;
            }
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
}

TrashBin::~TrashBin()
{
}

void TrashBin::run()
{
}
