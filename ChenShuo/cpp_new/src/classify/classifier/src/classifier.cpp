#include <classifier.hpp>
#include <fstream>
#include <assert.h>

Classifier::Classifier(const char *InputName, const char *OutputName, const int &RawImgW, const int &RawImgH, const std::string &EngineSavePath, const std::string &ClassSavePath)
{
    // 初始化引擎
    std::fstream engine_file;
    engine_file.open(EngineSavePath, std::ios::in | std::ios::binary);
    assert(engine_file.is_open() && "引擎文件无法打开！");
    size_t engine_size = 0;
    engine_file.seekg(0, engine_file.end);
    engine_size = engine_file.tellg();
    engine_file.seekg(0, engine_file.beg);
    std::vector<char> serialized_engine;
    serialized_engine.resize(engine_size);
    engine_file.read(serialized_engine.data(), engine_size);
    engine_file.close();

    // 初始化日志记录器
    logger = CLogger();

    // 创建运行时管理、引擎、上下文（引擎实际接口）
    pRuntime = nvinfer1::createInferRuntime(logger);
    pEngine = pRuntime->deserializeCudaEngine(serialized_engine.data(), engine_size);
    pContext = pEngine->createExecutionContext();

    // 读取分类字典
    std::fstream classes_file;
    classes_file.open(ClassSavePath, std::ios::in);
    assert(classes_file.is_open() && "类别文件无法打开！");
    std::string temp_line;
    int idx = 0;
    while (getline(classes_file, temp_line))
    {
        labels.emplace(idx, temp_line);
        idx++;
    }
    labelNum = idx;
    classes_file.close();

    pInputBuffer = nullptr;
    pOutputBuffer = nullptr;
    pRawImgBuffer = nullptr;
    isInit = false;

    rawImgW = RawImgW;
    rawImgH = RawImgH;
    groupNum = 8400;
    init(InputName, OutputName);
}

bool Classifier::init(const char *InputName, const char *OutputName)
{
    // 创建cuda流管理
    cudaStreamCreate(&stream);
#ifdef NANO
    if (pEngine->getNbBindings() != 2)
#else
    if (pEngine->getNbIOTensors() != 2)
#endif
    {
        logger.log(CLogger::Severity::kERROR, "引擎输入格式错误");
    }

    int input_memory = 1 * 3 * 640 * 640;
    nvinfer1::Dims input_dims;
    input_dims.nbDims = 4;
    input_dims.d[0] = 1;
    input_dims.d[1] = 3;
    input_dims.d[2] = 640;
    input_dims.d[3] = 640;
#ifdef NANO
    int input_idx = pEngine->getBindingIndex(InputName);
    if (!pEngine->bindingIsInput(input_idx))
    {
        return false;
    }
    pContext->setBindingDimensions(input_idx, input_dims);
    nvinfer1::Dims output_dims = pEngine->getBindingDimensions(pEngine->getBindingIndex(OutputName));
#else
    pContext->setInputShape(InputName, input_dims);
    nvinfer1::Dims output_dims = pEngine->getTensorShape(OutputName);
#endif

    int output_memory = 1;
    for (int i = 0; i < output_dims.nbDims; i++)
    {
        output_memory *= output_dims.d[i];
    }
    assert(output_memory == 1 * groupNum * (labelNum + 4));

    cudaMalloc(&pRawImgBuffer, rawImgW * rawImgH * 3 * sizeof(uint8_t));
    cudaMalloc(&pInputBuffer, input_memory * sizeof(float));
    cudaMalloc(&pOutputBuffer, output_memory * sizeof(float));

#ifndef NANO
    pContext->setTensorAddress(InputName, pInputBuffer);
    pContext->setTensorAddress(OutputName, pOutputBuffer);
#endif
    isInit = true;
    return true;
}

Classifier::~Classifier()
{
    if (isInit)
    {
        cudaFree(pRawImgBuffer);
        cudaFree(pInputBuffer);
        cudaFree(pOutputBuffer);
        cudaStreamDestroy(stream);
    }
    delete pContext;
    delete pEngine;
    delete pRuntime;
}

