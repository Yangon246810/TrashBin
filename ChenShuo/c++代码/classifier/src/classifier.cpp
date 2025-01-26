#include <classifier.hpp>
#include <fstream>
#include <assert.h>

Classifier::Classifier(const int &RawImgW, const int &RawImgH, const std::string &EngineSavePath, const std::string &ClassSavePath)
{
    // 初始化引擎
    std::fstream engine_file;
    engine_file.open(EngineSavePath, std::ios::in | std::ios::binary);
    assert(engine_file.is_open() && "引擎文件无法打开！");
    size_t engine_size = 0;
    engine_file.seekg(0, engine_file.end);
    engine_size = engine_file.tellg();
    engine_file.seekg(0, engine_file.beg);
    char *serialized_engine = new char[engine_size];
    engine_file.close();

    // 初始化日志记录器
    logger = CLogger();

    // 创建运行时管理、引擎、上下文（引擎实际接口）
    pRuntime = nvinfer1::createInferRuntime(logger);
    pEngine = pRuntime->deserializeCudaEngine(serialized_engine, engine_size);
    pContext = pEngine->createExecutionContext();
    delete[] serialized_engine;

    // 读取分类字典
    std::fstream classes_file;
    classes_file.open(EngineSavePath, std::ios::in);
    assert(classes_file.is_open() && "类别文件无法打开！");
    std::string temp_line;
    int idx = 0;
    while (getline(classes_file, temp_line))
    {
        labels.insert({idx, temp_line});
        idx++;
    }
    classes_file.close();

    stream = nullptr;
    pInputBuffer = nullptr;
    pOutputBuffer = nullptr;
    pRawImgBuffer = nullptr;
    isInit = false;

    rawImgW = RawImgW;
    rawImgH = RawImgH;
}

bool Classifier::init(const int &InputIndex, const int &OutputIndex)
{
    // 创建cuda流管理
    cudaStreamCreate(&stream);

    assert(pEngine->getNbIOTensors() == 2 && "引擎输入格式错误");

    nvinfer1::Dims input_dims;
    input_dims.nbDims = 4;
    input_dims.d[0] = 1;
    input_dims.d[1] = 3;
    input_dims.d[2] = 640;
    input_dims.d[3] = 640;
    pContext->setInputShape(pEngine->getIOTensorName(InputIndex), input_dims);
    uint16_t input_memory = 1 * 3 * 640 * 640;

    nvinfer1::Dims output_dims = pEngine->getTensorShape(pEngine->getIOTensorName(OutputIndex));
    uint16_t output_memory = 0;
    for (auto output_dim : output_dims.d)
    {
        output_memory *= output_dim;
    }
    // output_memory = 1*8400*6

    cudaMalloc(&pRawImgBuffer, rawImgW * rawImgH * 3 * sizeof(uint8_t));
    cudaMalloc(&pInputBuffer, input_memory * sizeof(float));
    cudaMalloc(&pOutputBuffer, output_memory * sizeof(float));

    pContext->setTensorAddress(pEngine->getIOTensorName(InputIndex), pInputBuffer);
    pContext->setTensorAddress(pEngine->getIOTensorName(OutputIndex), pOutputBuffer);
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
    delete pRuntime;
    delete pEngine;
    delete pContext;
}

std::vector<Classifier::Result> Classifier::getResult(const cv::Mat &RawImg, const float &nms_limit, const float &conf_limit)
{
    if (!isInit)
    {
        logger.log(CLogger::Severity::kERROR, "无法前处理，请先初始化！");
    }
    if (RawImg.cols != rawImgW | RawImg.rows != rawImgH != RawImg.type() != CV_8UC3)
    {
        logger.log(CLogger::Severity::kERROR, "图像不匹配");
    }
    preprocess(RawImg);
    pContext->enqueueV3(stream);
    cudaStreamSynchronize(stream);
    postprocess(nms_limit, conf_limit);
}
