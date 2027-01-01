#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>
namespace jtfcl {
// Harmonic saturation with own, generic curves (no emulation of a specific device).
enum class Character { tube = 1, tape, transformer, console };

// All curves have a small-signal gain of 1.
inline double shape(Character c, double x, double g) {
  switch (c) {
    case Character::tube: { // asymmetric: adds even harmonics
      const double bias = 0.2, t = std::tanh(bias);
      return (std::tanh(g * x + bias) - t) / (g * (1 - t * t));
    }
    case Character::tape: return x / std::sqrt(1 + g * g * x * x);
    case Character::transformer: return std::atan(g * x) / g;
    default: { // console: gentle cubic curve
      const double u = std::clamp(g * x, -1.5, 1.5);
      return (u - u * u * u * 4.0 / 27.0) / g;
    }
  }
}

// drive 0..1, 0 = off. Runs at 8x the sample rate, then removes DC offset.
inline void saturate(std::span<float> x, double rate, Character character, double drive) {
  if (drive <= 0 || x.empty()) return;
  constexpr int factor = 8, half = 128, taps = 2 * half + 1;
  double h[taps], sum = 0; // windowed-sinc low-pass at 0.45 of the original rate
  for (int i = 0; i < taps; ++i) {
    const double t = (i - half) * 0.9 / factor;
    const double sinc = i == half ? 1.0 : std::sin(std::numbers::pi * t) / (std::numbers::pi * t);
    h[i] = sinc * (0.42 - 0.5 * std::cos(2 * std::numbers::pi * i / (taps - 1)) + 0.08 * std::cos(4 * std::numbers::pi * i / (taps - 1)));
    sum += h[i];
  }
  for (double& v : h) v /= sum;
  const auto frames = static_cast<std::ptrdiff_t>(x.size());
  std::vector<float> up(x.size() * factor, 0.0f);
  for (std::ptrdiff_t i = 0; i < frames; ++i)
    for (int k = 0; k < taps; ++k) {
      const auto m = i * factor + k - half;
      if (m >= 0 && m < frames * factor) up[static_cast<std::size_t>(m)] += static_cast<float>(factor * h[k] * x[static_cast<std::size_t>(i)]);
    }
  const double g = 1 + 5 * std::min(drive, 1.0);
  for (float& v : up) v = static_cast<float>(shape(character, v, g));
  for (std::ptrdiff_t n = 0; n < frames; ++n) {
    double y = 0;
    for (int j = 0; j < taps; ++j) {
      const auto m = n * factor + half - j;
      if (m >= 0 && m < frames * factor) y += h[j] * up[static_cast<std::size_t>(m)];
    }
    x[static_cast<std::size_t>(n)] = static_cast<float>(y);
  }
  const double r = std::exp(-2 * std::numbers::pi * 5 / rate); // 5 Hz DC blocker
  double in = 0, out = 0;
  for (float& v : x) {
    out = v - in + r * out;
    in = v;
    v = static_cast<float>(out);
  }
}
}
