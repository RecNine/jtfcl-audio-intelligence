#pragma once
#include <span>
namespace jtfcl {
// Contract for all DSP modules. process() must be realtime-safe.
struct Processor {
  virtual ~Processor() = default;
  virtual void prepare(double sampleRate, int maxBlock, int channels) = 0;
  virtual void process(std::span<float* const> channels, int numSamples) noexcept = 0;
  virtual void reset() noexcept = 0;
};
}
