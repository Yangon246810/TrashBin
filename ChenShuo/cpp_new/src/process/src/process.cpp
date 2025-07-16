#include "rclcpp/rclcpp.hpp"
#include "classifier.hpp"
#include "process/process.hpp"
#include "realsense2_camera_msgs/msg/rgbd.hpp"
#include "interface/msg/trash.hpp"
#include <cv_bridge/cv_bridge.h>
#include <opencv2/freetype.hpp>

// TODO: UI没写完，发给display的部分没有写，没有更新发送信息里的depth信息
//! 注意命名空间，貌似没有斜杠开头也能跑得过
ProcessNode::ProcessNode() : Node("process_node")
{
    this->declare_parameter<float>("grab_offset_x", 0.0);
    this->declare_parameter<float>("grab_offset_y", 0.0);
    float grab_offset_x, grab_offset_y;
    this->get_parameter("grab_offset_x", grab_offset_x);
    this->get_parameter("grab_offset_y", grab_offset_y);
    startPoint = std::make_pair(grab_offset_x, grab_offset_y);

    init = cv::Mat::zeros(1280, 720, CV_8UC1);
    cv::Point center_pt(center.first, center.second);
    cv::ellipse(init, center_pt, cv::Size(max_r, max_r), 0, 0, 360, cv::Scalar(255), -1);
    cv::ellipse(init, center_pt, cv::Size(min_r, min_r), 0, 0, 360, cv::Scalar(0), -1);

    displayClient = this->create_client<interface::srv::Display>("/trashbin/display/update_trash_list");
    traditionalClient = this->create_client<interface::srv::ClassifyFixed>("/trashbin/classify/traditional_service");
    NNClient = this->create_client<interface::srv::ClassifyNormal>("/trashbin/classify/nn_service");
    sendClient = this->create_client<interface::srv::Send>("/trashbin/message/send_data");
    rgbdSubscriber = this->create_subscription<realsense2_camera_msgs::msg::RGBD>(
        "rgbd", 10, [this](const realsense2_camera_msgs::msg::RGBD::SharedPtr msg)
        {
                std::unique_lock<std::mutex> rgbd_lock(rgbd_mutex, std::defer_lock);
            rgbd_lock.lock();
            received_rgb = std::make_shared<sensor_msgs::msg::Image>(msg->rgb);
            received_depth = std::make_shared<sensor_msgs::msg::Image>(msg->depth);
            rgbd_lock.unlock(); });

#ifdef UI_DEBUG
    cv::namedWindow("debug", cv::WINDOW_NORMAL);
    cv::moveWindow("debug", 100, 100);
    ft2->loadFontData("/usr/share/fonts/truetype/arphic/uming.ttc", 0);

#endif
}

Type ProcessNode::strType2charType(std::string type)
{
    if (type == "battery" ||
        type == "medicine" ||
        type == "drug_package" ||
        type == "carton")
    {
        return Type::TYPE_HARMFUL;
    }
    else if (type == "plastic_bottle" ||
             type == "cup" ||
             type == "metal" ||
             type == "timber" ||
             type == "glass" ||
             type == "plastic_bag" ||
             type == "paperbark" ||
             type == "paper")
    {
        return Type::TYPE_RECYCLABLE;
    }
    else if (type == "potato" ||
             type == "carrot" ||
             type == "daikon" ||
             type == "vegetable")
    {
        return Type::TYPE_KITCHEN;
    }
    else if (type == "brick" ||
             type == "cobblestone" ||
             type == "ceramic" ||
             type == "tissue")
    {
        return Type::TYPE_OTHER;
    }
    else{
        return Type::TYPE_UNKNOWN;
    }
}

