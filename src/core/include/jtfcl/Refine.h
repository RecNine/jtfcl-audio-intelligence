#pragma once
#include "jtfcl/Compressor.h"
#include "jtfcl/Mastering.h"
#include <cmath>
#include <numbers>
#include <span>
#include <vector>
namespace jtfcl {
// Amounts run from 0 (off) to 1.

// Removes rumble below 25 Hz, centres the bass and evens out its level.
inline void bassFoundation(std::span<float* const> ch, std::size_t frames, double rate, double amount) {
  if (amount <= 0 || ch.empty()) return;
  const double rumble = std::exp(-2 * std::numbers::pi * 25 / rate), split = std::exp(-2 * std::numbers::pi * 120 / rate);
  std::vector<std::vector<float>> low(ch.size(), std::vector<float>(frames));
  for (std::size_t c = 0; c < ch.size(); ++c) {
    double in = 0, out = 0, lp = 0;
    for (std::size_t i = 0; i < frames; ++i) {
      const double x = ch[c][i];
      out = x - in + rumble * out;
      in = x;
      lp = (1 - split) * out + split * lp;
      low[c][i] = static_cast<float>(lp);
      ch[c][i] = static_cast<float>(out - lp); // everything above the bass
    }
  }
  if (ch.size() == 2)
    for (std::size_t i = 0; i < frames; ++i) {
      const float mid = 0.5f * (low[0][i] + low[1][i]);
      for (auto& l : low) l[i] += static_cast<float>(amount) * (mid - l[i]);
    }
  std::vector<float*> bands;
  for (auto& l : low) bands.push_back(l.data());
  compress(bands, frames, rate, -18, 1 + 2 * amount, 30, 200);
  for (std::size_t c = 0; c < ch.size(); ++c)
    for (std::size_t i = 0; i < frames; ++i) ch[c][i] += low[c][i];
}

// Less mud around 300 Hz, a little more presence around 3 kHz.
inline void midClarity(std::span<float> x, double rate, double amount) {
  applyEqBand(x, BandType::peak, rate, 300, -4 * amount, 1.0);
  applyEqBand(x, BandType::peak, rate, 3000, 2 * amount, 0.8);
}

// Gentle lift above 12 kHz.
inline void airLift(std::span<float> x, double rate, double amount) {
  applyEqBand(x, BandType::highShelf, rate, 12000, 4 * amount);
}
}
