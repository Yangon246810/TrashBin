#include "camera.hpp"
#include <iostream>
#include <opencv2/opencv.hpp>

int main(int argc, char **argv){
    hikCamera* mycam = new hikCamera();
    if (mycam->open()) std::cout << "相机打开成功" << std::endl;
    else std::cout << "相机打开失败" << std::endl;

    int height;
    mycam->getHeight(height);
    std::cout << "图片高度：" << height << std::endl;

    int width;
    mycam->getHeight(width);
    std::cout << "图片宽度：" << width << std::endl;

    float exposure_time;
    mycam->getExposureTime(exposure_time);
    std::cout << "曝光时间：" << exposure_time << std::endl;

    exposure_time = 40000.f;
    mycam->setExposureTime(exposure_time);
    mycam->getExposureTime(exposure_time);
    std::cout << "更改后曝光时间：" << exposure_time << std::endl;

    float gain;
    mycam->getGain(gain);
    std::cout << "增益：" << gain << std::endl;

    gain = 8.f;
    mycam->setGain(gain);
    mycam->getGain(gain);
    std::cout << "更改后增益：" << gain << std::endl;

    if (mycam->start()) std::cout << "相机开始采集" << std::endl;

    cv::Mat ret = mycam->getOneFrame();
    std::cout << "采集得到：图片宽度 " << ret.cols << " 图片宽度 "<< ret.rows <<std::endl;
    cv::imshow("单张图片",ret);
    while(cv::waitKey()!= 'q'); 

    if (mycam->stop()) std::cout << "相机停止采集" << std::endl;

    if (mycam->close()) std::cout << "相机关闭成功" << std::endl;
}
