#include "continueLabel.hpp"

using namespace label;

void ContinueLabel::continueLabelJson(const std::string &folderName, const std::string videoName, const ContinueLabel::ParamaterLists &paramater)
{
        // parameter of working
        int maxDequeSize = paramater.maxDequeSize;

        // prepare for work
        if (!std::filesystem::exists(folderName))
        {
                std::cout << "the working floder isn't exist" << std::endl;
                return;
        }

        cv::VideoCapture calibrateVideo(videoName);
        if (!calibrateVideo.isOpened())
        {
                std::cout << "faile to open the video" << std::endl;
                return;
        }

        cv::Point2d conveyorVelocity = ContinueLabel::velocityOFConveyor(calibrateVideo, paramater);
        // cv::Point2d conveyorVelocity(5, 0);

        std::filesystem::current_path(folderName);

        // main working
        int frameNumber = -1;
        bool isWorking = true;
        bool isLabeling = true;
        int blockId = 0;
        std::deque<ContinueLabel::LabelImage> labelLists;

        while (isWorking)
        {
                try
                {
                        cv::Mat frame = cv::imread(std::to_string(++frameNumber) + ".jpg");
                        if (frame.empty())
                        {
                                isWorking = false;
                                break;
                        }
                }
                catch (const std::exception &e)
                {
                        std::cerr << e.what() << '\n';
                        break;
                }

                ContinueLabel::LabelImage potentialLabelIamge;
                bool isJsonExist = ContinueLabel::readLabelJson(potentialLabelIamge, std::to_string(frameNumber) + ".json");

                if (isJsonExist)
                {
                        potentialLabelIamge.condition = 1;
                        potentialLabelIamge.number = frameNumber;
                        if (!labelLists.empty())
                        {
                                ContinueLabel::LabelImage compairLabelImage = labelLists.back();
                                for (auto &block : compairLabelImage.blockLists)
                                {
                                        ContinueLabel::movingRect(block.boundingRect, conveyorVelocity);
                                        block.center = cv::Point2d(block.boundingRect.x + block.boundingRect.width / 2.0, block.boundingRect.y + block.boundingRect.height / 2.0);
                                }
                                for (const auto &priveblock : compairLabelImage.blockLists)
                                {
                                        bool isCompaired = false;
                                        for (auto &newblock : potentialLabelIamge.blockLists)
                                        {
                                                if (cv::norm(newblock.center - priveblock.center) < 40)
                                                {
                                                        isCompaired = true;
                                                        newblock.number = priveblock.number;
                                                        break;
                                                }
                                        }
                                        if (!isCompaired)
                                        {
                                                potentialLabelIamge.blockLists.emplace_back(priveblock);
                                        }
                                }
                                for (auto &json : labelLists)
                                {
                                        json.condition = 1;
                                }
                        }
                        for (auto &block : potentialLabelIamge.blockLists)
                        {
                                if (block.number == -1)
                                {
                                        block.number = ++blockId;
                                }
                        }
                        labelLists.emplace_back(potentialLabelIamge);
                }
                else
                {
                        if (!labelLists.empty())
                        {
                                for (auto block : labelLists.back().blockLists)
                                {
                                        ContinueLabel::movingRect(block.boundingRect, conveyorVelocity);
                                        potentialLabelIamge.blockLists.emplace_back(block);
                                        // block.center = cv::Point2d(block.boundingRect.x + block.boundingRect.width / 2.0, block.boundingRect.y + block.boundingRect.height / 2.0);
                                }
                                potentialLabelIamge.cols = labelLists.back().cols;
                                potentialLabelIamge.rows = labelLists.back().rows;
                                potentialLabelIamge.number = frameNumber;
                                labelLists.emplace_back(potentialLabelIamge);
                        }
                        else
                        {
                                continue;
                        }
                }

                switch (checkLabelImageLegal(labelLists.back()))
                {
                case 2:
                {
                        isLabeling = false;
                        break;
                }
                case 3:
                {
                        isLabeling = true;
                        break;
                }
                default:
                        break;
                }

                if (!isLabeling)
                {
                        labelLists.back().condition = 1;
                }

                if (labelLists.size() > maxDequeSize)
                {
                        if (labelLists.front().condition == 0)
                        {
                                if (!labelLists.front().blockLists.empty())
                                {
                                        labelLists.front().image = cv::imread(std::to_string(labelLists.front().number) + ".jpg");
                                        ContinueLabel::writeLabelJson(labelLists.front(), paramater.isWritingImage);
                                        ContinueLabel::showLabelImage(labelLists.front());
                                }
                        }
                        else
                        {
                                if (std::filesystem::exists(std::to_string(labelLists.front().number) + ".json"))
                                {
                                        labelLists.front().image = cv::imread(std::to_string(labelLists.front().number) + ".jpg");
                                        ContinueLabel::writeLabelJson(labelLists.front(), paramater.isWritingImage);
                                        ContinueLabel::showLabelImage(labelLists.front());
                                }
                        }

                        labelLists.pop_front();
                }
        }
};

