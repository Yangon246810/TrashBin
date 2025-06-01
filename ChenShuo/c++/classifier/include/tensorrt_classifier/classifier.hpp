#include <string>
#include <NvInfer.h>
#include <NvInferRuntime.h>
#include <map>
#include <cuda_runtime.h>
#include <opencv2/opencv.hpp>
#include "classifier.hpp"

class tensorrtClassifier final : public Classifier
{
public:
    struct alignas(float) Result
    {
        float x, y, w, h, conf, id;
    };
    tensorrtClassifier(const char *InputName, const char *OutputName, const int &RawImgW, const int &RawImgH, const std::string &EngineSavePath, const std::string &ClassSavePath);
    ~tensorrtClassifier() override;
    std::vector<Result> getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit) override;
    void drawResults(std::vector<Result> Results, cv::Mat &RawImg) override;
    void showResults(std::vector<Result> Results, const cv::Mat &RawImg) override;
    static bool buildEngineFromOnnx(const std::string &OnnxFilePath, const std::string &EngineSavePath);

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

    cudaStream_t stream;

    float *pInputBuffer;
    float *pOutputBuffer;
    uint8_t *pRawImgBuffer;
    int rawImgW;
    int rawImgH;
    int groupNum;

    bool init(const char *InputName, const char *OutputName);
    void preprocess(const cv::Mat &RawImg);
    std::vector<Result> postprocess(const float &nms_limit, const float &conf_limit);
};