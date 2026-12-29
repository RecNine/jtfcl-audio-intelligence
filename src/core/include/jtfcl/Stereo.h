#pragma once
#include <cstddef>
namespace jtfcl {
// Mid/side width: 0 = mono, 1 = unchanged, 2 = double side signal.
constexpr void widenSample(float& left, float& right, float width) noexcept {
  const float mid = 0.5f * (left + right), side = 0.5f * (left - right) * width;
  left = mid + side;
  right = mid - side;
}
inline void applyWidth(float* left, float* right, std::size_t frames, double width) noexcept {
  if (width == 1.0) return;
  for (std::size_t i = 0; i < frames; ++i) widenSample(left[i], right[i], static_cast<float>(width));
}
namespace detail {
constexpr bool widthWorks(float width, float expectedLeft, float expectedRight) {
  float l = 0.75f, r = 0.25f;
  widenSample(l, r, width);
  return l == expectedLeft && r == expectedRight;
}
static_assert(widthWorks(0.0f, 0.5f, 0.5f));
static_assert(widthWorks(1.0f, 0.75f, 0.25f));
static_assert(widthWorks(2.0f, 1.0f, 0.0f));
}
}
