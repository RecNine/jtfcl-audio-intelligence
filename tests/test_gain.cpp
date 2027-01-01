#include "jtfcl/Compressor.h"
#include "jtfcl/Gain.h"
#include "jtfcl/Mastering.h"
#include "jtfcl/Restore.h"
#include "jtfcl/Saturation.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>
#define CHECK(x) if (!(x)) { std::puts("FAIL: " #x); return 1; }
static std::vector<float> sine(double f, float amp) {
  std::vector<float> v(48000);
  for (std::size_t i = 0; i < v.size(); ++i)
    v[i] = amp * static_cast<float>(std::sin(2 * std::numbers::pi * f * static_cast<double>(i) / 48000 + 0.7));
  return v;
}
static float tailPeak(const std::vector<float>& v) { return jtfcl::samplePeak(std::span(v).subspan(24000)); }
int main() {
  std::array<float, 3> a{0.5f, -0.25f, 0.0f};
  jtfcl::applyGain(a, 6.0206f);
  CHECK(std::abs(jtfcl::samplePeak(a) - 1.0f) < 1e-4f);
  using jtfcl::BandType;
  auto low = sine(30, 0.1f);
  jtfcl::applyEqBand(low, BandType::lowShelf, 48000, 200, 6.0206);
  CHECK(std::abs(tailPeak(low) - 0.2f) < 0.005f);
  auto mid = sine(1000, 0.1f);
  jtfcl::applyEqBand(mid, BandType::peak, 48000, 1000, 6.0206);
  CHECK(std::abs(tailPeak(mid) - 0.2f) < 0.002f);
  auto high = sine(15000, 0.1f);
  jtfcl::applyEqBand(high, BandType::highShelf, 48000, 3000, 6.0206);
  CHECK(std::abs(tailPeak(high) - 0.2f) < 0.005f);
  for (double f : { 100.0, 997.0, 11000.0 }) {
    auto loud = sine(f, 1.4f);
    float* ch[] { loud.data() };
    jtfcl::limitTruePeak(ch, loud.size(), 48000, -1.0);
    const float* view[] { loud.data() };
    const auto r = jtfcl::analyseAudio(view, loud.size(), 48000);
    CHECK(r.truePeakDb <= -0.999 && r.truePeakDb > -3.0);
  }
  // 0 dBFS square wave, threshold -12 dB, ratio 4: 9 dB gain reduction.
  std::vector<float> square(48000, 1.0f);
  float* sq[] { square.data() };
  jtfcl::compress(sq, square.size(), 48000, -12, 4);
  CHECK(std::abs(square.back() - jtfcl::dbToLinear(-9)) < 0.001f);
  std::vector<float> off(100, 0.8f);
  float* o[] { off.data() };
  jtfcl::compress(o, off.size(), 48000, 0, 4);
  CHECK(off.back() == 0.8f);
  // Saturation: unity gain for quiet signals, no shift in time, no DC offset.
  for (int c = 1; c <= 4; ++c) {
    const auto type = static_cast<jtfcl::Character>(c);
    auto quiet = sine(1000, 0.001f);
    const auto original = quiet;
    jtfcl::saturate(quiet, 48000, type, 0.5);
    for (std::size_t i = 24000; i < 24100; ++i) CHECK(std::abs(quiet[i] - original[i]) < 0.00003f);
    auto loud = sine(1000, 0.8f);
    jtfcl::saturate(loud, 48000, type, 1.0);
    double dc = 0;
    for (std::size_t i = 24000; i < 48000; ++i) dc += loud[i];
    CHECK(std::abs(dc / 24000) < 0.002 && tailPeak(loud) < 0.8f);
  }
  // Restoration: click removed, hum suppressed, clipped tops rebuilt.
  auto click = sine(220, 0.3f);
  click[30000] += 0.6f;
  jtfcl::deClick(click, 0.5);
  CHECK(std::abs(click[30000] - sine(220, 0.3f)[30000]) < 0.02f);
  auto hum = sine(50, 0.5f);
  jtfcl::deHum(hum, 48000, 50);
  CHECK(jtfcl::samplePeak(std::span(hum).subspan(40000)) < 0.05f);
  auto clipped = sine(220, 1.4f);
  for (float& v : clipped) v = std::clamp(v, -1.0f, 1.0f);
  jtfcl::deClip(clipped, 1.0);
  CHECK(tailPeak(clipped) > 1.15f && tailPeak(clipped) < 1.6f);
  std::puts("OK");
}
