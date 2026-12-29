#pragma once
#include <optional>
#include <span>
#include <cstddef>
namespace jtfcl {
struct AnalysisReport {
  double samplePeakDb, truePeakDb, rmsDb, crestDb;
  std::optional<double> integratedLufs; // empty: too short or silent
  std::optional<double> correlation;    // stereo only
  std::size_t clippedSamples;
};
AnalysisReport analyseAudio(std::span<const float* const> channels, std::size_t frames, double sampleRate);
}
