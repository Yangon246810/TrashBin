#include <string>
#include <NvInfer.h>
#include <NvInferRuntime.h>
#include <map>
#include <cuda_runtime.h>
#include <opencv2/opencv.hpp>

class Classifier
{
public:
    struct alignas(float) Result
    {
        float x, y, w, h, conf, id;
    };
    Classifier() = default;
    virtual ~Classifier() = default;
    virtual std::vector<Result> getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit) = 0;
    virtual void drawResults(std::vector<Result> Results, cv::Mat &RawImg) = 0;
    virtual void showResults(std::vector<Result> Results, const cv::Mat &RawImg) = 0;
    static float iou(const Result &Result1, const Result &Result2);

    int labelNum;
    std::map<int, std::string> labels;
};