std::vector<Classifier::Result> Classifier::getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit,bool is_raw_data)
{
    if (!isInit)
    {
        logger.log(CLogger::Severity::kERROR, "无法前处理，请先初始化！");
        return std::vector<Result>();
    }
    if (RawImg.cols != rawImgW || RawImg.rows != rawImgH)
    {
        logger.log(CLogger::Severity::kERROR, "图像尺寸不匹配！");
        return std::vector<Result>();
    }
    if (RawImg.type() != CV_8UC3)
    {
        logger.log(CLogger::Severity::kERROR, "像素类型不匹配！");
        return std::vector<Result>();
    }

    preprocess(RawImg);
    cudaStreamSynchronize(stream);
#ifdef NANO
    void *temp[2] = {pInputBuffer,
                     pOutputBuffer};
    pContext->executeV2(temp);
#else
    pContext->enqueueV3(stream);
#endif
    cudaStreamSynchronize(stream);
    std::vector<Result> ret = postprocess(nms_limit, conf_limit,is_raw_data);
    return std::move(ret);
}

std::vector<Classifier::Result> Classifier::getAllResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit,bool is_raw_data)
{
    if (!isInit)
    {
        logger.log(CLogger::Severity::kERROR, "无法前处理，请先初始化！");
        return std::vector<Result>();
    }
    if (RawImg.cols != rawImgW || RawImg.rows != rawImgH)
    {
        logger.log(CLogger::Severity::kERROR, "图像尺寸不匹配！");
        return std::vector<Result>();
    }
    if (RawImg.type() != CV_8UC3)
    {
        logger.log(CLogger::Severity::kERROR, "像素类型不匹配！");
        return std::vector<Result>();
    }

    preprocess(RawImg);
    cudaStreamSynchronize(stream);
#ifdef NANO
    void *temp[2] = {pInputBuffer,
                     pOutputBuffer};
    pContext->executeV2(temp);
#else
    pContext->enqueueV3(stream);
#endif
    cudaStreamSynchronize(stream);
    std::vector<Result> ret = postprocessAll(is_raw_data);
    return std::move(ret);
}

std::vector<Classifier::Result> Classifier::pickNormalResults(const std::vector<Classifier::Result> &raw_results, const float &nms_limit, const float &conf_limit)
{
    std::vector<Result> condidates;
    for (auto &raw_result : raw_results)
    {
        if (raw_result.conf >= conf_limit)
        {
            condidates.push_back(raw_result);
        }
    }
    std::sort(condidates.begin(), condidates.end(), [](const Result &A, const Result &B) -> bool
              { return A.conf > B.conf; });
    for (int i = 0; i < condidates.size(); i++)
    {
        Result &a = condidates.at(i);
        for (int j = 1; (i + j) < condidates.size(); j++)
        {
            Result &b = condidates.at(j + i);
            if (iou(a, b) >= nms_limit)
            {
                condidates.erase(condidates.begin() + i + j);
                j--;
            }
        }
    }
}

void Classifier::showResults(std::vector<Result> Results, const cv::Mat &RawImg)
{
    cv::Mat temp;
    cv::resize(RawImg, temp, cv::Size(640, 640));
    for (auto result : Results)
    {
        cv::putText(temp, labels[static_cast<int>(result.id)], cv::Point(result.x, result.y), 1, 1, cv::Scalar(255, 255, 255));
        cv::putText(RawImg, std::to_string(result.conf), cv::Point(result.x, result.y + 20), 1, 1, cv::Scalar(255, 255, 255));
        cv::circle(temp, cv::Point(result.x, result.y), 2, cv::Scalar(255, 255, 255), 2);
        cv::rectangle(temp, cv::Point2f(result.x - result.w / 2.f, result.y - result.h / 2.f), cv::Point2f(result.x + result.w / 2.f, result.y + result.h / 2.f), cv::Scalar(255, 255, 255), 2);
    }
    cv::imshow("results", temp);
    while (cv::waitKey() != 'q')
        ;
}

void Classifier::drawResults(std::vector<Result> Results, cv::Mat &RawImg)
{
    
    for (auto result : Results)
    {
        cv::putText(RawImg, labels[static_cast<int>(result.id)], cv::Point(result.x, result.y), 1, 1, cv::Scalar(255, 255, 255));
        cv::putText(RawImg, std::to_string(result.conf), cv::Point(result.x, result.y + 20), 1, 1, cv::Scalar(255, 255, 255));
        cv::circle(RawImg, cv::Point(result.x, result.y), 2, cv::Scalar(255, 255, 255), 2);
        cv::rectangle(RawImg, cv::Point2f(result.x - result.w / 2.f, result.y - result.h / 2.f), cv::Point2f(result.x + result.w / 2.f, result.y + result.h / 2.f), cv::Scalar(255, 255, 255), 2);
    }
    double start_x = 0;
    while(start_x <= 640){
        cv::line(RawImg,cv::Point(start_x,0),cv::Point(start_x,640),cv::Scalar(255,0,0),1);
        start_x += 8;
    }
}