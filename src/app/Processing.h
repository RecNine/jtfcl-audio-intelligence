#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Report.h"
#include "jtfcl/Compressor.h"
#include "jtfcl/Mastering.h"
#include "jtfcl/Stereo.h"
namespace jtfcl {
struct Settings { double low = 0, mid = 0, high = 0, threshold = 0, ratio = 2, ceiling = -1; bool limit = true; double width = 1; };
inline juce::AudioBuffer<float> process(const juce::AudioBuffer<float>& in, double rate, Settings s) {
  juce::AudioBuffer<float> out;
  out.makeCopyOf(in);
  const auto frames = (size_t) out.getNumSamples();
  for (int c = 0; c < out.getNumChannels(); ++c) {
    std::span<float> x(out.getWritePointer(c), frames);
    applyEqBand(x, BandType::lowShelf, rate, 120, s.low);
    applyEqBand(x, BandType::peak, rate, 1000, s.mid, 0.8);
    applyEqBand(x, BandType::highShelf, rate, 8000, s.high);
  }
  if (out.getNumChannels() == 2) applyWidth(out.getWritePointer(0), out.getWritePointer(1), frames, s.width);
  std::span<float* const> channels(out.getArrayOfWritePointers(), (size_t) out.getNumChannels());
  compress(channels, frames, rate, s.threshold, s.ratio);
  if (s.limit) limitTruePeak(channels, frames, rate, s.ceiling);
  return out;
}

// EQ, stereo width, compressor and limiter controls with a before/after switch.
class MasterPanel : public juce::Component {
public:
  std::function<void()> onApply, onSwitch;
  MasterPanel() {
    const char* en[] { "Bass dB", "Mids dB", "Highs dB", "Comp. from dB", "Comp. ratio", "Limit dBTP", "Stereo width" };
    const char* de[] { "Bass dB", "Mitten dB", "H\xc3\xb6hen dB", "Kompr. ab dB", "Kompr. Ratio", "Limit dBTP", "Stereobreite" };
    const double range[count][4] { { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 },
                                   { -30, 0, 0.5, 0 }, { 1, 8, 0.1, 2 }, { -6, 0, 0.1, -1 }, { 0, 2, 0.05, 1 } };
    for (int i = 0; i < count; ++i) {
      auto& s = sliders[i];
      s.setSliderStyle(juce::Slider::LinearHorizontal);
      s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
      s.setRange(range[i][0], range[i][1], range[i][2]);
      s.setValue(range[i][3]);
      s.setDoubleClickReturnValue(true, range[i][3]);
      labels[i].setText(tr2(en[i], de[i]), juce::dontSendNotification);
      addAndMakeVisible(s);
      addAndMakeVisible(labels[i]);
    }
    limiter.setButtonText(tr2("Limiter on", "Limiter an"));
    limiter.setToggleState(true, juce::dontSendNotification);
    after.setButtonText(tr2("Processed (off = original)", "Bearbeitet (aus = Original)"));
    apply.setButtonText(tr2("Apply", "Anwenden"));
    apply.onClick = [this] { if (onApply) onApply(); };
    after.onClick = [this] { if (onSwitch) onSwitch(); };
    for (auto* c : std::initializer_list<juce::Component*> { &limiter, &after, &apply }) addAndMakeVisible(c);
  }
  Settings settings() const {
    return { sliders[0].getValue(), sliders[1].getValue(), sliders[2].getValue(), sliders[3].getValue(),
             sliders[4].getValue(), sliders[5].getValue(), limiter.getToggleState(), sliders[6].getValue() };
  }
  bool processed() const { return after.getToggleState(); }
  void setProcessed(bool on) { after.setToggleState(on, juce::dontSendNotification); }
  void setReady(bool audio, bool result) { apply.setEnabled(audio); after.setEnabled(result); }
  void resized() override {
    auto area = getLocalBounds();
    auto top = area.removeFromTop(area.getHeight() / 2);
    const int width = top.getWidth() / count;
    for (int i = 0; i < count; ++i) {
      auto cell = top.removeFromLeft(width).reduced(2, 0);
      labels[i].setBounds(cell.removeFromTop(18));
      sliders[i].setBounds(cell);
    }
    limiter.setBounds(area.removeFromLeft(160));
    apply.setBounds(area.removeFromLeft(160).reduced(4));
    after.setBounds(area.reduced(8, 0));
  }
private:
  static constexpr int count = 7;
  juce::Slider sliders[count];
  juce::Label labels[count];
  juce::ToggleButton limiter, after;
  juce::TextButton apply;
};
}
