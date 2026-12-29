#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <complex>
#include <numbers>
#include <vector>
namespace jtfcl {
// Plays the loaded buffer through the default output device.
class Playback : public juce::ChangeBroadcaster, private juce::ChangeListener {
public:
  Playback() {
    error = devices.initialiseWithDefaultDevices(0, 2);
    player.setSource(&transport);
    devices.addAudioCallback(&player);
    transport.addChangeListener(this);
  }
  ~Playback() override {
    transport.removeChangeListener(this);
    devices.removeAudioCallback(&player);
    player.setSource(nullptr);
    transport.setSource(nullptr);
  }
  // A buffer of the same length and rate (before/after) keeps the position.
  void load(juce::AudioBuffer<float>& buffer, double rate) {
    const bool same = buffer.getNumSamples() == frames && rate == sampleRate;
    const double position = same ? transport.getCurrentPosition() : 0.0;
    transport.stop();
    transport.setSource(nullptr);
    source = std::make_unique<juce::MemoryAudioSource>(buffer, true, false);
    transport.setSource(source.get(), 0, nullptr, rate);
    transport.setPosition(position);
    frames = buffer.getNumSamples();
    sampleRate = rate;
  }
  bool playing() const { return transport.isPlaying(); }
  // Returns an error text if there is no usable output device.
  juce::String toggle() {
    if (playing()) transport.stop();
    else {
      if (transport.getCurrentPosition() >= transport.getLengthInSeconds() - 0.05) transport.setPosition(0);
      transport.start();
    }
    return error;
  }
private:
  void changeListenerCallback(juce::ChangeBroadcaster*) override { sendChangeMessage(); }
  juce::AudioDeviceManager devices;
  juce::AudioSourcePlayer player;
  std::unique_ptr<juce::MemoryAudioSource> source;
  juce::AudioTransportSource transport;
  juce::String error;
  int frames = 0;
  double sampleRate = 0;
};

// Average power spectrum of the mono sum in dB (Hann window, radix-2 FFT).
inline std::vector<float> averageSpectrum(const juce::AudioBuffer<float>& b) {
  constexpr int size = 4096;
  std::vector<double> power(size / 2, 0.0);
  std::vector<std::complex<double>> x(size);
  int blocks = 0;
  for (int start = 0; start == 0 || start + size <= b.getNumSamples(); start += size / 2, ++blocks) {
    for (int i = 0; i < size; ++i) {
      double v = 0;
      if (start + i < b.getNumSamples())
        for (int c = 0; c < b.getNumChannels(); ++c) v += b.getSample(c, start + i) / b.getNumChannels();
      x[(size_t) i] = v * (0.5 - 0.5 * std::cos(2 * std::numbers::pi * i / size));
    }
    for (int i = 1, j = 0; i < size; ++i) {
      int bit = size >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) std::swap(x[(size_t) i], x[(size_t) j]);
    }
    for (int len = 2; len <= size; len <<= 1) {
      const auto step = std::polar(1.0, -2 * std::numbers::pi / len);
      for (int i = 0; i < size; i += len) {
        std::complex<double> w = 1.0;
        for (int k = 0; k < len / 2; ++k, w *= step) {
          const auto u = x[(size_t) (i + k)], v = x[(size_t) (i + k + len / 2)] * w;
          x[(size_t) (i + k)] = u + v;
          x[(size_t) (i + k + len / 2)] = u - v;
        }
      }
    }
    for (size_t i = 0; i < power.size(); ++i) power[i] += std::norm(x[i]);
  }
  std::vector<float> db(power.size());
  // 0 dB = full-scale sine.
  for (size_t i = 0; i < db.size(); ++i)
    db[i] = (float) (10 * std::log10(power[i] / blocks / (size * size / 16.0) + 1e-12));
  return db;
}

// Logarithmic frequency axis from 20 Hz to Nyquist, -100 to 0 dB.
inline void drawSpectrum(juce::Graphics& g, juce::Rectangle<int> area, const std::vector<float>& db, double rate) {
  if (db.empty() || rate <= 0) return;
  const double top = rate / 2;
  auto xFor = [&](double f) { return (float) (area.getX() + area.getWidth() * std::log(f / 20) / std::log(top / 20)); };
  g.setFont(11.0f);
  for (double f : { 100.0, 1000.0, 10000.0 }) {
    g.setColour(juce::Colours::white.withAlpha(0.15f));
    g.drawVerticalLine((int) xFor(f), (float) area.getY(), (float) area.getBottom());
    g.setColour(juce::Colours::grey);
    g.drawText(f < 1000 ? "100 Hz" : f < 10000 ? "1 kHz" : "10 kHz", (int) xFor(f) + 4, area.getY(), 60, 14, juce::Justification::left);
  }
  juce::Path path;
  for (int px = 0; px < area.getWidth(); ++px) {
    const double f = 20 * std::pow(top / 20, (double) px / area.getWidth());
    const auto bin = (size_t) juce::jlimit(0, (int) db.size() - 1, (int) (f / top * (double) db.size()));
    const float y = juce::jmap(juce::jlimit(-100.0f, 0.0f, db[bin]), -100.0f, 0.0f, (float) area.getBottom(), (float) area.getY());
    if (px == 0) path.startNewSubPath((float) area.getX(), y);
    else path.lineTo((float) (area.getX() + px), y);
  }
  g.setColour(juce::Colour(0xffffb74d));
  g.strokePath(path, juce::PathStrokeType(1.5f));
}
}