void ContinueLabel::continueLabelJson(const std::string &folderName, const ContinueLabel::ParamaterLists &paramater)
{
        // parameter of working
        int maxDequeSize = paramater.maxDequeSize;

        // prepare for work
        if (!std::filesystem::exists(folderName))
        {
                std::cout << "the working floder isn't exist" << std::endl;
                return;
        }

        std::filesystem::current_path(folderName);
        cv::Point2d conveyorVelocity = ContinueLabel::velocityOFConveyor(paramater);
        // cv::Point2d conveyorVelocity(5, 0);

        // main working
        int frameNumber = -1;
        bool isWorking = true;
        bool isLabeling = true;
        int blockId = 0;
        std::deque<ContinueLabel::LabelImage> labelLists;

        while (isWorking)
        {
                try
                {
                        cv::Mat frame = cv::imread(std::to_string(++frameNumber) + ".jpg");
                        if (frame.empty())
                        {
                                isWorking = false;
                                break;
                        }
                }
                catch (const std::exception &e)
                {
                        std::cerr << e.what() << '\n';
                        break;
                }

                ContinueLabel::LabelImage potentialLabelIamge;
                bool isJsonExist = ContinueLabel::readLabelJson(potentialLabelIamge, std::to_string(frameNumber) + ".json");

                if (isJsonExist)
                {
                        potentialLabelIamge.condition = 1;
                        potentialLabelIamge.number = frameNumber;
                        if (!labelLists.empty())
                        {
                                ContinueLabel::LabelImage compairLabelImage = labelLists.back();
                                for (auto &block : compairLabelImage.blockLists)
                                {
                                        ContinueLabel::movingRect(block.boundingRect, conveyorVelocity);
                                        block.center = cv::Point2d(block.boundingRect.x + block.boundingRect.width / 2.0, block.boundingRect.y + block.boundingRect.height / 2.0);
                                }
                                for (const auto &priveblock : compairLabelImage.blockLists)
                                {
                                        bool isCompaired = false;
                                        for (auto &newblock : potentialLabelIamge.blockLists)
                                        {
                                                if (cv::norm(newblock.center - priveblock.center) < 40)
                                                {
                                                        isCompaired = true;
                                                        newblock.number = priveblock.number;
                                                        break;
                                                }
                                        }
                                        if (!isCompaired)
                                        {
                                                potentialLabelIamge.blockLists.emplace_back(priveblock);
                                        }
                                }
                                for (auto &json : labelLists)
                                {
                                        json.condition = 1;
                                }
                        }
                        for (auto &block : potentialLabelIamge.blockLists)
                        {
                                if (block.number == -1)
                                {
                                        block.number = ++blockId;
                                }
                        }
                        labelLists.emplace_back(potentialLabelIamge);
                }
                else
                {
                        if (!labelLists.empty())
                        {
                                for (auto block : labelLists.back().blockLists)
                                {
                                        ContinueLabel::movingRect(block.boundingRect, conveyorVelocity);
                                        potentialLabelIamge.blockLists.emplace_back(block);
                                        // block.center = cv::Point2d(block.boundingRect.x + block.boundingRect.width / 2.0, block.boundingRect.y + block.boundingRect.height / 2.0);
                                }
                                potentialLabelIamge.cols = labelLists.back().cols;
                                potentialLabelIamge.rows = labelLists.back().rows;
                                potentialLabelIamge.number = frameNumber;
                                labelLists.emplace_back(potentialLabelIamge);
                        }
                        else
                        {
                                continue;
                        }
                }

                switch (checkLabelImageLegal(labelLists.back()))
                {
                case 2:
                {
                        isLabeling = false;
                        break;
                }
                case 3:
                {
                        isLabeling = true;
                        break;
                }
                default:
                        break;
                }

                if (!isLabeling)
                {
                        labelLists.back().condition = 1;
                }

                if (labelLists.size() > maxDequeSize)
                {
                        if (labelLists.front().condition == 0)
                        {
                                if (!labelLists.front().blockLists.empty())
                                {
                                        labelLists.front().image = cv::imread(std::to_string(labelLists.front().number) + ".jpg");
                                        ContinueLabel::writeLabelJson(labelLists.front(), paramater.isWritingImage);
                                        ContinueLabel::showLabelImage(labelLists.front());
                                }
                        }
                        else
                        {
                                if (std::filesystem::exists(std::to_string(labelLists.front().number) + ".json"))
                                {
                                        labelLists.front().image = cv::imread(std::to_string(labelLists.front().number) + ".jpg");
                                        ContinueLabel::writeLabelJson(labelLists.front(), paramater.isWritingImage);
                                        ContinueLabel::showLabelImage(labelLists.front());
                                }
                        }
                        labelLists.pop_front();
                }
        }
};

