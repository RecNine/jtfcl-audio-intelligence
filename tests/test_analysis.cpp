#include "jtfcl/Analysis.h"
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>
#define CHECK(x) if (!(x)) { std::puts("FAIL: " #x); return 1; }
static std::vector<float> sine(double freq, double amp, double phase) {
  std::vector<float> v(48000 * 3);
  for (std::size_t i = 0; i < v.size(); ++i)
    v[i] = static_cast<float>(amp * std::sin(2 * std::numbers::pi * freq * static_cast<double>(i) / 48000 + phase));
  return v;
}
int main() {
  // Stereo 1 kHz sine at -23 dBFS peak measures -23 LUFS (EBU Tech 3341).
  auto a = sine(1000, std::pow(10.0, -23.0 / 20), 0);
  const float* st[] { a.data(), a.data() };
  auto r = jtfcl::analyseAudio(st, a.size(), 48000);
  CHECK(r.integratedLufs && std::abs(*r.integratedLufs + 23) < 0.1);
  CHECK(r.correlation && *r.correlation > 0.999);
  // Peaks between samples: sample peak -9 dB, true peak -6 dB.
  auto b = sine(12000, 0.5, std::numbers::pi / 4);
  const float* mono[] { b.data() };
  r = jtfcl::analyseAudio(mono, b.size(), 48000);
  CHECK(std::abs(r.samplePeakDb + 9.03) < 0.05);
  CHECK(std::abs(r.truePeakDb + 6.02) < 0.2);
  CHECK(!r.correlation && r.clippedSamples == 0);
  std::vector<float> silence(100, 0.0f);
  const float* q[] { silence.data() };
  CHECK(!jtfcl::analyseAudio(q, silence.size(), 48000).integratedLufs);
  std::puts("OK");
}
