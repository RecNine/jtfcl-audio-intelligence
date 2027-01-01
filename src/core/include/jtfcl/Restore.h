#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>
namespace jtfcl {
// Replaces isolated spikes by a straight line. amount 0..1, 0 = off.
inline void deClick(std::span<float> x, double amount) {
  if (amount <= 0 || x.size() < 16) return;
  constexpr std::size_t block = 1024;
  const std::vector<float> in(x.begin(), x.end());
  std::vector<float> d(x.size(), 0.0f);
  for (std::size_t i = 1; i + 1 < x.size(); ++i) d[i] = std::abs(in[i] - 0.5f * (in[i - 1] + in[i + 1]));
  const auto factor = static_cast<float>(40 - 28 * std::min(amount, 1.0));
  for (std::size_t start = 0; start < x.size(); start += block) {
    const std::size_t end = std::min(start + block, x.size());
    std::vector<float> sorted(d.begin() + static_cast<std::ptrdiff_t>(start), d.begin() + static_cast<std::ptrdiff_t>(end));
    const auto middle = sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2);
    std::nth_element(sorted.begin(), middle, sorted.end());
    const float limit = std::max(0.02f, factor * *middle);
    for (std::size_t i = std::max<std::size_t>(start, 3); i < end && i + 3 < x.size(); ++i) {
      if (d[i] <= limit || d[i] < d[i - 1] || d[i] < d[i + 1]) continue;
      const float a = x[i - 3], b = x[i + 3];
      for (std::size_t k = 1; k < 6; ++k) x[i - 3 + k] = a + (b - a) * static_cast<float>(k) / 6.0f;
    }
  }
}

// Narrow notches at the mains frequency and three harmonics. frequency 0 = off.
inline void deHum(std::span<float> x, double rate, double frequency) {
  if (frequency <= 0) return;
  for (int h = 1; h <= 4; ++h) {
    const double w = 2 * std::numbers::pi * frequency * h / rate, alpha = std::sin(w) / 60, a0 = 1 + alpha;
    const double b1 = -2 * std::cos(w) / a0, a2 = (1 - alpha) / a0, b0 = 1 / a0;
    double z1 = 0, z2 = 0;
    for (float& v : x) {
      const double in = v, out = b0 * in + z1;
      z1 = b1 * in - b1 * out + z2;
      z2 = b0 * in - a2 * out;
      v = static_cast<float>(out);
    }
  }
}

// Rebuilds flat, clipped tops with a smooth curve. The result can exceed full
// scale, so a limiter has to follow. amount 0..1 blends the repair in.
inline void deClip(std::span<float> x, double amount) {
  if (amount <= 0 || x.size() < 8) return;
  float peak = 0;
  for (float v : x) peak = std::max(peak, std::abs(v));
  if (peak < 0.9f) return;
  const float limit = 0.995f * peak;
  for (std::size_t i = 2; i + 2 < x.size(); ++i) {
    if (std::abs(x[i]) < limit) continue;
    std::size_t end = i;
    while (end + 2 < x.size() && std::abs(x[end + 1]) >= limit && x[end + 1] * x[i] > 0) ++end;
    if (end - i >= 2) {
      const double n = static_cast<double>(end - i + 2);
      const double p0 = x[i - 1], p1 = x[end + 1];
      const double m0 = (x[i - 1] - x[i - 2]) * n, m1 = (x[end + 2] - x[end + 1]) * n;
      for (std::size_t k = i; k <= end; ++k) {
        const double t = static_cast<double>(k - i + 1) / n, t2 = t * t, t3 = t2 * t;
        const double y = (2 * t3 - 3 * t2 + 1) * p0 + (t3 - 2 * t2 + t) * m0 + (-2 * t3 + 3 * t2) * p1 + (t3 - t2) * m1;
        x[k] += static_cast<float>(amount * (y - x[k]));
      }
    }
    i = end;
  }
}
}
