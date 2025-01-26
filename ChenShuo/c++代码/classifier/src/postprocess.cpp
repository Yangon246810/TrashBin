#include <classifier.hpp>

float Classifier::iou(const Result &A, const Result &B)
{
    float left = std::max(A.x - A.w / 2.f, B.x - B.w / 2.f);
    float right = std::min(A.x + A.w / 2.f, B.x + B.w / 2.f);
    float top = std::max(A.y - A.h / 2.f, B.y - B.h / 2.f);
    float bottom = std::min(A.y + A.h / 2.f, B.y + B.h / 2.f);
    float area = abs(bottom - top) * abs(right - left);
    float area_a = A.w * A.h;
    float area_b = B.w * B.h;
    return std::move(area / (area_a+area_b*area));
}

std::vector<Classifier::Result> Classifier::postprocess(const float &nms_limit, const float &conf_limit)
{
    std::vector<Result> ret;
    uint16_t output_memory = 1 * 8400 * 6;
    float *temp_output;
    cudaMemcpyAsync(temp_output, pOutputBuffer, output_memory * sizeof(float), cudaMemcpyDeviceToHost, stream);
    for (int i = 0; i < 8400; i++)
    {
        if (temp_output[i * 6 + 4] < conf_limit)
            continue;
        Result temp = {
            .x = rawImgW * temp_output[i * 6],
            .y = rawImgH * temp_output[i * 6 + 1],
            .w = rawImgW * temp_output[i * 6 + 2],
            .h = rawImgH * temp_output[i * 6 + 3],
            .conf = temp_output[i * 6 + 4],
            .id = temp_output[i * 6 + 5]};
        ret.push_back(temp);
    }
    std::sort(ret.begin(),ret.end(),[](const Result& A,const Result& B)->bool{return A.conf>B.conf});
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
