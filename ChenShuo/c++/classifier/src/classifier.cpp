#include "classifier.hpp"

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