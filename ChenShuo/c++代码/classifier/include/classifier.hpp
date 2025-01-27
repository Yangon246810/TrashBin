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
    Classifier() = delete;
    Classifier(const int &RawImgW, const int &RawImgH, const std::string &EngineSavePath, const std::string &ClassSavePath);
    ~Classifier();
    bool init(const char *InputName, const char *OutputName);
    std::vector<Result> getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit);
    void drawResults(std::vector<Result> Results, const cv::Mat &RawImg);
    static bool buildEngineFromOnnx(const std::string &OnnxFilePath, const std::string &EngineSavePath);
    int labelNum;

private:
    class CLogger : public nvinfer1::ILogger
    {
    public:
        void log(Severity severity, char const *msg) noexcept override;
    };

    bool isInit;
    CLogger logger;
    nvinfer1::IRuntime *pRuntime;
    nvinfer1::ICudaEngine *pEngine;
    nvinfer1::IExecutionContext *pContext;

    std::map<int, std::string> labels;
    cudaStream_t stream;

    float *pInputBuffer;
    float *pOutputBuffer;
    uint8_t *pRawImgBuffer;
    int16_t rawImgW;
    int16_t rawImgH;
    int groupNum;

    static void nms();
    static float iou(const Result &Result1, const Result &Result2);
    void preprocess(const cv::Mat &RawImg);
    std::vector<Result> postprocess(const float &nms_limit, const float &conf_limit);
};