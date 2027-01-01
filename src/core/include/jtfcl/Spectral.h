#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>
namespace jtfcl {
namespace detail {
inline void fft(std::vector<std::complex<double>>& x, bool inverse) {
  const std::size_t n = x.size();
  for (std::size_t i = 1, j = 0; i < n; ++i) {
    std::size_t bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(x[i], x[j]);
  }
  for (std::size_t len = 2; len <= n; len <<= 1) {
    const auto step = std::polar(1.0, (inverse ? 2 : -2) * std::numbers::pi / static_cast<double>(len));
    for (std::size_t i = 0; i < n; i += len) {
      std::complex<double> w = 1.0;
      for (std::size_t k = 0; k < len / 2; ++k, w *= step) {
        const auto u = x[i + k], v = x[i + k + len / 2] * w;
        x[i + k] = u + v;
        x[i + k + len / 2] = u - v;
      }
    }
  }
}
}

// Spectral noise reduction and resonance control. Amounts 0..1, 0 = off.
// Noise: the quietest tenth of each frequency counts as the noise floor.
// Resonance: narrow peaks of the long-term spectrum are lowered, at most 9 dB.
inline void spectralRepair(std::span<float> x, double denoise, double resonance) {
  if ((denoise <= 0 && resonance <= 0) || x.empty()) return;
  constexpr std::size_t size = 2048, hop = size / 4, bins = size / 2 + 1;
  std::vector<float> in(x.size() + 2 * size, 0.0f);
  std::copy(x.begin(), x.end(), in.begin() + size);
  const std::size_t count = (in.size() - size) / hop + 1;
  std::vector<double> window(size);
  for (std::size_t i = 0; i < size; ++i) window[i] = 0.5 - 0.5 * std::cos(2 * std::numbers::pi * static_cast<double>(i) / size);
  std::vector<std::complex<double>> frame(size);
  auto transform = [&](std::size_t f) {
    for (std::size_t i = 0; i < size; ++i) frame[i] = in[f * hop + i] * window[i];
    detail::fft(frame, false);
  };
  std::vector<std::vector<float>> mags(bins, std::vector<float>(count));
  std::vector<double> average(bins, 0.0), noise(bins, 0.0), fixed(bins, 1.0);
  for (std::size_t f = 0; f < count; ++f) {
    transform(f);
    for (std::size_t k = 0; k < bins; ++k) {
      mags[k][f] = static_cast<float>(std::abs(frame[k]));
      average[k] += mags[k][f] / static_cast<double>(count);
    }
  }
  for (std::size_t k = 0; k < bins; ++k) {
    const auto tenth = mags[k].begin() + static_cast<std::ptrdiff_t>(count / 10);
    std::nth_element(mags[k].begin(), tenth, mags[k].end());
    noise[k] = *tenth;
  }
  if (resonance > 0)
    for (std::size_t k = 4; k < bins; ++k) {
      const std::size_t reach = std::max<std::size_t>(6, k / 8);
      const std::size_t lo = k > reach ? k - reach : 0, hi = std::min(bins - 1, k + reach);
      double around = 0;
      for (std::size_t j = lo; j <= hi; ++j) around += average[j];
      around /= static_cast<double>(hi - lo + 1);
      if (average[k] > 2.5 * around)
        fixed[k] = std::max(0.355, std::pow(2.5 * around / average[k], std::min(resonance, 1.0)));
    }
  const double amount = std::clamp(denoise, 0.0, 1.0), floorGain = std::pow(10.0, -18 * amount / 20);
  std::vector<double> out(in.size(), 0.0), last(bins, 1.0);
  for (std::size_t f = 0; f < count; ++f) {
    transform(f);
    for (std::size_t k = 0; k < bins; ++k) {
      const double mag = std::abs(frame[k]);
      double gain = std::max(floorGain, 1 - 2 * amount * noise[k] / (mag + 1e-12));
      gain = std::max(gain, 0.7 * last[k]); // slow release avoids chirping
      last[k] = gain;
      frame[k] *= gain * fixed[k];
      if (k > 0 && k < size / 2) frame[size - k] = std::conj(frame[k]);
    }
    detail::fft(frame, true);
    // Hann twice with 75 % overlap sums to 1.5.
    for (std::size_t i = 0; i < size; ++i) out[f * hop + i] += frame[i].real() * window[i] / (1.5 * size);
  }
  for (std::size_t i = 0; i < x.size(); ++i) x[i] = static_cast<float>(out[i + size]);
}
}
