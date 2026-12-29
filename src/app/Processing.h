#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Report.h"
#include "jtfcl/Mastering.h"
namespace jtfcl {
struct Settings { double low = 0, mid = 0, high = 0, ceiling = -1; bool limit = true; };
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
  if (s.limit) limitTruePeak({ out.getArrayOfWritePointers(), (size_t) out.getNumChannels() }, frames, rate, s.ceiling);
  return out;
}

// EQ and limiter controls with a before/after switch.
class MasterPanel : public juce::Component {
public:
  std::function<void()> onApply, onSwitch;
  MasterPanel() {
    const char* en[] { "Bass dB", "Mids dB", "Highs dB", "Ceiling dBTP" };
    const char* de[] { "Bass dB", "Mitten dB", "H\xc3\xb6hen dB", "Limit dBTP" };
    for (int i = 0; i < 4; ++i) {
      auto& s = sliders[i];
      s.setSliderStyle(juce::Slider::LinearHorizontal);
      s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 20);
      if (i < 3) s.setRange(-12, 12, 0.5); else s.setRange(-6, 0, 0.1);
      s.setValue(i < 3 ? 0.0 : -1.0);
      s.setDoubleClickReturnValue(true, i < 3 ? 0.0 : -1.0);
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
  Settings settings() const { return { sliders[0].getValue(), sliders[1].getValue(), sliders[2].getValue(), sliders[3].getValue(), limiter.getToggleState() }; }
  bool processed() const { return after.getToggleState(); }
  void setProcessed(bool on) { after.setToggleState(on, juce::dontSendNotification); }
  void setReady(bool audio, bool result) { apply.setEnabled(audio); after.setEnabled(result); }
  void resized() override {
    auto area = getLocalBounds();
    auto top = area.removeFromTop(area.getHeight() / 2);
    const int width = top.getWidth() / 4;
    for (int i = 0; i < 4; ++i) {
      auto cell = top.removeFromLeft(width).reduced(4, 0);
      labels[i].setBounds(cell.removeFromTop(18));
      sliders[i].setBounds(cell);
    }
    limiter.setBounds(area.removeFromLeft(160));
    apply.setBounds(area.removeFromLeft(160).reduced(4));
    after.setBounds(area.reduced(8, 0));
  }
private:
  juce::Slider sliders[4];
  juce::Label labels[4];
  juce::ToggleButton limiter, after;
  juce::TextButton apply;
};
}
