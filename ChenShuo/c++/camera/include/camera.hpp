#include <opencv2/opencv.hpp>
class Camera
{
public:
    Camera() = default;
    virtual ~Camera() = default;
    virtual bool open() = 0;
    virtual bool start() = 0;
    virtual cv::Mat getOneFrame() = 0;
    virtual bool stop() = 0;
    virtual bool close() = 0;
    virtual void setGamma(const float &Gamma) = 0;
    virtual void getGamma(float &Gamma) = 0;
    virtual void setExposureTime(const float &ExposureTime) = 0;
    virtual void getExposureTime(float &ExposureTime) = 0;
    virtual void setGain(const float &Gain) = 0;
    virtual void getGain(float &Gain) = 0;
    virtual void getHeight(int &Height) = 0;
    virtual void getWidth(int &Width) = 0;
};