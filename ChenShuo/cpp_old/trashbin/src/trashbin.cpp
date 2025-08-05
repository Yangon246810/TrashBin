#include "trashbin.hpp"
#include <opencv2/freetype.hpp>
#include <chrono>

TrashBin::TrashBin(const std::string &param_file)
{
    cv::FileStorage params(param_file, cv::FileStorage::READ);
    if (params.isOpened())
    {
        // 相机相关参数
        readParam(params["RawX"], RawX);
        readParam(params["RawY"], RawY);
        readParam(params["RawW"], RawW);
        readParam(params["RawH"], RawH);
        readParam(params["ExposureTime"], ExposureTime);
        readParam(params["Gain"], Gain);
        readParam(params["Gamma"], Gamma);
        // 识别相关参数
        readParam(params["nmsLimit"], nmsLimit);
        readParam(params["confLimit"], confLimit);
        readParam(params["minResultArea"], minResultArea);
        readParam(params["maxResultArea"], maxResultArea);
        // 模式匹配参数
        readParam(params["multiTrashTimesTh"], multiTrashTimesTh);
        readParam(params["singleTrashTimesTh"], singleTrashTimesTh);
        readParam(params["noTrashTimesTh"], noTrashTimesTh);
        // 匹配相关参数
        readParam(params["MatchIouLimit"], MatchIouLimit);
        readParam(params["MatchDistanceLimit"], MatchDistanceLimit);
        readParam(params["MatchMaxAreaPro"], MatchMaxAreaPro);
        readParam(params["MatchMinAreaPro"], MatchMinAreaPro);
        // 决策相关参数
        // 可发送
        readParam(params["SendValidResultNum"], SendValidResultNum);
        readParam(params["SendDurationK"], SendDurationK);
        readParam(params["SendDurationB;"], SendDurationB);
        // 已完成
        // readParam(params["LostBoundaryPos"], LostBoundaryPos);
        // padding长度
        readParam(params["SingleModePaddingDis"], SingleModePaddingDis);
        readParam(params["MultiModePaddingDis"], MultiModePaddingDis);
        // 已消失
        readParam(params["SingleModeMaxLostNum"], SingleModeMaxLostNum);
        readParam(params["MultiModeMaxLostNum"], MultiModeMaxLostNum);
    }
    isStandby.store(true, std::memory_order_release);
    mode.store(0, std::memory_order_release);
    lastMode.store(0, std::memory_order_release);
    isRun.store(false, std::memory_order_release);
    isFull.store(false, std::memory_order_release);
    isCameraInit.store(false, std::memory_order_release);
    isSerialInit.store(false, std::memory_order_release);
    isClassifierInit.store(false, std::memory_order_release);
    isDisplayerInit.store(false, std::memory_order_release);

#ifdef TRASHBIN_DEBUG
    std::cout << "初始化成功" << std::endl;
#endif
}