int ContinueLabel::checkLabelImageLegal(ContinueLabel::LabelImage &potentialLabelImage)
{
        int result = 0;
        std::vector<int> deleteBlockId;
        for (auto &block : potentialLabelImage.blockLists)
        {
                if (block.conditionIntex == 2)
                {
                        result = 2;
                }
                if (block.conditionIntex == 3)
                {
                        result = 3;
                }
                if (block.boundingRect.x > potentialLabelImage.cols || block.boundingRect.y > potentialLabelImage.rows)
                {
                        deleteBlockId.emplace_back(block.number);
                }
                if (block.boundingRect.x + block.boundingRect.width > potentialLabelImage.cols || block.boundingRect.y + block.boundingRect.height > potentialLabelImage.rows)
                {
                        block.boundingRect.width = potentialLabelImage.cols - block.boundingRect.x;
                        if (block.boundingRect.width < 50)
                        {
                                potentialLabelImage.condition = 1;
                        }
                }
        }

        for (auto i = potentialLabelImage.blockLists.begin(); i != potentialLabelImage.blockLists.end();)
        {
                bool isDelete = false;
                for (const auto &id : deleteBlockId)
                {
                        if (i->number == id)
                        {
                                i = potentialLabelImage.blockLists.erase(i);
                                isDelete = true;
                                break;
                        }
                }
                if (!isDelete)
                {
                        i++;
                }
        }
        return result;
};

void ContinueLabel::movingRect(cv::Rect2d &rect, const cv::Point2d &velocity)
{
        rect.x += velocity.x;
        rect.y += velocity.y;
}