void ProcessNode::process()
{
    int batch = 0;
    while (true)
    {
        // 等待到有垃圾出现
        while (!hasTrash())
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        // 等待到垃圾稳定不滚动
        while (!isSteady())
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
        bool all_finished = false;
        int times = 0;
        while (!all_finished)
        { // 获取几帧垃圾结果
            auto results = getOneFrameResults();
            std::vector<Trash> trashes_to_send;
            for (auto &result : results)
            {
                Type ret = inWhichGimbal(result);
                if (ret != strType2charType(result.type))
                {
                    trashes_to_send.push_back(result);
                }
            }
            // 如果全部完成，直接throw，跳出循环
            if (trashes_to_send.empty() || times >= 3)
            {
                auto send_request = std::make_shared<interface::srv::Send::Request>();
                send_request->action = static_cast<int>(Action::ACTION_THROW);
                auto send_future = sendClient->async_send_request(send_request);
                if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), send_future) == rclcpp::FutureReturnCode::SUCCESS)
                {
                    RCLCPP_INFO(this->get_logger(), "Send request succeeded.");
                }
                mask = init.clone();
                all_finished = true;
            }
            // 没有完成
            else
            {
                // 一个直接转云台
                if (results.size() == 1)
                {
                    auto send_request = std::make_shared<interface::srv::Send::Request>();
                    send_request->action = static_cast<int>(Action::ACTION_ROTATE);
                    Type now = inWhichGimbal(results.front());
                    float angle = (static_cast<char>(strType2charType(results.front().type)) - static_cast<char>(now)) * 90;
                    while (angle < -180)
                    {
                        angle += 360;
                    }
                    while (angle > 180)
                    {
                        angle -= 360;
                    }
                    send_request->direction = angle;
                    auto send_future = sendClient->async_send_request(send_request);
                    rclcpp::spin_until_future_complete(this->get_node_base_interface(), send_future);
                }
                bool same_type = false;
                char first_type = strType2charType(results.front().type);
                // 检查是否所有垃圾类型都相同
                same_type = std::all_of(results.begin(), results.end(),
                                        [first_type](const auto &req)
                                        { return strType2charType(req.type) == strType2charType(first_type); });
                // 如果全都是一个种类的垃圾：如果都没有finish，选择一个最多垃圾的格子，把其他的垃圾夹过去，转筒
                // 格子里垃圾都一样多，如果有finish的（也就是可以不需要转筒的），直接把其他垃圾都夹过去
                // 然后throw
                if (same_type)
                {
                    int recyclable_count = 0;
                    int harmful_count = 0;
                    int kitchen_count = 0;
                    int other_count = 0;

                    for (auto result : results)
                    {
                        switch (inWhichGimbal(result))
                        {
                        case Type::TYPE_RECYCLABLE:
                            recyclable_count++;
                            break;
                        case Type::TYPE_HARMFUL:
                            harmful_count++;
                            break;
                        case Type::TYPE_KITCHEN:
                            kitchen_count++;
                            break;
                        case Type::TYPE_OTHER:
                            other_count++;
                            break;
                        }
                    }
                    int max_count = std::max({recyclable_count, harmful_count, kitchen_count, other_count});
                    int type_count = 0;
                    switch (first_type)
                    {
                    case Type::TYPE_RECYCLABLE:
                        type_count = recyclable_count;
                        break;
                    case Type::TYPE_HARMFUL:
                        type_count = harmful_count;
                        break;
                    case Type::TYPE_KITCHEN:
                        type_count = kitchen_count;
                        break;
                    case Type::TYPE_OTHER:
                        type_count = other_count;
                        break;
                    }
                    if (max_count == type_count)
                    {
                        minDisGrab(trashes_to_send, startPoint);
                        // 夹完后，直接throw
                    }
                    else
                    {
                        // 找到最大选项的类
                        Type max_type;
                        if (max_count == recyclable_count)
                            max_type = Type::TYPE_RECYCLABLE;
                        else if (max_count == harmful_count)
                            max_type = Type::TYPE_HARMFUL;
                        else if (max_count == kitchen_count)
                            max_type = Type::TYPE_KITCHEN;
                        else
                            max_type = Type::TYPE_OTHER;

                        // 只保留属于最大类的垃圾，其他的加入trashes_to_send
                        std::vector<Trash> to_move;
                        for (auto &result : results)
                        {
                            if (inWhichGimbal(result) != max_type)
                            {
                                to_move.push_back(result);
                            }
                        }
                        minDisGrab(to_move, startPoint, max_type);
                        // 夹完后，直接throw
                    }
                }
                // 如果出现不同品种的垃圾，夹到相应位置，然后throw
                else
                {
                    minDisGrab(trashes_to_send, startPoint);
                }
            }
            times++;
        }
        batch++;
    }
}

