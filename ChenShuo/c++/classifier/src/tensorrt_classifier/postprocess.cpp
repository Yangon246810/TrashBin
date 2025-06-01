#include "tensorrt_classifier/classifier.hpp"
#include <algorithm>

std::vector<Classifier::Result> tensorrtClassifier::postprocess(const float &nms_limit, const float &conf_limit)
{
    std::vector<Result> ret;
    int output_memory = 1 * groupNum * (labelNum + 4);
    float *temp_output;
    cudaMallocHost(&temp_output, output_memory * sizeof(float));
    cudaMemcpyAsync(temp_output, pOutputBuffer, output_memory * sizeof(float), cudaMemcpyDeviceToHost, stream);
    for (int i = 0; i < groupNum; i++)
    {
        Result temp;
        // tensorrt 内部已经自动把占比转成原来的尺寸对应数据(640*640)了，不需要再额外操作
        temp.x = temp_output[i + 0 * groupNum];
        temp.y = temp_output[i + 1 * groupNum];
        temp.w = temp_output[i + 2 * groupNum];
        temp.h = temp_output[i + 3 * groupNum];
        float classes_conf[labelNum];
        for (int j = 0; j < labelNum; j++)
        {
            classes_conf[j] = temp_output[i + (j + 4) * groupNum];
        }
        auto max_location = std::max_element(classes_conf, &(classes_conf[labelNum - 1]));
        if (*max_location >= conf_limit)
        {
            temp.id = std::distance(classes_conf, max_location);
            temp.conf = *max_location;
            ret.push_back(temp);
        }
    }
    cudaFreeHost(temp_output);
    std::sort(ret.begin(), ret.end(), [](const Result &A, const Result &B) -> bool
              { return A.conf > B.conf; });
    for (int i = 0; i < ret.size(); i++)
    {
        Result &a = ret.at(i);
        for (int j = 1; (i + j) < ret.size(); j++)
        {
            Result &b = ret.at(j + i);
            if (iou(a, b) >= nms_limit)
            {
                ret.erase(ret.begin() + i + j);
                j--;
            }
        }
    }
    return ret;
}