cv::Point2d ContinueLabel::velocityOFConveyor(cv::VideoCapture &inputVedio, const ContinueLabel::ParamaterLists &paramater)
{
        // parameter:
        int maxFrameNumber = paramater.maxFrameNumber;
        int maxmidFrameNumber = paramater.midFrameNumber;

        int midFrameNumber = 0;
        int frameNumber = 0;
        double meanVelX = 0;
        double meanVelY = 0;
        cv::Mat frame;
        cv::Mat prevFrame, prevGray, nextFrame, nextGray;
        cv::Mat flow;
        inputVedio >> frame;
        image_process::ProcessImage::imageToIlluminationNormalization(frame, prevFrame);
        cv::cvtColor(prevFrame, prevGray, cv::COLOR_BGR2GRAY);

        while (true)
        {
                inputVedio >> frame;
                if (++midFrameNumber >= maxmidFrameNumber)
                {
                        midFrameNumber = 0;
                }
                else
                {
                        continue;
                }
                if (frame.empty() || ++frameNumber >= maxFrameNumber)
                {
                        break;
                }
                nextFrame = frame;
                image_process::ProcessImage::imageToIlluminationNormalization(frame, nextFrame);
                cv::cvtColor(nextFrame, nextGray, cv::COLOR_BGR2GRAY);
                cv::calcOpticalFlowFarneback(prevGray, nextGray, flow, 0.5, 3, 15, 3, 5, 1.2, 0);

                double meanFlow[] = {0, 0};
                int points = 0;
                for (int x = 0; x < flow.cols; x++)
                {
                        for (int y = 0; y < flow.rows; y++)
                        {

                                cv::Point2f point = flow.at<cv::Point2f>(y, x);
                                // if(isnormal(point.x)==1&&isnormal(point.y)==1)
                                //{
                                //         continue;
                                // }
                                if (std::abs(point.x) < 0.1 || std::abs(point.y) > 0.5)
                                {
                                        continue;
                                }
                                points++;
                                meanFlow[0] += double(point.x);
                                meanFlow[1] += double(point.y);
                        }
                }
                if (points != 0)
                {

                        meanFlow[0] /= points;
                        meanFlow[1] /= points;
                }
                std::cout << meanFlow[0] << std::endl
                          << meanFlow[1] << std::endl;
                if (std::abs(meanFlow[0]) > 0.01)
                {
                        meanVelX = double(double(meanFlow[0]) + meanVelX * (frameNumber - 1)) / frameNumber;
                }
                if (std::abs(meanFlow[1]) > 0.01)
                {
                        meanVelY = double(double(meanFlow[1]) + meanVelY * (frameNumber - 1)) / frameNumber;
                }

                /*
                //show the result;
                cv::Mat frameShow = frame.clone();
                cv::Rect2d c(100 + meanVelX * frameNumber, 100 + meanVelY * frameNumber, 100, 100);
                cv::rectangle(frameShow, c, cv::Scalar(0, 255, 0), 2); // 绘制边界框

                cv::Mat flowVis;
                cv::cvtColor(prevGray, flowVis, cv::COLOR_GRAY2BGR);
                for (int y = 0; y < flowVis.rows; y += 10)
                {
                        for (int x = 0; x < flowVis.cols; x += 10)
                        {
                                const cv::Point2f &flow_xy = flow.at<cv::Point2f>(y, x);
                                cv::line(flowVis, cv::Point(x, y), cv::Point(cvRound(x + flow_xy.x), cvRound(y + flow_xy.y)), cv::Scalar(0, 255, 0));
                                cv::circle(flowVis, cv::Point(x, y), 1, cv::Scalar(0, 0, 255), -1);
                        }
                }

                cv::resize(flowVis, flowVis, {}, 0.4, 0.4);
                cv::resize(frameShow, frameShow, {}, 0.4, 0.4);
                cv::imshow("Optical Flow", flowVis);
                cv::imshow("Flow", frameShow);

                // 按下ESC键退出
                if (cv::waitKey(30) == 27)
                        break;

                */

                // 更新前一帧
                prevGray = nextGray.clone();
        }
        inputVedio.release();
        // cv::destroyAllWindows();
        return cv::Point2d(meanVelX, meanVelY);
};