void TrashBin::fetchImg()
{
    // cv::Mat lut(1, 256, CV_8UC1);
    // for (int i = 0; i < 256; i++)
    // {
    //     lut.at<uchar>(i) = cv::saturate_cast<uchar>(i * 1.15);
    // }

    auto camera = new Camera();
    while (!camera->open())
    {
        CAMERA_WARNING("相机打开失败");
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    camera->setGamma(Gamma);
    camera->setExposureTime(ExposureTime);
    camera->setGain(Gain);
    // camera->getWidth(RawW);
    // camera->getHeight(RawH);
    camera->start();
    cv::Mat fetch_img;
    int frame_idx = 0;
    isCameraInit.store(true, std::memory_order_release);
    while (!isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    while (isRun.load(std::memory_order_acquire))
    {
#ifdef TRASHBIN_DEBUG
        auto start = std::chrono::high_resolution_clock::now();
#endif
        fetch_img = camera->getOneFrame();

        // cv::cvtColor(fetch_img, fetch_img, cv::COLOR_RGB2HSV);
        // std::vector<cv::Mat> hsvChannels;
        // cv::split(fetch_img, hsvChannels);
        // cv::LUT(hsvChannels[1], lut, hsvChannels[1]);
        // cv::merge(hsvChannels, fetch_img);
        // cv::cvtColor(fetch_img, fetch_img, cv::COLOR_HSV2RGB);

        auto temp = new Frame();
        temp->idx = frame_idx;
        temp->img = fetch_img.clone()(cv::Range(RawY, RawY + RawH), cv::Range(RawX, RawX + RawW));
        temp->isDisplayed = false;
        temp->isProcessed = false;
        temp->isDecided = false;
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        frameList.push_back(*temp);
        delete temp;
        lock.unlock();

        frame_idx++;
#ifdef TRASHBIN_DEBUG
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        CAMERA_INFO("采集帧" + std::to_string(frame_idx) + "所需时间（ms）：" + std::to_string(duration.count()));
#endif
        lock.lock();
        while (frameList.back().idx - frameList.front().idx >= 5)
        {
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            lock.lock();
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    camera->stop();
    camera->close();
}

void TrashBin::classify(const std::string &EngineSavePath,
                        const std::string &ClassSavePath)
{
    static int no_trash_times = 0;
    static int single_trash_times = 0;
    static int multi_trash_times = 0;
    constexpr const char *inputName = "images";
    constexpr const char *outputName = "output0";
    Classifier classifier = Classifier(inputName, outputName, RawW, RawH, EngineSavePath, ClassSavePath);
#ifdef TRASHBIN_DEBUG
    std::cout << "分类器：启动" << std::endl;
#endif
    isClassifierInit.store(true, std::memory_order_release);
    while (!isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    // 获取首帧有效帧
    std::shared_lock<std::shared_mutex> lock(frameListMutex, std::defer_lock);
    while (isRun.load(std::memory_order_acquire))
    {
        lock.lock();
        if (!frameList.empty())
        {
#ifdef TRASHBIN_DEBUG
            std::cout << "分类器：获取第一帧有效帧" << std::endl;
#endif
            break;
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    auto processed_frame = frameList.begin();
    lock.unlock();
    assert(processed_frame->idx == 0 && "分类器：获取的首个有效帧不是第一帧");

    while (isRun.load(std::memory_order_acquire))
    {
#ifdef TRASHBIN_DEBUG
        auto start = std::chrono::high_resolution_clock::now();
#endif
        // 直接分类（因为下面的阻塞已经确保了再进入循环时一定是一个还未处理分类的帧且不是空帧）
        auto raw_results = classifier.getResult(processed_frame->img, nmsLimit, confLimit);
        // 首轮过滤：过大过小都不是真垃圾
        raw_results.erase(std::remove_if(raw_results.begin(), raw_results.end(), [this](Classifier::Result x)
                                         { return x.w * x.h < minResultArea || x.w * x.h > maxResultArea 
                                            // || ((x.x + x.w / 2) > 640 - 20 || (x.x - x.w / 2) < 0 + 20 || (x.y + x.h / 2) > 640 - 20 || (x.y - x.h / 2) < 0 + 20)
                                            ; }),
                          raw_results.end());
        std::unique_lock<std::shared_mutex> lock(frameListMutex);
        cv::resize(processed_frame->img, processed_frame->img, cv::Size(640, 640));
#ifdef TRASHBIN_DEBUG
        classifier.drawResults(raw_results, processed_frame->img);
#endif
        // sort方便后面匹配用，降序排序
        std::sort(raw_results.begin(), raw_results.end(), [](Classifier::Result a, Classifier::Result b)
                  { return a.x > b.x; });
        processed_frame->isProcessed = true;
        processed_frame->results = raw_results;
        lock.unlock();
        // 模式切换判断，三个times值只有一个有效，其他全为0
        if (raw_results.size() > 1)
        {
            multi_trash_times++;
            no_trash_times = single_trash_times = 0;
            std::cout << "multi_trash_times = " << multi_trash_times << std::endl;
        }
        else if (raw_results.size() == 1)
        {
            single_trash_times++;
            no_trash_times = multi_trash_times = 0;
            std::cout << "single_trash_times = " << single_trash_times << std::endl;
        }
        else if (raw_results.size() == 0)
        {
            no_trash_times++;
            single_trash_times = multi_trash_times = 0;
            std::cout << "no_trash_times = " << no_trash_times << std::endl;
        }
        if (multi_trash_times >= multiTrashTimesTh && mode.load(std::memory_order_acquire) != 2)
        {
            no_trash_times = single_trash_times = multi_trash_times = 0;
            assert(!processed_frame->results.empty() && "没有成功将结果写入帧");
            mode.store(2, std::memory_order_release);
            isStandby.store(false, std::memory_order_release);
        }
        if (single_trash_times >= singleTrashTimesTh && mode.load(std::memory_order_acquire) != 1)
        {
            no_trash_times = single_trash_times = multi_trash_times = 0;
            assert(!processed_frame->results.empty() && "没有成功将结果写入帧");
            mode.store(1, std::memory_order_release);
            isStandby.store(false, std::memory_order_release);
        }
        if (no_trash_times >= noTrashTimesTh && mode.load(std::memory_order_acquire) != 0)
        {
            no_trash_times = single_trash_times = multi_trash_times = 0;
            mode.store(0, std::memory_order_release);
        }
#ifdef TRASHBIN_DEBUG
        if (raw_results.size() > 1)
            std::cout << "帧" << processed_frame->idx << "完成一次分类，多垃圾，取消待机" << std::endl;
        if (raw_results.size() == 1)
            std::cout << "帧" << processed_frame->idx << "完成一次分类，单垃圾，取消待机" << std::endl;
        if (raw_results.size() == 0)
            std::cout << "帧" << processed_frame->idx << "完成一次分类，无垃圾" << std::endl;
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "分类一帧所需时间（us）：" + std::to_string(duration.count()) << std::endl;
#endif
        // 如果没有下一帧有效帧，卡死，1ms检查一次
        while (isRun.load(std::memory_order_acquire))
        {
            std::shared_lock<std::shared_mutex> lock(frameListMutex);
            // 直到出现下一帧有效帧，跳出循环
            if (std::next(processed_frame) != frameList.end())
            {
                ++processed_frame;
                lock.unlock();
                break;
            }
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    classifier.~Classifier();
}

void TrashBin::match()
{
#ifdef TRASHBIN_DEBUG
    std::cout << "匹配器：启动" << std::endl;
#endif
    while (!isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    std::shared_lock<std::shared_mutex> lock(frameListMutex, std::defer_lock);
    // 获得第一个有效且已分类处理的帧
    while (isRun.load(std::memory_order_acquire))
    {
        lock.lock();
        if (!frameList.empty())
        {
            if (frameList.front().isProcessed)
            {

#ifdef TRASHBIN_DEBUG
                std::cout << "匹配器：获取第一帧有效帧" << std::endl;
#endif
                break;
            }
        }
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    auto processed_frame = frameList.begin();
    lock.unlock();
    while (isRun.load(std::memory_order_acquire))
    {
#ifdef TRASHBIN_DEBUG
        auto start = std::chrono::high_resolution_clock::now();
#endif
        // ————————————————————————————————————————————匹配————————————————————————————————————————————
        // 有垃圾才匹配
        if (!processed_frame->results.empty())
        {
#ifdef TRASHBIN_DEBUG
            std::cout << "匹配器：帧" << processed_frame->idx << "匹配垃圾中" << std::endl;
#endif
            // 如果垃圾链表为空：初始化
            if (trashList.empty())
            {
                for (auto result : processed_frame->results)
                {
                    Trash *temp = new Trash();
                    temp->result.push_back(result);
                    temp->c = result.id;
                    temp->canSend = false;
                    temp->isSend = false;
                    temp->isLost = false;
                    temp->isFinish = false;
                    temp->sentFinish = false;
                    temp->isUpdate = true;
                    temp->lostNum = 0;
                    temp->validResultSize = 1;
                    temp->idx = trashList.empty() ? trashList.back().idx + 1 : 0;
                    std::unique_lock<std::shared_mutex> lock(frameListMutex);
                    trashList.push_back(*temp);
                    delete temp;
                    lock.unlock();
#ifdef TRASHBIN_DEBUG
                    std::cout << "初始化垃圾链表，匹配器：新增一个垃圾 序号 " << temp->idx << " 类别 " << temp->c << std::endl;
#endif
                }
            }
            // 如果不为空：直接配对，降序排序，所以先排已经在队列内的，再排没在队列内的
            else
            {
                for (auto result : processed_frame->results)
                {
                    // 新改的逻辑会自动填充假垃圾，应该不会再出现在后面的垃圾列表被误匹配的状况了
                    // 重新置零
                    bool is_matched = false;
                    std::unique_lock<std::shared_mutex> lock(trashListMutex);
                    // 轮询到已经没有上一项，如果找到匹配项
                    for (auto to_match_trash = trashList.rbegin(); to_match_trash != trashList.rend(); ++to_match_trash)
                    {
                        // 没有消失也没有更新
                        if (!to_match_trash->isUpdate && (!to_match_trash->isLost && !to_match_trash->isFinish))
                        {
                            assert(!to_match_trash->result.empty() && "要匹配的垃圾数据为空");
                            auto area_pro = to_match_trash->result.back().w * to_match_trash->result.back().h / (result.w * result.h);
                            auto temp_iou = Classifier::iou(to_match_trash->result.back(), result);
                            auto temp_dis = std::pow(std::pow((to_match_trash->result.back().x - result.x), 2) + std::pow((to_match_trash->result.back().y - result.y), 2), 0.5);
                            // 已经跟丢的垃圾（理论上可以不用上这个判断，但是对padding的控制有高要求，只能说padding的意义就是让更多垃圾倾向于条件2判断，而不是条件1，意义不大，所以先注释）
                            // bool condition1 = to_match_trash->isLost && to_match_trash->result.back().x <= result.x + MatchFrontDistance &&
                            //                   area_pro <= MatchMaxAreaPro && area_pro >= MatchMinAreaPro;
                            // 正常的垃圾
                            bool condition = temp_iou >= MatchIouLimit &&
                                             temp_dis <= MatchDistanceLimit &&
                                             area_pro <= MatchMaxAreaPro && area_pro >= MatchMinAreaPro;
                            if (condition)
                            {
                                to_match_trash->result.push_back(result);
                                to_match_trash->isUpdate = true;
                                to_match_trash->lostNum = 0;
                                is_matched = true;
                                break;
                            }
                        }
                    }
                    lock.unlock();
                    // 如果找不到匹配项
                    if (!is_matched)
                    {
                        Trash *temp = new Trash();
                        temp->c = result.id;
                        temp->canSend = false;
                        temp->isSend = false;
                        temp->isLost = false;
                        temp->isFinish = false;
                        temp->sentFinish = false;
                        temp->isUpdate = true;
                        temp->lostNum = 0;
                        temp->validResultSize = 1;
                        temp->result.push_back(result);
                        lock.lock();
                        temp->idx = trashList.back().idx + 1;
                        trashList.push_back(*temp);
                        delete temp;
                        lock.unlock();
#ifdef TRASHBIN_DEBUG
                        std::cout << "匹配器：帧" << processed_frame->idx << "找不到匹配项，新增一个垃圾 序号 " << temp->idx << " 类别 " << temp->c << std::endl;
#endif
                    }
                }
            }
        }
        else
        {
#ifdef TRASHBIN_DEBUG
            std::cout << "匹配器：帧" << processed_frame->idx << "无检测结果" << std::endl;
#endif
        }
        // ————————————————————————————————————————————决策————————————————————————————————————————————
        // 垃圾链表
        std::unique_lock<std::shared_mutex> lock1(trashListMutex);
        for (auto to_decide_trash = trashList.begin(); to_decide_trash != trashList.end(); ++to_decide_trash)
        {
            // 有更新的
            if (to_decide_trash->isUpdate)
            {
                to_decide_trash->lostNum = 0;
                to_decide_trash->isUpdate = false;
                // 每更新一次，计算最大可能的类别
                std::map<int, int> freq_map;
                for (auto result : to_decide_trash->result)
                {
                    freq_map[result.id]++;
                }
                int max_freq_c = -1;
                int max_freq = 0;
                for (auto pair : freq_map)
                {
                    if (pair.second > max_freq && pair.first != -1)
                    {
                        max_freq_c = pair.first;
                        max_freq = pair.second;
                    }
                }
                to_decide_trash->c = max_freq_c;
                to_decide_trash->validResultSize++;
                to_decide_trash->lastValidTrash = to_decide_trash->result.back();
                assert(to_decide_trash->result.back().id != -1 && "更新后最新结果不为有效结果！");
            }
            else
            {
                to_decide_trash->lostNum++;
                // 通过lostNum位来判断垃圾的消失帧数，未消失的垃圾，padding填充
                if (!to_decide_trash->isLost && !to_decide_trash->isFinish)
                {
                    auto padding = to_decide_trash->result.back();
                    padding.id = -1;
                    padding.conf = 0;
                    // if (mode.load(std::memory_order_acquire) != 2)
                    //     padding.x += SingleModePaddingDis;
                    // if (mode.load(std::memory_order_acquire) == 2)
                    //     padding.x += MultiModePaddingDis;
                    to_decide_trash->result.push_back(padding);
                }
            }
            // 识别不到太多次数，判已经跟丢的
            if ((mode.load(std::memory_order_acquire) != 2 &&
                 to_decide_trash->lostNum > SingleModeMaxLostNum) ||
                (mode.load(std::memory_order_acquire) == 2 &&
                 to_decide_trash->lostNum > MultiModeMaxLostNum))
            {
                to_decide_trash->isLost = true;
            }
            // 垃圾有效垃圾数超过SendValidResultNum，判为可以发送
            if (!to_decide_trash->canSend && to_decide_trash->validResultSize > SendValidResultNum)
                to_decide_trash->canSend = true;
            // 已经发送，且超过垃圾滚下去的时间，判为已经完成
            auto now = std::chrono::system_clock::now();
            if (!to_decide_trash->isFinish && to_decide_trash->isSend)
            {
                to_decide_trash->sendStamp--;
                if (to_decide_trash->sendStamp == 0)
                    to_decide_trash->isFinish = true;
            }
            // 已经通过padding填到一定位置，且已经完成，判为已经消失
            // if (to_decide_trash->isFinish)
            // {
            //     to_decide_trash->isVanish = true;
            // }
        }
        lock1.unlock();
        // 帧链表
        std::unique_lock<std::shared_mutex> lock2(frameListMutex);

        while (true)
        {
            if (std::next(processed_frame) != frameList.end())
            {
                if (std::next(processed_frame)->isProcessed)
                {
                    // 防止决策器删掉在决策的图片导致指针悬挂
                    processed_frame->isDecided = true;
                    ++processed_frame;
                    lock2.unlock();
                    break;
                }
            }
            else
            {
                auto to_decide_frame = frameList.begin();
                if (to_decide_frame->isDisplayed && to_decide_frame->isDecided)
                {
                    assert(to_decide_frame->isProcessed && "已经展示的图片还未分类，不能pop");
#ifdef TRASHBIN_DEBUG
                    std::cout << "匹配、决策删除:" + std::to_string(to_decide_frame->idx) << std::endl;
#endif
                    frameList.pop_front();
                }
            }
            lock2.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            lock2.lock();
        }

#ifdef TRASHBIN_DEBUG
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "匹配、决策一帧所需时间（us）：" + std::to_string(duration.count()) << std::endl;
#endif
    }
}

void TrashBin::message(const std::string &TtyName, const speed_t &BaudRate)
{
    Serial serial;
    do
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    } while (!serial.init(TtyName, BaudRate));
    char receive[1];
    Trash *finished_trash;
    int send_num = 0;
#ifdef TRASHBIN_DEBUG
    SERIAL_INFO("串口：启动");
#endif
    isSerialInit.store(true, std::memory_order_release);
    while (!(isCameraInit.load(std::memory_order_acquire) && isSerialInit.load(std::memory_order_acquire) &&
             isClassifierInit.load(std::memory_order_acquire) && isDisplayerInit.load(std::memory_order_acquire)))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    serial.blockSendStr(READY, 1, std::chrono::milliseconds(1000));
    isRun.store(true, std::memory_order_release);
    while (isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        // 读
        serial.receiveData(receive, 1);

        if (!memcmp(receive, &STOP, 1))
        {
            memset(receive, 0, sizeof(receive));
            SERIAL_INFO("收到：暂停");
            isRun.store(false, std::memory_order_release);
            break;
        }
        if (!memcmp(receive, &FULLYLOADED, 1))
        {
            memset(receive, 0, sizeof(receive));
            SERIAL_INFO("收到：满载");
            isFull.store(true, std::memory_order_release);
            continue;
        }
        if (!memcmp(receive, &UNLOADED, 1))
        {
            memset(receive, 0, sizeof(receive));
            SERIAL_INFO("收到：空载");
            isFull.store(false, std::memory_order_release);
            continue;
        }
        // 多垃圾预警
        if (mode.load(std::memory_order_acquire) == 2 && lastMode.load(std::memory_order_acquire) != 2)
        {
            SERIAL_INFO("发送：多垃圾");
            bool ret = serial.blockSendStr(WARNING, 1, std::chrono::milliseconds(1000));
            if (ret)
            {
                SERIAL_INFO("多垃圾回传成功！");
            }
            else
            {
                SERIAL_INFO("多垃圾回传失败！");
            }
            lastMode.store(mode.load(std::memory_order_acquire), std::memory_order_release);
        }
        else if (mode.load(std::memory_order_acquire) == 1 && lastMode.load(std::memory_order_acquire) != 1)
        {
            SERIAL_INFO("发送：单垃圾");
            bool ret = serial.blockSendStr(SINGLE, 1, std::chrono::milliseconds(1000));
            if (ret)
            {
                SERIAL_INFO("单垃圾回传成功！");
            }
            else
            {
                SERIAL_INFO("单垃圾回传失败！");
            }
            lastMode.store(mode.load(std::memory_order_acquire), std::memory_order_release);
        }
        else if (mode.load(std::memory_order_acquire) == 0 && lastMode.load(std::memory_order_acquire) != 0)
        {
            SERIAL_INFO("发送：返回初始状态");
            bool ret = serial.blockSendStr(FINISH, 1, std::chrono::milliseconds(1000));
            if (ret)
            {
                SERIAL_INFO("初始状态回传成功！");
            }
            else
            {
                SERIAL_INFO("初始状态回传失败！");
            }
            lastMode.store(mode.load(std::memory_order_acquire), std::memory_order_release);
        }
        std::unique_lock<std::shared_mutex> lock(trashListMutex);
        for (auto sent_trash = trashList.begin(); sent_trash != trashList.end(); ++sent_trash)
        {
            if (sent_trash->isFinish && !sent_trash->sentFinish)
            {
                if (serial.blockSendStr(std::to_string(sent_trash->sendIdx).c_str(), std::to_string(sent_trash->sendIdx).size(), std::chrono::milliseconds(500)))
                {
                    sent_trash->sentFinish = true;
                    continue;
                }
            }
            // 能发还没发的
            if (sent_trash->canSend && !sent_trash->isSend)
            {
                char ret[1];
                SERIAL_INFO("串口：发送垃圾 序号 " + std::to_string(sent_trash->idx) + " 类别 " + std::to_string(sent_trash->c));
                switch (sent_trash->c)
                {
                case 0:
                case 1:
                case 12:
                    serial.sendData(&HARMFUL, 1);
#ifdef FEEDBACK
                    while (!serial.receiveData(ret, 1))
                    {
                        SERIAL_ERROR("没有收到回传");
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    }
                    SERIAL_INFO("收到回传" + std::string(ret, 1));
                    if (strcmp(ret, HARMFUL))
                        serial.blockSendStr(ERROR, 1, std::chrono::milliseconds(1000));
                    else
#endif
                    {
                        sent_trash->isSend = true;
                        sent_trash->sendIdx = send_num;
                        // 获取当前时间点（系统时钟）
                        auto last = sent_trash->result.back();
                        sent_trash->sendStamp = SendDurationK * (640 - (last.x - last.w / 2)) + SendDurationB;
                        send_num++;
                    }
                    break;
                case 4:
                case 5:
                case 6:
                case 17:
                    serial.sendData(&KITCHEN, 1);
#ifdef FEEDBACK
                    while (!serial.receiveData(ret, 1))
                    {
                        SERIAL_ERROR("没有收到回传");
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    }
                    SERIAL_INFO("收到回传" + std::string(ret, 1));
                    if (strcmp(ret, KITCHEN))
                        serial.blockSendStr(ERROR, 1, std::chrono::milliseconds(1000));
                    else
#endif
                    {
                        sent_trash->isSend = true;
                        sent_trash->sendIdx = send_num;
                        // 获取当前时间点（系统时钟）
                        auto last = sent_trash->result.back();
                        sent_trash->sendStamp = SendDurationK * (640 - (last.x - last.w / 2)) + SendDurationB;
                        send_num++;
                    }
                    break;
                case 7:
                case 8:
                case 10:
                case 15:
                case 16:
                    serial.sendData(&OTHER, 1);
#ifdef FEEDBACK
                    while (!serial.receiveData(ret, 1))
                    {
                        SERIAL_ERROR("没有收到回传");
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    }
                    SERIAL_INFO("收到回传" + std::string(ret, 1));
                    if (strcmp(ret, OTHER))
                        serial.blockSendStr(ERROR, 1, std::chrono::milliseconds(1000));
                    else
#endif
                    {
                        sent_trash->isSend = true;
                        sent_trash->sendIdx = send_num;
                        // 获取当前时间点（系统时钟）
                        auto last = sent_trash->result.back();
                        sent_trash->sendStamp = SendDurationK * (640 - (last.x - last.w / 2)) + SendDurationB;
                        send_num++;
                    }
                    break;
                case 2:
                case 3:
                case 9:
                case 11:
                case 13:
                case 14:
                case 18:
                case 19:
                case 20:
                    serial.sendData(&RECYCLABLE, 1);
#ifdef FEEDBACK
                    while (!serial.receiveData(ret, 1))
                    {
                        SERIAL_ERROR("没有收到回传");
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    }
                    SERIAL_INFO("收到回传" + std::string(ret, 1));
                    if (strcmp(ret, RECYCLABLE))
                        serial.blockSendStr(ERROR, 1, std::chrono::milliseconds(1000));
                    else
#endif
                    {
                        sent_trash->isSend = true;
                        sent_trash->sendIdx = send_num;
                        // 获取当前时间点（系统时钟）
                        auto last = sent_trash->result.back();
                        sent_trash->sendStamp = SendDurationK * (640 - (last.x - last.w / 2)) + SendDurationB;
                        send_num++;
                    }
                    break;
                default:
                    break;
                }
            }
#ifdef TRASHBIN_DEBUG
            else
            {
                SERIAL_INFO("串口：检测不到可发送的垃圾");
            }
#endif
        }
        lock.unlock();
    }
    serial.deinit();
}

void TrashBin::display(const std::string &DisplayVideoPath)
{
    Frame *displaying_frame = new Frame();
    cv::Mat result_img;
    cv::VideoCapture displayVideo(DisplayVideoPath);
    int w = displayVideo.get(cv::CAP_PROP_FRAME_WIDTH);
    int h = displayVideo.get(cv::CAP_PROP_FRAME_HEIGHT);
    if (!displayVideo.isOpened())
    {
        std::cerr << "显示器：打开宣传视频失败" << std::endl;
    }
    auto fps = displayVideo.get(cv::CAP_PROP_FPS);
    // 中文排头
    std::string title = "序号 垃圾种类 数量 分类结果";

    int fontHeight = 20;
    int thickness = -1;
    int linestyle = 8;
    int baseline = 0;
    if (thickness > 0)
        baseline += thickness;

    cv::Ptr<cv::freetype::FreeType2> ft2 = cv::freetype::createFreeType2();
    ft2->loadFontData("/usr/share/fonts/truetype/arphic/uming.ttc", 0);
#ifdef TRASHBIN_DEBUG
    std::cout << "显示器：启动" << std::endl;
#endif
    isDisplayerInit.store(true, std::memory_order_release);
    while (!isRun.load(std::memory_order_acquire))
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
#ifdef TRASHBIN_DEBUG
    auto start = std::chrono::high_resolution_clock::now();
#endif
    while (isRun.load(std::memory_order_acquire))
    {
        cv::Mat data_img(640, 300, CV_8UC3, cv::Scalar(255, 255, 255));
        if (isStandby.load(std::memory_order_acquire))
        {
            cv::Mat frame;
            while (isStandby.load(std::memory_order_acquire))
            {
                displayVideo >> frame;
#ifdef TRASHBIN_DEBUG
                // std::cout << "显示器：待机模式" << std::endl;
#endif
                if (frame.empty())
                {
                    displayVideo.set(cv::CAP_PROP_POS_FRAMES, 0);
                    break;
                }
                // #ifdef TRASHBIN_NDEBUG
                //                 cv::resize(frame, frame, cv::Size(1280, 720));
                // #endif
                if (isFull.load(std::memory_order_acquire))
                    ft2->putText(frame, "已满载", cv::Point(10, 30), fontHeight,
                                 cv::Scalar(0, 255, 255), thickness, linestyle, true);
                cv::imshow("display", frame);
                cv::waitKey(int(1000.f / fps));
                std::shared_lock<std::shared_mutex> lock1(frameListMutex, std::defer_lock);
                // 确保获得有效尾帧
                while (frameList.empty())
                {
                    lock1.unlock();
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    lock1.lock();
                }
                lock1.lock();
                for (auto discarded_frame = frameList.rbegin(); discarded_frame != frameList.rend(); ++discarded_frame)
                {
                    // 获得最后的已处理帧
                    if (discarded_frame->isProcessed)
                    {
                        // 确保前面全部置了isDisplayed，但自身先不置，以免第二次取还是只有这一帧已处理，又需要再取这一帧显示（在待机模式虽然不会，但也姑且这么写）
                        // 确保不是第一帧（有上一帧）
                        if (std::next(discarded_frame) != frameList.rend())
                        {
                            // 跳过这一帧
                            discarded_frame = std::next(discarded_frame);
                            while (!discarded_frame->isDisplayed)
                            {
                                discarded_frame->isDisplayed = true;
                                discarded_frame = std::next(discarded_frame);
                                if (discarded_frame == frameList.rend())
                                    break;
                            }
                        }
                        break;
                    }
                }
                lock1.unlock();
            }
        }
        else
        {
            cv::Mat raw_img;
            int displaying_idx = 0;
            std::shared_lock<std::shared_mutex> lock1(frameListMutex, std::defer_lock);
            lock1.lock();
            // 确保获得有效尾帧
            while (frameList.empty())
            {
                lock1.unlock();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                lock1.lock();
            }
            for (auto discarded_frame = frameList.rbegin(); discarded_frame != frameList.rend(); ++discarded_frame)
            {
                // 获得最后的已处理帧
                if (discarded_frame->isProcessed)
                {
                    displaying_frame = &(*discarded_frame);
                    raw_img = discarded_frame->img;
                    displaying_idx = discarded_frame->idx;

                    // 确保前面全部置了isDisplayed，但自身先不置，以免第二次取还是只有这一帧已处理，又需要再取这一帧显示
                    // 确保不是第一帧（有上一帧）
                    if (std::next(discarded_frame) != frameList.rend())
                    {
                        // 跳过这一帧
                        discarded_frame = std::next(discarded_frame);
                        while (!discarded_frame->isDisplayed)
                        {
                            discarded_frame->isDisplayed = true;
                            discarded_frame = std::next(discarded_frame);
                            if (discarded_frame == frameList.rend())
                                break;
                        }
                    }
                    break;
                }
            }
            lock1.unlock();
            // 比较粗暴的写法，每一次都全部重写

            int start_row = 60;

            ft2->putText(data_img, title, cv::Point(10, 20), fontHeight,
                         cv::Scalar(0, 0, 0), thickness, linestyle, true);

            int i = 0;
            std::shared_lock<std::shared_mutex> lock2(trashListMutex);
            for (auto processed_trash = trashList.rbegin(); processed_trash != trashList.rend(); ++processed_trash)
            {
                if (start_row + i * 30 > 1080)
                    break;
                if (processed_trash->isSend)
                {
                    std::string c_string;
#ifndef TRASHBIN_DEBUG
                    //"序号 垃圾种类 数量 分类结果"
                    switch (processed_trash->c)
                    {
                    case 0:
                    case 1:
                    case 12:
                        c_string = "有害垃圾  ";
                        break;
                    case 4:
                    case 5:
                    case 6:
                    case 17:
                        c_string = "厨余垃圾  ";
                        break;
                    case 7:
                    case 8:
                    case 10:
                    case 15:
                    case 16:
                        c_string = "其他垃圾  ";
                        break;
                    case 2:
                    case 3:
                    case 9:
                    case 11:
                    case 13:
                    case 14:
                    case 18:
                    case 19:
                    case 20:
                        c_string = "可回收垃圾";
                        break;
                    default:
                        break;
                    }
#endif
#ifdef TRASHBIN_DEBUG
                    //"序号 垃圾种类 数量 分类结果"
                    switch (processed_trash->c)
                    {
                    case 0:
                        c_string = "电池      ";
                        break;
                    case 1:
                        c_string = "药        ";
                        break;
                    case 2:
                        c_string = "塑料瓶    ";
                        break;
                    case 3:
                        c_string = "金属瓶    ";
                        break;
                    case 4:
                        c_string = "土豆      ";
                        break;
                    case 5:
                        c_string = "胡萝卜    ";
                        break;
                    case 6:
                        c_string = "白萝卜    ";
                        break;
                    case 7:
                        c_string = "砖头      ";
                        break;
                    case 8:
                        c_string = "鹅卵石    ";
                        break;
                    case 9:
                        c_string = "纸杯      ";
                        break;
                    case 10:
                        c_string = "瓷片      ";
                        break;
                    case 11:
                        c_string = "药瓶      ";
                        break;
                    case 12:
                        c_string = "药盒      ";
                        break;
                    case 13:
                        c_string = "木块      ";
                        break;
                    case 14:
                        c_string = "玻璃      ";
                        break;
                    case 15:
                        c_string = "塑料袋    ";
                        break;
                    case 16:
                        c_string = "纸巾      ";
                        break;
                    case 17:
                        c_string = "蔬菜      ";
                        break;
                    case 18:
                        c_string = "瓦楞纸    ";
                        break;
                    case 19:
                        c_string = "纸张      ";
                        break;
                    case 20:
                        c_string = "棉花泡沫   ";
                        break;
                    default:
                        break;
                    }
#endif
                    std::string text = std::to_string(processed_trash->sendIdx) + "   " + c_string + " 1   " +
                                       (processed_trash->isFinish ? "OK!" : " ");
                    ft2->putText(data_img, text, cv::Point(10, start_row + i * 30), fontHeight,
                                 cv::Scalar(0, 0, 0), thickness, linestyle, true);
                    i++;
                }
            }
            lock2.unlock();
            if (isFull.load(std::memory_order_acquire))
                ft2->putText(raw_img, "已满载", cv::Point(10, 620), fontHeight,
                             cv::Scalar(0, 255, 255), thickness, linestyle, true);
            cv::hconcat(std::vector<cv::Mat>{raw_img, data_img}, result_img);
#ifdef TRASHBIN_DEBUG
            std::cout << "显示器：正常模式 显示帧数： " << displaying_idx << std::endl;
            cv::putText(result_img, std::to_string(displaying_idx), cv::Point(20, 20), 1, 1, cv::Scalar(255, 255, 255));
#endif
            // #ifdef TRASHBIN_NDEBUG
            //             cv::resize(result_img, result_img, cv::Size(1280, 720));
            // #endif
            cv::imshow("display", result_img);
            cv::waitKey(10);
            // std::this_thread::sleep_for(std::chrono::milliseconds(10));
#ifdef SHOW_DETAILS
            show();
#endif
            displaying_frame->isDisplayed;
#ifdef TRASHBIN_DEBUG
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            std::cout << "显示一帧所需时间（ms）：" << std::to_string(duration.count()) << std::endl;
            start = end;
#endif
        }
    }
    displayVideo.release();
}

void TrashBin::run()
{
    auto tty_names = Serial::autoSearch();
    std::thread thread_classify(std::bind(&TrashBin::classify, this, std::placeholders::_1, std::placeholders::_2),
                                "./src/model.engine",
                                "./src/labels.txt");
    std::thread thread_fetchImg(std::bind(&TrashBin::fetchImg, this));
    std::thread thread_match(std::bind(&TrashBin::match, this));
    SERIAL_INFO("打开串口：" + tty_names[0]);
    std::thread thread_message(std::bind(&TrashBin::message, this, std::placeholders::_1, std::placeholders::_2), tty_names[0], B115200);
    std::thread thread_display(std::bind(&TrashBin::display, this, std::placeholders::_1),
                               "./src/standby.avi");
    thread_fetchImg.join();
    thread_classify.join();
    thread_match.join();
    thread_message.join();
    thread_display.join();
}

void TrashBin::show()
{
    cv::Mat mat(540, 1080, CV_8UC1, cv::Scalar(255));
    std::ostringstream title;
    title << std::setw(4) << std::left << "c"
          << std::setw(11) << std::left << "resultSize"
          << std::setw(11) << std::left << "validSize"
          << std::setw(4) << std::left << "idx"
          << std::setw(8) << std::left << "sendIdx"
          << std::setw(8) << std::left << "isLost"
          << std::setw(8) << std::left << "lostNum"
          << std::setw(8) << std::left << "isUpdate"
          << std::setw(8) << std::left << "canSend"
          << std::setw(8) << std::left << "isSend"
          << std::setw(8) << std::left << "isFinish"
          << std::setw(8) << std::left << "sentFinish";
    cv::putText(mat, title.str(), cv::Point(20, 20), 2, 0.6, cv::Scalar(0, 0, 0));
    if (!trashList.empty())
    {
        auto start_line = 40;
        for (auto it = trashList.rbegin(); it != trashList.rend(); ++it)
        {
            std::ostringstream show_text;
            show_text << std::setw(4) << std::left << it->c
                      << std::setw(11) << std::left << it->result.size()
                      << std::setw(11) << std::left << it->validResultSize
                      << std::setw(4) << std::left << it->idx
                      << std::setw(8) << std::left << it->sendIdx
                      << std::setw(8) << std::left << it->isLost
                      << std::setw(8) << std::left << it->lostNum
                      << std::setw(8) << std::left << it->isUpdate
                      << std::setw(8) << std::left << it->canSend
                      << std::setw(8) << std::left << it->isSend
                      << std::setw(8) << std::left << it->isFinish
                      << std::setw(8) << std::left << it->sentFinish;
            cv::putText(mat, show_text.str(), cv::Point(20, start_line), 2, 0.6, cv::Scalar(0, 0, 0));
            start_line += 25;
            if (start_line > 1080)
                break;
        }
    }
    cv::imshow("trash_list", mat);
}
