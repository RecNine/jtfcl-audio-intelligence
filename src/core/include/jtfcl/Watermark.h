#pragma once
#include "jtfcl/Spectral.h"
#include <array>
#include <cstdint>
#include <optional>
#include <random>
// Spread-spectrum audio watermark: 64 bits (sync, 40 bit number, CRC-16), one bit
// per 2048-sample frame as a tiny +/- pattern on the 1-8 kHz magnitudes.
// Limits: survives level changes and mild processing; it does not survive
// resampling or speed changes. Robustness is not guaranteed.
namespace jtfcl::watermark {
constexpr std::size_t size = 2048, hop = size / 2, first = 48, last = 370, period = 64;

inline std::uint16_t crc16(std::uint64_t value) {
  std::uint16_t crc = 0xFFFF;
  for (int i = 39; i >= 0; --i) {
    const bool bit = ((value >> i) & 1) ^ (crc >> 15);
    crc = static_cast<std::uint16_t>(crc << 1);
    if (bit) crc ^= 0x1021;
  }
  return crc;
}
inline std::vector<std::array<float, last - first>> chips() {
  std::mt19937 random(0x4A544643);
  std::vector<std::array<float, last - first>> c(period);
  for (auto& row : c)
    for (float& v : row) v = (random() & 1) ? 1.0f : -1.0f;
  return c;
}
inline double window(std::size_t i) { return std::sin(std::numbers::pi * (static_cast<double>(i) + 0.5) / size); }

// number must be below 2^40. Returns false if the audio is too short.
inline bool embed(std::span<float* const> ch, std::size_t frames, std::uint64_t number, double strengthDb = 0.8) {
  if (frames < period * hop + size) return false;
  const std::uint64_t word = (std::uint64_t { 0xA7 } << 56) | (number << 16) | crc16(number);
  const auto c = chips();
  std::vector<std::complex<double>> x(size);
  for (float* data : ch) {
    std::vector<double> out(frames + 2 * size, 0.0);
    for (std::size_t start = 0, f = 0; start < frames + hop; start += hop, ++f) {
      for (std::size_t i = 0; i < size; ++i) {
        const std::size_t j = start + i;
        x[i] = (j >= hop && j - hop < frames ? data[j - hop] : 0.0f) * window(i);
      }
      detail::fft(x, false);
      const std::size_t p = f % period;
      const double sign = (word >> (period - 1 - p)) & 1 ? 1.0 : -1.0;
      for (std::size_t k = first; k < last; ++k) {
        const double gain = std::pow(10.0, sign * c[p][k - first] * strengthDb / 20);
        x[k] *= gain;
        x[size - k] *= gain;
      }
      detail::fft(x, true);
      for (std::size_t i = 0; i < size; ++i) out[start + i] += x[i].real() / size * window(i);
    }
    for (std::size_t i = 0; i < frames; ++i) data[i] = static_cast<float>(out[i + hop]);
  }
  return true;
}

// Looks at the first 60 seconds (at 44.1 kHz) of the mono sum.
inline std::optional<std::uint64_t> detect(std::span<const float* const> ch, std::size_t frames) {
  frames = std::min<std::size_t>(frames, 44100 * 60);
  if (ch.empty() || frames < period * hop + size) return std::nullopt;
  std::vector<float> mono(frames, 0.0f);
  for (const float* data : ch)
    for (std::size_t i = 0; i < frames; ++i) mono[i] += data[i];
  const auto c = chips();
  std::vector<std::complex<double>> x(size);
  for (std::size_t offset = 0; offset < hop; offset += 128) {
    std::vector<std::array<double, period>> sum(period); // [shift][bit position]
    for (auto& s : sum) s.fill(0.0);
    for (std::size_t start = offset, f = 0; start + size <= frames; start += hop, ++f) {
      for (std::size_t i = 0; i < size; ++i) x[i] = mono[start + i] * window(i);
      detail::fft(x, false);
      std::array<double, last - first + 16> level;
      for (std::size_t k = 0; k < level.size(); ++k) level[k] = std::log(std::abs(x[first - 8 + k]) + 1e-9);
      std::array<double, period> score {};
      for (std::size_t k = 0; k < last - first; ++k) {
        double around = 0;
        for (std::size_t j = 0; j <= 16; ++j) around += level[std::min(k + j, level.size() - 1)];
        const double v = std::clamp(level[k + 8] - around / 17, -2.0, 2.0);
        for (std::size_t p = 0; p < period; ++p) score[p] += v * c[p][k];
      }
      for (std::size_t shift = 0; shift < period; ++shift) {
        const std::size_t p = (f + shift) % period;
        sum[shift][p] += score[p];
      }
    }
    for (const auto& s : sum) {
      std::uint64_t word = 0;
      for (double v : s) word = (word << 1) | (v > 0 ? 1u : 0u);
      const std::uint64_t number = (word >> 16) & 0xFFFFFFFFFFULL;
      if ((word >> 56) == 0xA7 && (word & 0xFFFF) == crc16(number)) return number;
    }
  }
  return std::nullopt;
}
}
