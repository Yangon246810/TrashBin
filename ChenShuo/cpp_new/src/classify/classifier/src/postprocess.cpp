#include <classifier.hpp>
#include <algorithm>

float Classifier::iou(const Result &A, const Result &B)
{
    float left = std::max(A.x - A.w / 2.f, B.x - B.w / 2.f);
    float right = std::min(A.x + A.w / 2.f, B.x + B.w / 2.f);
    float top = std::max(A.y - A.h / 2.f, B.y - B.h / 2.f);
    float bottom = std::min(A.y + A.h / 2.f, B.y + B.h / 2.f);
    float area = abs(bottom - top) * abs(right - left);
    float area_a = A.w * A.h;
    float area_b = B.w * B.h;
    return std::move(area / (area_a + area_b - area));
}

std::vector<Classifier::Result> Classifier::postprocess(const float &nms_limit, const float &conf_limit,bool is_raw_data)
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
        if(is_raw_data)
        {
            temp.x = temp_output[i + 0 * groupNum] /640 * rawImgW;
            temp.y = temp_output[i + 1 * groupNum] /640* rawImgH;
            temp.w = temp_output[i + 2 * groupNum] /640* rawImgW;
            temp.h = temp_output[i + 3 * groupNum] /640* rawImgH;
        }
        else
        {
            temp.x = temp_output[i + 0 * groupNum];
            temp.y = temp_output[i + 1 * groupNum];
            temp.w = temp_output[i + 2 * groupNum];
            temp.h = temp_output[i + 3 * groupNum];
        }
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

std::vector<Classifier::Result> Classifier::postprocessAll(bool is_raw_data)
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
        if(is_raw_data)
        {
            temp.x = temp_output[i + 0 * groupNum] /640 * rawImgW;
            temp.y = temp_output[i + 1 * groupNum] /640* rawImgH;
            temp.w = temp_output[i + 2 * groupNum] /640* rawImgW;
            temp.h = temp_output[i + 3 * groupNum] /640* rawImgH;
        }
        else
        {
            temp.x = temp_output[i + 0 * groupNum];
            temp.y = temp_output[i + 1 * groupNum];
            temp.w = temp_output[i + 2 * groupNum];
            temp.h = temp_output[i + 3 * groupNum];
        }
        float classes_conf[labelNum];
        for (int j = 0; j < labelNum; j++)
        {
            classes_conf[j] = temp_output[i + (j + 4) * groupNum];
        }
        auto max_location = std::max_element(classes_conf, &(classes_conf[labelNum - 1]));
        if (*max_location >= 0)
        {
            temp.id = std::distance(classes_conf, max_location);
            temp.conf = *max_location;
            ret.push_back(temp);
        }
    }
    cudaFreeHost(temp_output);
    return ret;
}