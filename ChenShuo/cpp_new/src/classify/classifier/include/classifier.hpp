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
    Classifier(const char *InputName, const char *OutputName, const int &RawImgW, const int &RawImgH, const std::string &EngineSavePath, const std::string &ClassSavePath);
    ~Classifier();
    bool init(const char *InputName, const char *OutputName);
    
    std::vector<Result> getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit,bool is_raw_data = true);
    std::vector<Classifier::Result> Classifier::getAllResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit, bool is_raw_data = true);
    std::vector<Classifier::Result> Classifier::pickNormalResults(const std::vector<Classifier::Result> &raw_results, const float &nms_limit, const float &conf_limit);

    void drawResults(std::vector<Result> Results, cv::Mat &RawImg);
    void showResults(std::vector<Result> Results, const cv::Mat &RawImg);
    static bool buildEngineFromOnnx(const std::string &OnnxFilePath, const std::string &EngineSavePath);
    static float iou(const Result &Result1, const Result &Result2);

    int labelNum;
    std::map<int, std::string> labels;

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

    void preprocess(const cv::Mat &RawImg);
    std::vector<Result> postprocess(const float &nms_limit, const float &conf_limit,bool is_raw_data = true);
    std::vector<Classifier::Result> Classifier::postprocessAll(bool is_raw_data = true);
};