cv::Point2d ContinueLabel::velocityOFConveyor(const ContinueLabel::ParamaterLists &paramater)
{
        double meanVelX = 0;
        double meanVelY = 0;
        if (!paramater.isManulCalibrateVelocity)
        {
                // parameter:
                int maxFrameNumber = paramater.maxFrameNumber;
                int maxmidFrameNumber = paramater.midFrameNumber;

                int midFrameNumber = 0;
                int frameNumber = -1;

                cv::Mat frame = cv::imread("0.jpg");
                cv::Mat prevFrame, prevGray, nextFrame, nextGray;
                cv::Mat flow;

                image_process::ProcessImage::imageToIlluminationNormalization(frame, prevFrame);
                cv::cvtColor(prevFrame, prevGray, cv::COLOR_BGR2GRAY);

                while (true)
                {
                        frame = cv::imread(std::to_string(++frameNumber) + ".jpg");
                        if (frame.empty() || frameNumber >= maxFrameNumber)
                        {
                                break;
                        }
                        nextFrame = frame;
                        image_process::ProcessImage::imageToIlluminationNormalization(frame, nextFrame);
                        cv::cvtColor(nextFrame, nextGray, cv::COLOR_BGR2GRAY);
                        cv::calcOpticalFlowFarneback(prevGray, nextGray, flow, 0.5, 3, 15, 3, 5, 1.2, 0);

                        double meanFlow[] = {0, 0};
                        int points = 0;
                        for (int x = 0; x < flow.cols; x++)
                        {
                                for (int y = 0; y < flow.rows; y++)
                                {

                                        cv::Point2f point = flow.at<cv::Point2f>(y, x);
                                        // if(isnormal(point.x)==1&&isnormal(point.y)==1)
                                        //{
                                        //         continue;
                                        // }
                                        if (std::abs(point.x) < 0.1 || std::abs(point.y) > 0.5)
                                        {
                                                continue;
                                        }
                                        points++;
                                        meanFlow[0] += double(point.x);
                                        meanFlow[1] += double(point.y);
                                }
                        }
                        if (points != 0)
                        {
                                meanFlow[0] /= points;
                                meanFlow[1] /= points;
                        }
                        std::cout << meanFlow[0] << std::endl
                                  << meanFlow[1] << std::endl;
                        if (std::abs(meanFlow[0]) > 0.01)
                        {
                                meanVelX = double(double(meanFlow[0]) + meanVelX * (frameNumber - 1)) / frameNumber;
                        }
                        if (std::abs(meanFlow[1]) > 0.01)
                        {
                                meanVelY = double(double(meanFlow[1]) + meanVelY * (frameNumber - 1)) / frameNumber;
                        }

                        /*
                        //show the result;
                        cv::Mat frameShow = frame.clone();
                        cv::Rect2d c(100 + meanVelX * frameNumber, 100 + meanVelY * frameNumber, 100, 100);
                        cv::rectangle(frameShow, c, cv::Scalar(0, 255, 0), 2); // 绘制边界框

                        cv::Mat flowVis;
                        cv::cvtColor(prevGray, flowVis, cv::COLOR_GRAY2BGR);
                        for (int y = 0; y < flowVis.rows; y += 10)
                        {
                                for (int x = 0; x < flowVis.cols; x += 10)
                                {
                                        const cv::Point2f &flow_xy = flow.at<cv::Point2f>(y, x);
                                        cv::line(flowVis, cv::Point(x, y), cv::Point(cvRound(x + flow_xy.x), cvRound(y + flow_xy.y)), cv::Scalar(0, 255, 0));
                                        cv::circle(flowVis, cv::Point(x, y), 1, cv::Scalar(0, 0, 255), -1);
                                }
                        }

                        cv::resize(flowVis, flowVis, {}, 0.4, 0.4);
                        cv::resize(frameShow, frameShow, {}, 0.4, 0.4);
                        cv::imshow("Optical Flow", flowVis);
                        cv::imshow("Flow", frameShow);

                        // 按下ESC键退出
                        if (cv::waitKey(30) == 27)
                                break;

                        */

                        // 更新前一帧
                        prevGray = nextGray.clone();
                }
                // cv::destroyAllWindows();
        }
        else
        {
                int jsonNumber = -1;

                std::vector<cv::Point2d> centerLists;
                std::vector<int> centerNumber;
                bool isWorking = true;
                while (isWorking)
                {
                        if (!std::filesystem::exists(std::to_string(++jsonNumber) + ".jpg"))
                        {
                                break;
                        }
                        std::string jsonName = std::to_string(jsonNumber) + ".json";
                        if (std::filesystem::exists(jsonName))
                        {
                                ContinueLabel::LabelImage l;
                                if (ContinueLabel::readLabelJson(l, jsonName))
                                {
                                        for (const auto &block : l.blockLists)
                                        {
                                                if (block.conditionIntex == 9)
                                                {
                                                        centerLists.emplace_back(block.center);
                                                        centerNumber.emplace_back(jsonNumber);
                                                        break;
                                                }
                                        }
                                }
                                else
                                {
                                        continue;
                                }
                        }
                        else
                        {
                                continue;
                        }
                }
                for (int i = 0; i < centerLists.size(); i += 2)
                {
                        double velX = double(centerLists[i + 1].x - centerLists[i].x) / (centerNumber[i + 1] - centerNumber[i]);
                        double velY = double(centerLists[i + 1].y - centerLists[i].y) / (centerNumber[i + 1] - centerNumber[i]);
                        meanVelX = double(double(velX) + meanVelX * (i / 2)) / (i / 2 + 1);
                        meanVelY = double(double(velY) + meanVelY * (i / 2)) / (i / 2 + 1);
                }
        }
        return cv::Point2d(meanVelX, meanVelY);
};

