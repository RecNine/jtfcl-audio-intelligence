#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <onnxruntime_cxx_api.h>
#include <algorithm>
#include <functional>
#include <stdexcept>
#include <thread>
#include <vector>
namespace jtfcl {
struct Stems { juce::AudioBuffer<float> vocals, instrumental; };

// HT-Demucs (ONNX): input [1, 2, 343980] at 44.1 kHz, output [1, 4, 2, 343980]
// in the order drums, bass, other, vocals. Instrumental = mix - vocals.
// progress(0..1) may return false to cancel.
inline Stems separate(const juce::File& model, const juce::AudioBuffer<float>& mix, double rate,
                      const std::function<bool(double)>& progress = {}) {
  if (mix.getNumChannels() != 2 || rate != 44100.0) throw std::runtime_error("Separation needs stereo audio at 44.1 kHz");
  Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "jtfcl");
  Ort::SessionOptions options;
  options.SetIntraOpNumThreads((int) std::max(1u, std::thread::hardware_concurrency() / 2));
  options.DisableCpuMemArena(); // otherwise memory use exceeds 4 GB
  options.DisableMemPattern();
#ifdef _WIN32
  Ort::Session session(env, model.getFullPathName().toWideCharPointer(), options);
#else
  Ort::Session session(env, model.getFullPathName().toRawUTF8(), options);
#endif
  constexpr int segment = 343980, stride = segment * 3 / 4, overlap = segment - stride;
  const int frames = mix.getNumSamples();
  Stems out;
  out.vocals.setSize(2, frames);
  out.vocals.clear();
  std::vector<float> input(2 * segment), weight((size_t) frames, 0.0f);
  const int64_t shape[] { 1, 2, segment };
  const char* inputs[] { "mix" };
  const char* outputs[] { "stems" };
  auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
  for (int start = 0; start < frames; start += stride) {
    if (progress && !progress((double) start / frames)) throw std::runtime_error("Cancelled");
    const int length = std::min(segment, frames - start);
    std::fill(input.begin(), input.end(), 0.0f);
    for (int c = 0; c < 2; ++c)
      std::copy_n(mix.getReadPointer(c, start), length, input.begin() + c * segment);
    auto tensor = Ort::Value::CreateTensor<float>(memory, input.data(), input.size(), shape, 3);
    auto result = session.Run(Ort::RunOptions { nullptr }, inputs, &tensor, 1, outputs, 1);
    const float* vocals = result[0].GetTensorData<float>() + 3 * 2 * segment;
    // Cross-fade overlapping segments with linear ramps.
    for (int i = 0; i < length; ++i) {
      const float w = std::min({ 1.0f, (float) (i + 1) / overlap, (float) (segment - i) / overlap });
      weight[(size_t) (start + i)] += w;
      for (int c = 0; c < 2; ++c) out.vocals.addSample(c, start + i, w * vocals[c * segment + i]);
    }
    if (start + length >= frames) break;
  }
  for (int c = 0; c < 2; ++c)
    for (int i = 0; i < frames; ++i) out.vocals.getWritePointer(c)[i] /= weight[(size_t) i];
  out.instrumental.makeCopyOf(mix);
  for (int c = 0; c < 2; ++c) out.instrumental.addFrom(c, 0, out.vocals, c, 0, frames, -1.0f);
  return out;
}
}
