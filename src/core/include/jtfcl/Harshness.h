#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>
namespace jtfcl {
// Dynamic high-frequency tamer: lowers the range above about 4 kHz only while it
// is unusually strong compared with the whole signal. maxDb = 0 switches it off.
inline void tameHarshness(std::span<float* const> ch, std::size_t frames, double rate, double maxDb) {
  if (maxDb <= 0 || ch.empty()) return;
  const double split = std::exp(-2 * std::numbers::pi * 4000 / rate);
  const double attack = std::exp(-1.0 / (0.002 * rate)), release = std::exp(-1.0 / (0.060 * rate));
  std::vector<double> low(ch.size(), 0.0);
  double high = 0, full = 0;
  auto follow = [&](double& env, double in) {
    const double k = in > env ? attack : release;
    env = in + k * (env - in);
  };
  for (std::size_t i = 0; i < frames; ++i) {
    double peakHigh = 0, peakFull = 0;
    for (std::size_t c = 0; c < ch.size(); ++c) {
      const double x = ch[c][i];
      low[c] = (1 - split) * x + split * low[c];
      peakHigh = std::max(peakHigh, std::abs(x - low[c]));
      peakFull = std::max(peakFull, std::abs(x));
    }
    follow(high, peakHigh);
    follow(full, peakFull);
    // Reduce what exceeds a quarter (-12 dB) of the overall level.
    const double excess = high > 0.25 * full && full > 1e-6 ? 20 * std::log10(high / (0.25 * full)) : 0.0;
    const double gain = std::pow(10.0, -std::min(excess, maxDb) / 20);
    for (std::size_t c = 0; c < ch.size(); ++c)
      ch[c][i] = static_cast<float>(low[c] + (ch[c][i] - low[c]) * gain);
  }
}
}
