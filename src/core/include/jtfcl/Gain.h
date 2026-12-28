#pragma once
#include <span>
namespace jtfcl {
float dbToLinear(float db) noexcept;
void applyGain(std::span<float> samples, float db) noexcept;
float samplePeak(std::span<const float> samples) noexcept;
}
