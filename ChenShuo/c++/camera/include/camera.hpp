#include <opencv2/opencv.hpp>
#include <CameraParams.h>
#include <MvCameraControl.h>
#include "logger.hpp"
#include "thread"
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
            temp << "错误码：" << std::hex << ret;                       \
            CAMERA_ERROR(temp.str());                                         \
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); \
        }                                                               \
    }
class Camera
{
public:
    Camera() = default;
    ~Camera() = default;
    bool open();
    bool start();
    cv::Mat getOneFrame();
    bool stop();
    bool close();
    inline void setGamma(const float &Gamma)
    {
        MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "Gamma", Gamma));
    };
    inline void getGamma(float &Gamma)
    {
        MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
        MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "Gamma", temp));
        Gamma = temp->fCurValue;
    };

    inline void setExposureTime(const float &ExposureTime)
    {
        MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "ExposureTime", ExposureTime));
    };

    inline void getExposureTime(float &ExposureTime)
    {
        MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
        MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "ExposureTime", temp));
        ExposureTime = temp->fCurValue;
    };

    inline void setGain(const float &Gain)
    {
        MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "Gain", Gain));
    };

    inline void getGain(float &Gain)
    {
        MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
        MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "Gain", temp));
        Gain = temp->fCurValue;
    };

    inline void getHeight(int &Height)
    {
        MVCC_INTVALUE *temp = new MVCC_INTVALUE();
        MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Height", temp));
        Height = temp->nCurValue;
    };

    inline void getWidth(int &Width)
    {
        MVCC_INTVALUE *temp = new MVCC_INTVALUE();
        MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Width", temp));
        Width = temp->nCurValue;
    };

    //! 自动曝光才有亮度的，没必要
    // inline void setBrightness(const int &Brightness)
    // {
    //     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Brightness", Brightness));
    // };

    // inline void getBrightness(int &Gain)
    // {
    //     MVCC_INTVALUE *temp = new MVCC_INTVALUE();
    //     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Brightness", temp));
    //     Gain = temp->nCurValue;
    // };

    //! 白平衡参数的写入有问题，不可用（鉴于目前没有白平衡的需要加上不知道是不是自动白平衡导致的莫名变绿，索性不引接口了）
    // inline void setWhiteBalance(const unsigned int &Red, const unsigned int &Green, const unsigned int &Blue)
    // {
    //     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Red", Red));
    //     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Green", Green));
    //     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Blue", Blue));
    // };

    // inline void getWhiteBalance(unsigned int &Red, unsigned int &Green, unsigned int &Blue)
    // {
    //     MVCC_INTVALUE *temp = new MVCC_INTVALUE();
    //     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Red", temp));
    //     Red = temp->nCurValue;
    //     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Green", temp));
    //     Green = temp->nCurValue;
    //     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Blue", temp));
    //     Blue = temp->nCurValue;
    // };

private:
    void *camHandle;
};