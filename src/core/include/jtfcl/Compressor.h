#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
namespace jtfcl {
// Feed-forward peak compressor with linked channels. A threshold of 0 dB switches it off.
inline void compress(std::span<float* const> ch, std::size_t frames, double rate, double thresholdDb, double ratio,
                     double attackMs = 10, double releaseMs = 120) {
  if (thresholdDb >= 0 || ratio <= 1) return;
  const double attack = std::exp(-1.0 / (attackMs * 0.001 * rate)), release = std::exp(-1.0 / (releaseMs * 0.001 * rate));
  double reduction = 0; // current gain reduction in dB
  for (std::size_t i = 0; i < frames; ++i) {
    double peak = 1e-10;
    for (const float* x : ch) peak = std::max(peak, std::abs(static_cast<double>(x[i])));
    const double over = std::max(0.0, 20 * std::log10(peak) - thresholdDb);
    const double target = over * (1 - 1 / ratio);
    const double k = target > reduction ? attack : release;
    reduction = target + k * (reduction - target);
    const auto gain = static_cast<float>(std::pow(10.0, -reduction / 20));
    for (float* x : ch) x[i] *= gain;
  }
}
}
