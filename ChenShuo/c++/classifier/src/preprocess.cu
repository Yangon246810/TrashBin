#include <cuda_runtime.h>
#include <classifier.hpp>

__global__ void pixelPreprocess(uint8_t *__restrict Input, const int ImgW, const int ImgH, float *__restrict Output)
{
    // HWC
    int pixel_x = blockIdx.x * blockDim.x + threadIdx.x;
    int pixel_y = blockIdx.y * blockDim.y + threadIdx.y;

    int x1 = static_cast<int>(float(pixel_x) / 640 * ImgW);
    int x2 = x1 + 1;
    float w1 = float(pixel_x) / 640 * ImgW - x1;
    float w2 = 1.f - w1;

    int y1 = static_cast<int>(float(pixel_y) / 640 * ImgH);
    int y2 = y1 + 1;
    float h1 = float(pixel_y) / 640 * ImgH - y1;
    float h2 = 1.f - h1;

    float temp[3];
    for (uint8_t i = 0; i < 3; i++)
    {
        temp[i] = Input[3 * (x1 + y1 * ImgW) + i] * (w1 * h1) + Input[3 * (x2 + y1 * ImgW) + i] * (w2 * h1) + Input[3 * (x1 + y2 * ImgW) + i] * (w1 * h2) + Input[3 * (x2 + y2 * ImgW) + i] * (w2 * h2);
        temp[i] /= 255.0;
    }

    // HWC->CHW + bgr->rgb
    int output_idx = pixel_y * 640 + pixel_x;
    Output[output_idx] = temp[2];
    Output[output_idx + 640 * 640] = temp[1];
    Output[output_idx + 640 * 640 * 2] = temp[0];
}

void Classifier::preprocess(const cv::Mat &RawImg)
{
    cudaMemcpy(pRawImgBuffer, RawImg.data, rawImgW * rawImgH * 3 * sizeof(uint8_t), cudaMemcpyHostToDevice);

    constexpr int block_size = 16;
    constexpr int block_num = 640 / 16;

    // pixelPreprocess<<<dim3(block_num, block_num), dim3(block_size, block_size), 0, 0>>>(pRawImgBuffer, rawImgW, rawImgH, pInputBuffer);
    pixelPreprocess<<<dim3(block_num, block_num), dim3(block_size, block_size), 0, stream>>>(pRawImgBuffer, rawImgW, rawImgH, pInputBuffer);
    cudaStreamSynchronize(stream);
}