void ContinueLabel::showLabelImage(const ContinueLabel::LabelImage &l)
{
        if (l.image.empty())
        {
                std::cout << "The label Image is empty" << std::endl;
                return;
        }
        cv::Mat showImage = l.image.clone();
        for (const auto &block : l.blockLists)
        {
                cv::rectangle(showImage, block.boundingRect, cv::Scalar(0, 255, 0), 2);                                                                // 绘制边界框
                std::string info = " Type: " + block.type;                                                                                             // 构造信息字符串
                cv::putText(showImage, info, block.boundingRect.tl() - cv::Point2d(0, 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 1); // 在图像上显示信息
        }
        cv::resize(showImage, showImage, {}, 0.5, 0.5);
        cv::imshow("Json whith result", showImage);
        cv::waitKey(30);
}

void ContinueLabel::videoToFrames(const std::string &folderName, const std::string videoName, const ContinueLabel::ParamaterLists &paramater)
{
        cv::VideoCapture a(videoName);
        if (!a.isOpened())
        {
                return;
        }

        std::filesystem::path p = folderName;

        try
        {
                if (std::filesystem::create_directory(p))
                {
                        std::cout << "true" << std::endl;
                }
                else
                {
                        std::cout << "false" << std::endl;
                }
        }
        catch (const std::filesystem::filesystem_error &e)
        {
                std::cerr << e.what() << '\n';
        }

        std::filesystem::current_path(p);

        cv::Mat frame;
        int s = 0;
        int i = 0;
        std::cout << s << std::endl;
        while (true)
        {
                a >> frame;
                if (frame.empty())
                {
                        break;
                }
                if (++s >= paramater.midFrameNumber)
                {
                        s = 0;
                }
                else
                {
                        continue;
                }
                if (true)
                {
                        std::string name = std::to_string(i++) + ".jpg";
                        std::cout << s << "\t" << i << "\t" << name << std::endl;
                        if (cv::imwrite(name, frame))
                        {
                                std::cout << "saved" << std::endl;
                        }
                        else
                        {
                                std::cout << "failed" << std::endl;
                        }
                }
                s++;
        }

        a.release();
}

bool ContinueLabel::readLabelJson(ContinueLabel::LabelImage &l, const std::string &jsonName)
{
        std::string strJson;
        try
        {

                std::ifstream jsonFile(jsonName);
                if (!jsonFile.good())
                {
                        return false;
                }
                while (true)
                {
                        std::string str;
                        jsonFile >> str;
                        if (str.empty())
                        {
                                break;
                        }
                        strJson.append(str);
                }
                jsonFile.close();
        }
        catch (const std::exception &e)
        {
                std::cerr << "faile to open json file" << e.what() << '\n';
                return false;
        }

        try
        {
                std::string waitReplaceFromnull = "null";
                std::string::size_type pos = 0;
                while ((pos = strJson.find(waitReplaceFromnull)) != std::string::npos) // 替换所有指定子串
                {
                        strJson.replace(pos, waitReplaceFromnull.length(), "114514");
                }
                auto potentialj = nlohmann::json::parse(strJson);

                ContinueLabel::LabelImage potentiall = potentialj.get<ContinueLabel::LabelImage>();

                l.blockLists = potentiall.blockLists;

                l.cols = potentiall.cols;
                l.rows = potentiall.rows;
                l.number = potentiall.number;
        }
        catch (const nlohmann::json::parse_error &e)
        {
                std::cerr << "json 解析错误" << e.what() << '\n';
                return false;
        }

        return true;
};

void ContinueLabel::writeLabelJson(const ContinueLabel::LabelImage &l, bool isWritingImage)
{
        nlohmann::json labelJson = l;
        const std::string imageName = std::to_string(l.number) + ".jpg";
        const std::string jsonName = std::to_string(l.number) + ".json";
        if (isWritingImage)
        {
                if (!l.image.empty())
                {
                        if (cv::imwrite(imageName, l.image))
                        {
                                std::cout << "saved" << std::endl;
                        }
                        else
                        {
                                std::cout << "failed" << std::endl;
                        }
                }
                else
                {
                        std::cout << "image is empty" << std::endl;
                }
        }
        std::string labelString = labelJson.dump(4);
        std::string waitReplaceTonull = "\"ReplaceTonull\"";
        std::string::size_type pos = 0;
        while ((pos = labelString.find(waitReplaceTonull)) != std::string::npos) // 替换所有指定子串
        {
                labelString.replace(pos, waitReplaceTonull.length(), "null");
        }
        std::string waitReplace = "\"ReplaceTo{}\"";
        pos = 0;
        while ((pos = labelString.find(waitReplace)) != std::string::npos) // 替换所有指定子串
        {
                labelString.replace(pos, waitReplace.length(), "{}");
        }
        std::ofstream file(jsonName);
        if (file.is_open())
        {
                file.clear();
                file << std::setw(4) << labelString << std::endl;
                file.close();
                std::cout << "JSON data has been written to file." << std::endl;
        }
        else
        {
                std::cerr << "Failed to open file for writing." << std::endl;
        }
        return;
};

bool ContinueLabel::readParamaterLists(ContinueLabel::ParamaterLists &p)
{
        std::string strJson;
        try
        {

                std::ifstream jsonFile("setting.json");
                if (!jsonFile.good())
                {
                        return false;
                }
                while (true)
                {
                        std::string str;
                        jsonFile >> str;
                        if (str.empty())
                        {
                                break;
                        }
                        strJson.append(str);
                }
                jsonFile.close();
        }
        catch (const std::exception &e)
        {
                std::cerr << "faile to open json file" << e.what() << '\n';
                return false;
        }

        try
        {
                auto potentialj = nlohmann::json::parse(strJson);
                p = potentialj.get<ContinueLabel::ParamaterLists>();
        }
        catch (const nlohmann::json::parse_error &e)
        {
                std::cerr << "json 解析错误" << e.what() << '\n';
                return false;
        }

        return true;
}

void ContinueLabel::writingParamaterLists(const ContinueLabel::ParamaterLists &paramater)
{
        nlohmann::json j = paramater;
        std::string str = j.dump(4);
        std::ofstream file("setting.json");
        if (file.is_open())
        {
                file.clear();
                file << std::setw(4) << str << std::endl;
                file.close();
                std::cout << "JSON setting has been written to file." << std::endl;
        }
        else
        {
                std::cerr << "Failed to open file for writing." << std::endl;
        }
}