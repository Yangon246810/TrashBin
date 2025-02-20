#ifndef PROCESSIMAGE_HPP_
#define PROCESSIMAGE_HPP_
#pragma once

#include <opencv2/opencv.hpp>

namespace image_process
{
    class ProcessImage
    {
    public:
        static void imageToIlluminationNormalization(const cv::Mat inputImage, cv::Mat &outputImage)
        {
            cv::Mat image = inputImage.clone();
            image.convertTo(image, CV_32F); // 转换为浮点型

            std::vector<cv::Mat> channels;
            cv::split(image, channels);

            // 对每个通道进行归一化
            for (int i = 0; i < 3; i++)
            {
                cv::Scalar mean, stddev;
                cv::meanStdDev(channels[i], mean, stddev); // 计算均值和标准差
                if (stddev[0] == 0)
                {
                    std::cerr << "Error: Standard deviation is zero for channel " << i << std::endl;
                    channels[i] = cv::Mat::zeros(channels[i].size(), channels[i].type());
                    continue;
                }
                channels[i] = (channels[i] - mean[0]) / stddev[0];
            }

            cv::Mat midImage;
            cv::merge(channels, midImage);

            cv::normalize(midImage, midImage, 0, 255, cv::NORM_MINMAX); // 归一化到 0-255
            midImage.convertTo(midImage, CV_8UC3);                      // 转换回 8 位图像

            cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE();
            clahe->setClipLimit(4); // 设置对比度限制

            std::vector<cv::Mat> claheChannels;
            cv::split(midImage, claheChannels);
            for (int i = 0; i < 3; i++)
            {
                clahe->apply(claheChannels[i], claheChannels[i]);
            }
            cv::merge(claheChannels, outputImage);

            return;
        };

    private:
    };

}; // namespace image_process

#endif