#include <opencv2/opencv.hpp>
#include <CameraParams.h>
#include <MvCameraControl.h>
#include "logger.hpp"
#include "thread"
#include "camera.hpp"
// TODO 超时机制
#define MV_JUDGE_OK(x)                                                  \
    while (true)                                                        \
    {                                                                   \
        bool ret = x;                                                   \
        if (ret == MV_OK)                                               \
            break;                                                      \
        else                                                            \
        {                                                               \
            std::ostringstream temp;                                    \
            temp << "错误码：" << std::hex << ret;                      \
            CAMERA_ERROR(temp.str());                                   \
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); \
        }                                                               \
    }

class hikCamera final : public Camera
{
public:
    hikCamera() = default;
    ~hikCamera() override = default;
    bool open() override;
    bool start() override;
    cv::Mat getOneFrame() override;
    bool stop();
    bool close();
    void setGamma(const float &Gamma) override;
    void getGamma(float &Gamma) override;
    void setExposureTime(const float &ExposureTime) override;
    void getExposureTime(float &ExposureTime) override;
    void setGain(const float &Gain) override;
    void getGain(float &Gain) override;
    void getHeight(int &Height) override;
    void getWidth(int &Width) override;
    //! 自动曝光才有亮度的，没必要
    // void setBrightness(const int &Brightness) override;
    // void getBrightness(int &Gain) override;
    //! 白平衡参数的写入有问题，不可用（鉴于目前没有白平衡的需要加上不知道是不是自动白平衡导致的莫名变绿，索性不引接口了）
    // void setWhiteBalance(const unsigned int &Red, const unsigned int &Green, const unsigned int &Blue) override;
    // void getWhiteBalance(unsigned int &Red, unsigned int &Green, unsigned int &Blue) override;

private:
    void *camHandle;
};