bool ProcessNode::hasTrash()
{
    auto request = std::make_shared<interface::srv::ClassifyFixed::Request>();
    std::shared_lock<std::mutex> rgbd_lock(rgbd_mutex, std::defer_lock);
    while (!received_rgb && !received_depth)
    {
        rgbd_lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        continue;
    }
    request->rgb = *received_rgb;
    request->depth = *received_depth;
    rgbd_lock.unlock();
#ifdef UI_DEBUG
    cv::Mat raw_rgb_img = cv_bridge::toCvShare(received_rgb, "rgb8")->image;
    ft2->putText(debug_img, "rgb", cv::Point(20, 40), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
    cv::resize(raw_rgb_img, raw_rgb_img, cv::Size(760, 540));
    raw_rgb_img.copyTo(debug_img(cv::Rect(20, 60, raw_rgb_img.cols, raw_rgb_img.rows)));
    cv::Mat raw_depth_img = cv_bridge::toCvShare(received_rgb, "32FC1")->image;
    ft2->putText(debug_img, "depth", cv::Point(20 + 760 + 20, 40), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
    cv::resize(raw_depth_img, raw_depth_img, cv::Size(760, 540));
    raw_depth_img.copyTo(debug_img(cv::Rect(20 + 760 + 20, 60, raw_depth_img.cols, raw_depth_img.rows)));
    cv::imshow("debug", debug_img);
    cv::waitKey(1);
#endif
    auto future = traditionalClient->async_send_request(request);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) == rclcpp::FutureReturnCode::SUCCESS)
    {
        auto result = future.get();
#ifdef UI_DEBUG
        ft2->putText(debug_img, "filtered_rgb", cv::Point(20, 460), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
        cv::Mat rgb_img = cv_bridge::toCvShare(result->filtered_rgb, "mono8")->image;
        cv::resize(rgb_img, rgb_img, cv::Size(640, 360));
        rgb_img.copyTo(debug_img(cv::Rect(20, 500, rgb_img.cols, rgb_img.rows)));
        ft2->putText(debug_img, "filtered_depth", cv::Point(670, 460), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
        cv::Mat depth_img = cv_bridge::toCvShare(result->filtered_depth, "mono8")->image;
        cv::resize(depth_img, depth_img, cv::Size(640, 360));
        depth_img.copyTo(debug_img(cv::Rect(20, 500, depth_img.cols, depth_img.rows)));
        ft2->putText(debug_img, "filtered_depth", cv::Point(1320, 460), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
        cv::Mat all_img = cv_bridge::toCvShare(result->filtered_all, "mono8")->image;
        cv::resize(all_img, all_img, cv::Size(640, 360));
        all_img.copyTo(debug_img(cv::Rect(20, 500, all_img.cols, all_img.rows)));
        if (result->depth_results.empty())
            ft2->putText(debug_img, "状态:无垃圾", cv::Point(20, 20), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
        cv::imshow("debug", debug_img);
        cv::waitKey(1);
#endif
        return !result->depth_results.empty();
    }
    return false;
}

bool ProcessNode::isSteady()
{
#ifdef UI_DEBUG
    ft2->putText(debug_img, "状态:不稳定", cv::Point(20, 20), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
    cv::imshow("debug", debug_img);
    cv::waitKey(1);
#endif
    static bool is_first = true;
    static auto last_results = std::vector<interface::msg::Trash>();
    std::vector<interface::msg::Trash> results;
    bool ret;

    auto request = std::make_shared<interface::srv::ClassifyFixed::Request>();
    std::shared_lock<std::mutex> rgbd_lock(rgbd_mutex, std::defer_lock);
    while (!received_rgb || !received_depth)
    {
        rgbd_lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        continue;
    }
    request->rgb = *received_rgb;
    request->depth = *received_depth;
    rgbd_lock.unlock();
#ifdef UI_DEBUG
    cv::Mat raw_rgb_img = cv_bridge::toCvShare(received_rgb, "rgb8")->image;
    ft2->putText(debug_img, "rgb", cv::Point(20, 40), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
    cv::resize(raw_rgb_img, raw_rgb_img, cv::Size(760, 540));
    raw_rgb_img.copyTo(debug_img(cv::Rect(20, 60, raw_rgb_img.cols, raw_rgb_img.rows)));
    cv::Mat raw_depth_img = cv_bridge::toCvShare(received_rgb, "32FC1")->image;
    ft2->putText(debug_img, "depth", cv::Point(20 + 760 + 20, 40), fontHeight, cv::Scalar(255, 255, 255), thickness, linestyle, baseline);
    cv::resize(raw_depth_img, raw_depth_img, cv::Size(760, 540));
    raw_depth_img.copyTo(debug_img(cv::Rect(20 + 760 + 20, 60, raw_depth_img.cols, raw_depth_img.rows)));
    cv::imshow("debug", debug_img);
    cv::waitKey(1);
#endif

    auto future = traditionalClient->async_send_request(request);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) == rclcpp::FutureReturnCode::SUCCESS)
    {
        auto result = future.get();
        results = result->depth_results;
    }

    if (is_first)
    {
        ret = false;
        last_results = results;
        is_first = false;
    }
    else
    {
        // 比对这两次的结果
        // 如果连数目都不一样，直接返回false
        if (results.size() != last_results.size())
        {
            ret = false;
        }
        else
        {
            bool steady = true;
            // 如果能找到一个iou和dis都符合要求的，就算此垃圾已经稳定
            for (const auto result : results)
            {
                bool found = false;
                float diagonal = sqrt(result.w * result.w + result.h * result.h);
                for (const auto last_result : last_results)
                {
                    if (calculateIOU(result, last_result) >= 0.9 && calculateDistance(result, last_result) / diagonal < 0.15)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    steady = false;
                    break;
                }
            }
            ret = steady;
        }
    }
    return ret;
}

std::vector<ProcessNode::Trash> ProcessNode::getOneFrameResults()
{
    std::vector<Trash> results;
    auto request1 = std::make_shared<interface::srv::ClassifyNormal::Request>();
    auto request2 = std::make_shared<interface::srv::ClassifyFixed::Request>();
    std::shared_lock<std::mutex> rgbd_lock(rgbd_mutex, std::defer_lock);
    rgbd_lock.lock();
    while (!received_rgb || !received_depth)
    {
        rgbd_lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        continue;
    }
    request1->rgb = *received_rgb;
    request2->rgb = *received_rgb;
    request2->depth = *received_depth;
    rgbd_lock.unlock();

    auto future1 = NNClient->async_send_request(request1);
    auto future2 = traditionalClient->async_send_request(request2);

    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future1) == rclcpp::FutureReturnCode::SUCCESS &&
        rclcpp::spin_until_future_complete(this->get_node_base_interface(), future2) == rclcpp::FutureReturnCode::SUCCESS)
    {
        auto result1 = future1.get();
        auto result2 = future2.get();

        auto &&normal_results = result1->normal_results;
        auto &&fixed_results = result2->fixed_results;
        auto &&possible_results = result1->raw_results;

        float prop = 0.5;
        float min_confidence = 0.5;
        int possible_num = 50;
        // 反了，应该用normal_results来找fixed_results的
        for (const auto &normal_result : normal_results)
        {

            float diagonal = sqrt(normal_result.w * normal_result.w + normal_result.h * normal_result.h);
            std::sort(fixed_results.begin(), fixed_results.end(),
                      [this, normal_results](const interface::msg::Trash &a, const interface::msg::Trash &b)
                      {
                          float score_a = calculateIOU(a, normal_results) * prop +
                                          calculateDistance(a, normal_results) / diagonal * (1 - prop);
                          float score_b = calculateIOU(b, normal_results) * prop +
                                          calculateDistance(b, normal_results) / diagonal * (1 - prop);
                          return score_a > score_b;
                      });

            auto similarest_fixed_result = fixed_results.front();
            if (calculateIOU(normal_result, similarest_fixed_result) > 0.75 &&
                calculateDistance(normal_result, similarest_fixed_result) / diagonal < 0.25)
            {
                Trash trash{
                    normal_result.x,
                    normal_result.y,
                    normal_result.w,
                    normal_result.h,
                    normal_result.conf,
                    true,
                    normal_result.type,
                    similarest_fixed_result.direction,
                    similarest_fixed_result.min_diameter,
                    false};
                results.push_back(trash);
                fixed_results.erase(fixed_results.begin());
            }
        }
        for (const auto &fixed_result : fixed_results)
        {
            // 将整个possible_results里面中心与fixed_result的距离由小到大排序，前50位都放入similar_possible_results
            std::sort(possible_results.begin(), possible_results.end(),
                      [this, fixed_result](const interface::msg::Trash &a, const interface::msg::Trash &b)
                      {
                          return calculateDistance(a, fixed_result) < calculateDistance(b, fixed_result);
                      });
            std::vector<interface::msg::Trash> similar_possible_results(
                possible_results.begin(), possible_results.begin() + possible_num);
            std::sort(similar_possible_results.begin(), similar_possible_results.end(),
                      [this, fixed_result](const interface::msg::Trash &a, const interface::msg::Trash &b)
                      {
                          return a.conf > b.conf;
                      });
            auto similarest_possible_result = similar_possible_results.front();
            // 置信度太小的不要了，直接置位fixed的unknown垃圾
            if (similarest_possible_result.conf < min_confidence)
            {
                Trash trash{
                    fixed_result.x,
                    fixed_result.y,
                    fixed_result.w,
                    fixed_result.h,
                    fixed_result.conf,
                    false,
                    fixed_result.type,
                    fixed_result.direction,
                    fixed_result.min_diameter,
                    false};
                results.push_back(trash);
            }
            else
            {
                Trash trash{
                    similarest_possible_result.x,
                    similarest_possible_result.y,
                    similarest_possible_result.w,
                    similarest_possible_result.h,
                    similarest_possible_result.conf,
                    false,
                    similarest_possible_result.type,
                    fixed_result.direction,
                    fixed_result.min_diameter,
                    false};
                results.push_back(trash);
            }
        }
        return results;
    }
}

float ProcessNode::calculateIOU(const interface::msg::Trash &a, const interface::msg::Trash &b)
{
    float left = std::max(a.x - a.w / 2.f, b.x - b.w / 2.f);
    float right = std::min(a.x + a.w / 2.f, b.x + b.w / 2.f);
    float top = std::max(a.y - a.h / 2.f, b.y - b.h / 2.f);
    float bottom = std::min(a.y + a.h / 2.f, b.y + b.h / 2.f);
    float area = abs(bottom - top) * abs(right - left);
    float area_a = a.w * a.h;
    float area_b = b.w * b.h;
    return std::move(area / (area_a + area_b - area));
}

float ProcessNode::calculateDistance(const interface::msg::Trash &a, const interface::msg::Trash &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

std::pair<float, float> ProcessNode::searchEnd(const Trash &trash, const Type &type)
{
    // 找到对应的云台
    std::shared_ptr<Gimbal> target_gimbal;
    switch (type)
    {
    case Type::TYPE_RECYCLABLE:
        target_gimbal = std::make_shared<Gimbal>(recyclable_gimbal);
        break;
    case Type::TYPE_HARMFUL:
        target_gimbal = std::make_shared<Gimbal>(harmful_gimbal);
        break;
    case Type::TYPE_KITCHEN:
        target_gimbal = std::make_shared<Gimbal>(kitchen_gimbal);
        break;
    case Type::TYPE_OTHER:
        target_gimbal = std::make_shared<Gimbal>(other_gimbal);
        break;
    default:
        target_gimbal = nullptr;
        break;
    }
    cv::Mat temp = mask.clone();
    cv::ellipse(temp, cv::Point(center.first, center.second),
                cv::Size(max_r, max_r), 0, target_gimbal->end_angle, target_gimbal->start_angle, cv::Scalar(0), -1);
    cv::Mat trash_img = cv::Mat::zeros(1280, 720, CV_8UC1);
    trash_img.setTo(255);
    std::vector<cv::Point> random_points;
    cv::RNG rng(cv::getTickCount());
    float radius = (max_r + min_r) / 2.0f;
    for (int i = 0; i < 50; ++i)
    {
        float angle = rng.uniform(target_gimbal->start_angle, target_gimbal->end_angle) * M_PI / 180.0f;
        float rad = rng.uniform(min_r, max_r);
        int x = static_cast<int>(center.first + radius * std::cos(rad));
        int y = static_cast<int>(center.second + radius * std::sin(rad));
        random_points.emplace_back(x, y);
    }
    std::sort(random_points.begin(), random_points.end(),
              [this](const cv::Point &a, const cv::Point &b)
              {
                  float da = std::hypot(a.x - center.first, a.y - center.second);
                  float db = std::hypot(b.x - center.first, b.y - center.second);
                  return da < db;
              });
    for (int i = 0; i < random_points.size(); ++i)
    {
        auto &point = random_points[i];
        cv::RotatedRect rotated_rect(
            cv::Point2f(point.x, point.y),
            cv::Size2f(trash.w, trash.h),
            trash.direction);
        cv::Point2f vertices[4];
        rotated_rect.points(vertices);
        std::vector<cv::Point> pts;
        for (int i = 0; i < 4; ++i)
            pts.push_back(vertices[i]);
        cv::fillConvexPoly(trash_img, pts, cv::Scalar(0));

        // 如果有交集就continue
        cv::Mat intersection;
        cv::bitwise_and(trash_img, temp, intersection);
        if (cv::countNonZero(intersection) < cv::countNonZero(temp) + cv::countNonZero(trash_img) && i != random_points.size() - 1)
        {
            continue;
        }

        // 找到合适点就返回，或者最后一个点硬返回
        target_gimbal->contours.push_back(rotated_rect);
        cv::bitwise_and(trash_img, mask, mask);
        return std::make_pair(static_cast<float>(point.x), static_cast<float>(point.y));
    }
}

Type ProcessNode::inWhichGimbal(ProcessNode::Trash trash)
{
    float angle = std::atan2(trash.y - center.second, trash.x - center.first) * 180.0f / M_PI;

    if (angle >= recyclable_gimbal.start_angle && angle < recyclable_gimbal.end_angle)
        return Type::TYPE_RECYCLABLE;
    else if (angle >= harmful_gimbal.start_angle && angle < harmful_gimbal.end_angle)
        return Type::TYPE_HARMFUL;
    else if (angle >= kitchen_gimbal.start_angle && angle < kitchen_gimbal.end_angle)
        return Type::TYPE_KITCHEN;
    else if (angle >= other_gimbal.start_angle && angle < other_gimbal.end_angle)
        return Type::TYPE_OTHER;
    else
        return Type::TYPE_UNKNOWN;
}

void ProcessNode::minDisGrab(std::vector<ProcessNode::Trash> &trashes_to_send, std::pair<float, float> &start_point)
{
    std::vector<interface::srv::Send::Request::SharedPtr> requests;
    for (auto &trash_to_send : trashes_to_send)
    {
        auto send_request = std::make_shared<interface::srv::Send::Request>();
        send_request->action = static_cast<int>(Action::ACTION_GRAB);
        send_request->direction = trash_to_send.direction;
        send_request->type = strType2charType(trash_to_send.type);
        send_request->width = trash_to_send.min_diameter;
        send_request->start_x = trash_to_send.x;
        send_request->start_y = trash_to_send.y;
        std::pair<float, float> end = searchEnd(trash_to_send, strType2charType(trash_to_send.type));
        send_request->end_x = end.first;
        send_request->end_y = end.second;
        requests.push_back(send_request);
    }
    while (!requests.empty())
    {
        // 按与start_point的距离排序，近的在前
        std::sort(requests.begin(), requests.end(),
                  [&start_point](const auto &a, const auto &b)
                  {
                      float dx_a = a->start_x - start_point.first;
                      float dy_a = a->start_y - start_point.second;
                      float dx_b = b->start_x - start_point.first;
                      float dy_b = b->start_y - start_point.second;
                      return (dx_a * dx_a + dy_a * dy_a) < (dx_b * dx_b + dy_b * dy_b);
                  });
        // 取最近的
        auto send_request = requests.front();
        requests.erase(requests.begin());
        // 更新start_point为该请求的end_point
        start_point.first = send_request->end_x;
        start_point.second = send_request->end_y;
        auto send_future = sendClient->async_send_request(send_request);
        rclcpp::spin_until_future_complete(this->get_node_base_interface(), send_future);
    }
}

void ProcessNode::minDisGrab(std::vector<ProcessNode::Trash> &trashes_to_send, std::pair<float, float> &start_point, Type type)
{
    std::vector<interface::srv::Send::Request::SharedPtr> requests;
    for (auto &trash_to_send : trashes_to_send)
    {
        auto send_request = std::make_shared<interface::srv::Send::Request>();
        send_request->action = static_cast<int>(Action::ACTION_GRAB);
        send_request->direction = trash_to_send.direction;
        send_request->type = strType2charType(trash_to_send.type);
        send_request->width = trash_to_send.min_diameter;
        send_request->start_x = trash_to_send.x;
        send_request->start_y = trash_to_send.y;
        std::pair<float, float> end = searchEnd(trash_to_send, type);
        send_request->end_x = end.first;
        send_request->end_y = end.second;
        requests.push_back(send_request);
    }
    while (!requests.empty())
    {
        // 按与start_point的距离排序，近的在前
        std::sort(requests.begin(), requests.end(),
                  [&start_point](const auto &a, const auto &b)
                  {
                      float dx_a = a->start_x - start_point.first;
                      float dy_a = a->start_y - start_point.second;
                      float dx_b = b->start_x - start_point.first;
                      float dy_b = b->start_y - start_point.second;
                      return (dx_a * dx_a + dy_a * dy_a) < (dx_b * dx_b + dy_b * dy_b);
                  });
        // 取最近的
        auto send_request = requests.front();
        requests.erase(requests.begin());
        // 更新start_point为该请求的end_point
        start_point.first = send_request->end_x;
        start_point.second = send_request->end_y;
        auto send_future = sendClient->async_send_request(send_request);
        rclcpp::spin_until_future_complete(this->get_node_base_interface(), send_future);
    }
}