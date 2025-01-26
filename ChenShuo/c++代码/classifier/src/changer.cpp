#include <classifier.hpp>
#include <fstream>
#include <NvInfer.h>
#include <NvOnnxParser.h>
#include <string>
#include <sstream>

// kINTERNAL_ERROR = 0,
// kERROR = 1,
// kWARNING = 2,
// kINFO = 3,
// kVERBOSE = 4,

bool Classifier::buildEngineFromOnnx(const std::string &OnnxFilePath, const std::string &EngineSavePath)
{
    CLogger temp_logger;
    nvinfer1::IBuilder *pbuilder = nvinfer1::createInferBuilder(temp_logger);
    if (!pbuilder)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法创建builder");
        return false;
    }

    nvinfer1::INetworkDefinition *pnetwork = pbuilder->createNetworkV2(
        1U << static_cast<uint32_t>(nvinfer1::NetworkDefinitionCreationFlag::kEXPLICIT_BATCH));
    if (!pnetwork)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法创建network");
        delete pbuilder;
        return false;
    }

    nvonnxparser::IParser *pparser = nvonnxparser::createParser(*pnetwork, temp_logger);
    if (!pparser)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法创建parser");
        delete pbuilder, pnetwork;
        return false;
    }
    if (!pparser->parseFromFile(OnnxFilePath.c_str(), static_cast<int>(CLogger::Severity::kWARNING)))
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法解析onnx");
        delete pbuilder, pnetwork, pparser;
        return false;
    };

    nvinfer1::IBuilderConfig *pconfig = pbuilder->createBuilderConfig();
    if (!pconfig)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法创建config");
        delete pbuilder, pnetwork, pparser;
        return false;
    }

    //! 运行脚本可求最优参
    pconfig->setMemoryPoolLimit(nvinfer1::MemoryPoolType::kWORKSPACE, 1 << 27); // 128MiB
    temp_logger.log(CLogger::Severity::kINFO, (std::string("分配工作空间大小") + std::to_string(1 << (27 - 20)) + std::string("MB")).c_str());
    if (pbuilder->platformHasFastFp16())
    {
        pconfig->setFlag(nvinfer1::BuilderFlag::kFP16);
        temp_logger.log(CLogger::Severity::kINFO, "平台支持FP16精度，已使用");
    }

    nvinfer1::ICudaEngine *pengine = pbuilder->buildEngineWithConfig(*pnetwork, *pconfig);
    if (!pengine)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法创建engine");
        delete pbuilder, pnetwork, pparser, pconfig;
        return false;
    }

    nvinfer1::IHostMemory *pengineData = pengine->serialize();
    if (!pengineData)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法序列化engine");
        delete pbuilder, pnetwork, pparser, pconfig, pengine;
        return false;
    }

    std::ofstream engine_file(EngineSavePath, std::ios::binary);
    if (!engine_file)
    {
        temp_logger.log(CLogger::Severity::kERROR, "无法打开engine保存地址");
        delete pbuilder, pnetwork, pparser, pconfig, pengine, pengineData;
        return false;
    }

    engine_file.write(static_cast<const char *>(pengineData->data()), pengineData->size());
    engine_file.close();
    temp_logger.log(CLogger::Severity::kINFO, "转换成功！");

    // 获取输入和输出名称
    for (int i = 0; i < pnetwork->getNbInputs(); i++)
    {
        std::stringstream temp_str;
        temp_str << "Input " << i << ": " << pnetwork->getInput(i)->getName();
        temp_logger.log(CLogger::Severity::kINFO,temp_str.str().c_str());
    }
    for (int i = 0; i < pnetwork->getNbOutputs(); i++)
    {
        std::stringstream temp_str;
        temp_str << "Output " << i << ": " << pnetwork->getOutput(i)->getName();
        temp_logger.log(CLogger::Severity::kINFO,temp_str.str().c_str());
    }

    delete pbuilder, pnetwork, pparser, pconfig, pengine, pengineData;
    return true;
}