#include "hik_camera/camera.hpp"

bool hikCamera::open()
{
    MV_JUDGE_OK(MV_CC_Initialize());
    MV_CC_DEVICE_INFO_LIST *pstDevList = new MV_CC_DEVICE_INFO_LIST();
    MV_JUDGE_OK(MV_CC_EnumDevices(MV_USB_DEVICE, pstDevList));
    if (pstDevList->nDeviceNum != 1)
    {
        return false;
    }
    else
    {
        MV_CC_DEVICE_INFO *pstDevInfo = *(pstDevList->pDeviceInfo);
        MV_JUDGE_OK(MV_CC_CreateHandle(&camHandle, pstDevInfo));
        MV_JUDGE_OK(MV_CC_IsDeviceConnected(camHandle));
        MV_JUDGE_OK(MV_CC_OpenDevice(camHandle));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "PixelFormat", PixelType_Gvsp_BayerGB8));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "ExposureMode", MV_EXPOSURE_MODE_TIMED));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "ExposureAuto", MV_EXPOSURE_AUTO_MODE_OFF));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "GainAuto", MV_GAIN_MODE_OFF));
        MV_JUDGE_OK(MV_CC_SetBoolValue(camHandle, "GammaEnable", true));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "GammaSelector", MV_GAMMA_SELECTOR_USER));
        MV_JUDGE_OK(MV_CC_SetEnumValue(camHandle, "BalanceWhiteAuto", MV_BALANCEWHITE_AUTO_OFF));
        return true;
    }
}

bool hikCamera::start()
{
    if (camHandle != nullptr)
    {
        MV_JUDGE_OK(MV_CC_StartGrabbing(camHandle));
        return true;
    }
    else
    {
        CAMERA_ERROR("空指针，相机无法开始采集！");
        return false;
    }
}

cv::Mat hikCamera::getOneFrame()
{

    if (camHandle != nullptr)
    {
        MV_FRAME_OUT *pstFrame = new MV_FRAME_OUT();
        MV_JUDGE_OK(MV_CC_GetImageBuffer(camHandle, pstFrame, -1));
        if (pstFrame->stFrameInfo.enPixelType != PixelType_Gvsp_BayerGB8)
        {
            CAMERA_ERROR("相机像素类型错误！");
            cv::Mat ret;
            return std::move(ret);
        }
        cv::Mat temp(pstFrame->stFrameInfo.nHeight, pstFrame->stFrameInfo.nWidth,
                     CV_8UC1,
                     pstFrame->pBufAddr);
        cv::Mat ret;
        cv::cvtColor(temp, ret, cv::COLOR_BayerGB2RGB);
        MV_JUDGE_OK(MV_CC_FreeImageBuffer(camHandle, pstFrame));
        MV_JUDGE_OK(MV_CC_ClearImageBuffer(camHandle));
        return std::move(ret);
    }
    else
    {
        CAMERA_ERROR("空指针，相机无法采集图像！" << std::endl);
        cv::Mat ret;
        return std::move(ret);
    }
}

bool hikCamera::stop()
{
    if (camHandle != nullptr)
    {
        MV_JUDGE_OK(MV_CC_StopGrabbing(camHandle));
        return true;
    }
    else
    {
        CAMERA_ERROR("空指针，相机无法停止采集！");
        return false;
    }
}

bool hikCamera::close()
{
    if (camHandle != nullptr)
    {
        MV_CC_CloseDevice(camHandle);
        MV_CC_DestroyHandle(camHandle);
        return true;
    }
    else
    {
        CAMERA_ERROR("空指针，相机无法关闭！");
        return false;
    }
}

void hikCamera::setGamma(const float &Gamma)
{
    MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "Gamma", Gamma));
};

void hikCamera::getGamma(float &Gamma)
{
    MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
    MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "Gamma", temp));
    Gamma = temp->fCurValue;
};

void hikCamera::setExposureTime(const float &ExposureTime)
{
    MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "ExposureTime", ExposureTime));
};

void hikCamera::getExposureTime(float &ExposureTime)
{
    MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
    MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "ExposureTime", temp));
    ExposureTime = temp->fCurValue;
};

void hikCamera::setGain(const float &Gain)
{
    MV_JUDGE_OK(MV_CC_SetFloatValue(camHandle, "Gain", Gain));
};

void hikCamera::getGain(float &Gain)
{
    MVCC_FLOATVALUE *temp = new MVCC_FLOATVALUE();
    MV_JUDGE_OK(MV_CC_GetFloatValue(camHandle, "Gain", temp));
    Gain = temp->fCurValue;
};

void hikCamera::getHeight(int &Height)
{
    MVCC_INTVALUE *temp = new MVCC_INTVALUE();
    MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Height", temp));
    Height = temp->nCurValue;
};

void hikCamera::getWidth(int &Width)
{
    MVCC_INTVALUE *temp = new MVCC_INTVALUE();
    MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Width", temp));
    Width = temp->nCurValue;
};

//! 自动曝光才有亮度的，没必要
// void hikCamera::setBrightness(const int &Brightness)
// {
//     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Brightness", Brightness));
// };

// void hikCamera::getBrightness(int &Gain)
// {
//     MVCC_INTVALUE *temp = new MVCC_INTVALUE();
//     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Brightness", temp));
//     Gain = temp->nCurValue;
// };

//! 白平衡参数的写入有问题，不可用（鉴于目前没有白平衡的需要加上不知道是不是自动白平衡导致的莫名变绿，索性不引接口了）
// void hikCamera::setWhiteBalance(const unsigned int &Red, const unsigned int &Green, const unsigned int &Blue)
// {
//     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Red", Red));
//     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Green", Green));
//     MV_JUDGE_OK(MV_CC_SetIntValue(camHandle, "Blue", Blue));
// };

// void hikCamera::getWhiteBalance(unsigned int &Red, unsigned int &Green, unsigned int &Blue)
// {
//     MVCC_INTVALUE *temp = new MVCC_INTVALUE();
//     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Red", temp));
//     Red = temp->nCurValue;
//     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Green", temp));
//     Green = temp->nCurValue;
//     MV_JUDGE_OK(MV_CC_GetIntValue(camHandle, "Blue", temp));
//     Blue = temp->nCurValue;
// };