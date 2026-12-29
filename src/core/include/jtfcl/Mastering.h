#pragma once
#include "jtfcl/Analysis.h"
#include "jtfcl/Gain.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>
namespace jtfcl {
// Filter formulas: Robert Bristow-Johnson, Audio EQ Cookbook.
enum class BandType { lowShelf, peak, highShelf };
inline void applyEqBand(std::span<float> x, BandType type, double rate, double freq, double gainDb, double q = 0.707) {
  if (gainDb == 0.0 || freq <= 0 || freq >= rate / 2) return;
  const double A = std::pow(10.0, gainDb / 40), w = 2 * std::numbers::pi * freq / rate;
  const double c = std::cos(w), alpha = std::sin(w) / (2 * q), s = 2 * std::sqrt(A) * alpha;
  double b0, b1, b2, a0, a1, a2;
  if (type == BandType::peak) {
    b0 = 1 + alpha * A; b1 = -2 * c; b2 = 1 - alpha * A;
    a0 = 1 + alpha / A; a1 = -2 * c; a2 = 1 - alpha / A;
  } else {
    const double d = type == BandType::lowShelf ? 1.0 : -1.0;
    b0 = A * ((A + 1) - d * (A - 1) * c + s);
    b1 = d * 2 * A * ((A - 1) - d * (A + 1) * c);
    b2 = A * ((A + 1) - d * (A - 1) * c - s);
    a0 = (A + 1) + d * (A - 1) * c + s;
    a1 = d * -2 * ((A - 1) + d * (A + 1) * c);
    a2 = (A + 1) + d * (A - 1) * c - s;
  }
  double z1 = 0, z2 = 0;
  for (float& v : x) {
    const double in = v, out = b0 / a0 * in + z1;
    z1 = b1 / a0 * in - a1 / a0 * out + z2;
    z2 = b2 / a0 * in - a2 / a0 * out;
    v = static_cast<float>(out);
  }
}

// Offline true-peak limiter with linked channels. The ceiling is guaranteed
// with respect to the meter in analyseAudio().
inline void limitTruePeak(std::span<float* const> ch, std::size_t frames, double rate, double ceilingDb) {
  if (ch.empty() || frames == 0) return;
  const float ceiling = dbToLinear(static_cast<float>(ceilingDb));
  std::vector<float> gain(frames, 1.0f);
  for (std::size_t i = 0; i < frames; ++i) {
    float peak = 0;
    for (const float* x : ch) {
      // Sample value plus a cubic estimate of the value halfway to the next sample.
      const float a = i > 0 ? x[i - 1] : 0, b = x[i];
      const float c = i + 1 < frames ? x[i + 1] : 0, d = i + 2 < frames ? x[i + 2] : 0;
      peak = std::max({ peak, std::abs(b), std::abs((9 * (b + c) - a - d) / 16) });
    }
    if (peak > ceiling) gain[i] = ceiling / peak;
  }
  const auto release = static_cast<float>(std::exp(-1.0 / (0.050 * rate)));
  const auto attack = static_cast<float>(std::exp(-1.0 / (0.0015 * rate)));
  for (std::size_t i = 1; i < frames; ++i) gain[i] = std::min(gain[i], 1 - (1 - gain[i - 1]) * release);
  for (std::size_t i = frames - 1; i-- > 0;) gain[i] = std::min(gain[i], 1 - (1 - gain[i + 1]) * attack);
  for (float* x : ch)
    for (std::size_t i = 0; i < frames; ++i) x[i] *= gain[i];
  // Safety stage: remove any overshoot the estimate missed.
  std::vector<const float*> view(ch.begin(), ch.end());
  const double over = analyseAudio(view, frames, rate).truePeakDb - ceilingDb;
  if (over > 0)
    for (float* x : ch) applyGain({ x, frames }, static_cast<float>(-over - 0.001));
}
}
