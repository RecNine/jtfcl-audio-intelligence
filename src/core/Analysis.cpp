#include "jtfcl/Analysis.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>
namespace jtfcl {
namespace {
constexpr double pi = std::numbers::pi;
double db(double x) { return 20.0 * std::log10(std::max(x, 1e-10)); }
struct Biquad {
  double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
  double run(double x) {
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};
// K-weighting (ITU-R BS.1770), recalculated for any sample rate.
Biquad shelf(double rate) {
  const double K = std::tan(pi * 1681.974450955533 / rate), Q = 0.7071752369554196;
  const double Vh = std::pow(10.0, 3.999843853973347 / 20.0), Vb = std::pow(Vh, 0.4996667741545416);
  const double a0 = 1 + K / Q + K * K;
  return { (Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
           2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 };
}
Biquad highpass(double rate) {
  const double K = std::tan(pi * 38.13547087602444 / rate), Q = 0.5003270373238773;
  const double a0 = 1 + K / Q + K * K;
  return { 1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 };
}
double loudness(double power) { return -0.691 + 10 * std::log10(power); }
// 4x oversampled peak using a windowed sinc interpolator.
double truePeak(const float* x, std::size_t n) {
  constexpr int half = 16;
  double h[3][2 * half];
  for (int p = 0; p < 3; ++p)
    for (int k = 0; k < 2 * half; ++k) {
      const double t = (p + 1) / 4.0 - (k - half + 1);
      h[p][k] = std::sin(pi * t) / (pi * t) * (0.5 + 0.5 * std::cos(pi * t / half));
    }
  double peak = 0;
  const auto size = static_cast<std::ptrdiff_t>(n);
  for (std::ptrdiff_t i = 0; i < size; ++i) {
    peak = std::max(peak, std::abs(static_cast<double>(x[i])));
    for (int p = 0; p < 3; ++p) {
      double y = 0;
      for (int k = 0; k < 2 * half; ++k) {
        const auto j = i + k - half + 1;
        if (j >= 0 && j < size) y += h[p][k] * x[j];
      }
      peak = std::max(peak, std::abs(y));
    }
  }
  return peak;
}
}
AnalysisReport analyseAudio(std::span<const float* const> ch, std::size_t frames, double rate) {
  AnalysisReport r{};
  double peak = 0, tp = 0, sum = 0;
  const auto step = static_cast<std::size_t>(rate / 10); // 100 ms
  std::vector<double> steps(step ? frames / step : 0, 0.0);
  for (const float* x : ch) {
    auto s = shelf(rate);
    auto hp = highpass(rate);
    for (std::size_t i = 0; i < frames; ++i) {
      const double v = x[i];
      peak = std::max(peak, std::abs(v));
      sum += v * v;
      if (std::abs(v) >= 0.9999) ++r.clippedSamples;
      const double w = hp.run(s.run(v));
      if (step && i / step < steps.size()) steps[i / step] += w * w / static_cast<double>(step);
    }
    tp = std::max(tp, truePeak(x, frames));
  }
  r.samplePeakDb = db(peak);
  r.truePeakDb = db(tp);
  r.rmsDb = db(std::sqrt(sum / std::max<double>(1.0, static_cast<double>(frames * ch.size()))));
  r.crestDb = r.samplePeakDb - r.rmsDb;
  // 400 ms blocks with 75 % overlap, absolute gate -70 LUFS, relative gate -10 LU.
  std::vector<double> blocks;
  for (std::size_t i = 0; i + 4 <= steps.size(); ++i) {
    const double p = (steps[i] + steps[i + 1] + steps[i + 2] + steps[i + 3]) / 4;
    if (p > 0 && loudness(p) > -70) blocks.push_back(p);
  }
  auto mean = [&](double gate) {
    double total = 0;
    std::size_t n = 0;
    for (double p : blocks) if (loudness(p) > gate) { total += p; ++n; }
    return n ? total / static_cast<double>(n) : 0.0;
  };
  if (!blocks.empty()) r.integratedLufs = loudness(mean(loudness(mean(-70)) - 10));
  if (ch.size() == 2) {
    double lr = 0, ll = 0, rr = 0;
    for (std::size_t i = 0; i < frames; ++i) {
      const double a = ch[0][i], b = ch[1][i];
      lr += a * b; ll += a * a; rr += b * b;
    }
    if (ll > 0 && rr > 0) r.correlation = lr / std::sqrt(ll * rr);
  }
  return r;
}
}
