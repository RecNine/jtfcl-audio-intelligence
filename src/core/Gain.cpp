#include "jtfcl/Gain.h"
#include <algorithm>
#include <cmath>
namespace jtfcl {
float dbToLinear(float db) noexcept { return std::pow(10.0f, db / 20.0f); }
void applyGain(std::span<float> s, float db) noexcept {
  const float g = dbToLinear(db);
  for (auto& x : s) x *= g;
}
float samplePeak(std::span<const float> s) noexcept {
  float p = 0.0f;
  for (float x : s) p = std::max(p, std::abs(x));
  return p;
}
}
