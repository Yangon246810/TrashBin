#include "camera.hpp"

bool Camera::open()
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

bool Camera::start()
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

cv::Mat Camera::getOneFrame()
{

    if (camHandle != nullptr)
    {
        MV_FRAME_OUT *pstFrame = new MV_FRAME_OUT();
        MV_JUDGE_OK(MV_CC_GetImageBuffer(camHandle, pstFrame, -1));
        if (pstFrame->stFrameInfo.enPixelType != PixelType_Gvsp_BayerGB8)
        {
            CAMERA_ERROR("相机像素类型错误！");
            cv::Mat ret;
            return ret;
        }
        cv::Mat temp(pstFrame->stFrameInfo.nHeight, pstFrame->stFrameInfo.nWidth,
                     CV_8UC1,
                     pstFrame->pBufAddr);
        cv::Mat ret;
        //! 非常唐，这里虽然转rgb，但无论是ros2还是tensorrt都认为是bgr
        cv::cvtColor(temp, ret, cv::COLOR_BayerGB2RGB);
        MV_JUDGE_OK(MV_CC_FreeImageBuffer(camHandle, pstFrame));
        MV_JUDGE_OK(MV_CC_ClearImageBuffer(camHandle));
        return ret;
    }
    else
    {
        CAMERA_ERROR("空指针，相机无法采集图像！" << std::endl);
        cv::Mat ret;
        return ret;
    }
}

bool Camera::stop()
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

bool Camera::close()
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
