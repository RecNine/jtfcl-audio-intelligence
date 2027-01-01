#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Report.h"
#include "jtfcl/Compressor.h"
#include "jtfcl/Harshness.h"
#include "jtfcl/Mastering.h"
#include "jtfcl/Saturation.h"
#include "jtfcl/Stereo.h"
#if JTFCL_HAS_SEPARATION
 #include "SeparationTask.h"
#endif
namespace jtfcl {
struct Settings { double low = 0, mid = 0, high = 0, threshold = 0, ratio = 2, ceiling = -1; bool limit = true; double width = 1, deharsh = 0, drive = 0, character = 1; };
inline juce::AudioBuffer<float> process(const juce::AudioBuffer<float>& in, double rate, Settings s) {
  juce::AudioBuffer<float> out;
  out.makeCopyOf(in);
  const auto frames = (size_t) out.getNumSamples();
  std::span<float* const> channels(out.getArrayOfWritePointers(), (size_t) out.getNumChannels());
  tameHarshness(channels, frames, rate, s.deharsh);
  for (int c = 0; c < out.getNumChannels(); ++c) {
    std::span<float> x(out.getWritePointer(c), frames);
    applyEqBand(x, BandType::lowShelf, rate, 120, s.low);
    applyEqBand(x, BandType::peak, rate, 1000, s.mid, 0.8);
    applyEqBand(x, BandType::highShelf, rate, 8000, s.high);
    saturate(x, rate, static_cast<Character>(juce::roundToInt(s.character)), s.drive);
  }
  if (out.getNumChannels() == 2) applyWidth(out.getWritePointer(0), out.getWritePointer(1), frames, s.width);
  compress(channels, frames, rate, s.threshold, s.ratio);
  if (s.limit) limitTruePeak(channels, frames, rate, s.ceiling);
  return out;
}

// Sound controls as knobs, grouped into equalizer, dynamics, stereo/highs and character.
class MasterPanel : public juce::Component {
public:
  std::function<void()> onApply, onSwitch;
  MasterPanel() {
    const char* en[] { "Bass", "Mids", "Highs", "From dB", "Ratio", "Limit", "Width", "De-harsh", "Drive", "Type" };
    const char* de[] { "Bass", "Mitten", "H\xc3\xb6hen", "Ab dB", "Ratio", "Limit", "Breite", "Entsch\xc3\xa4rfen", "Anteil", "Typ" };
    const double range[count][4] { { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 },
                                   { -30, 0, 0.5, 0 }, { 1, 8, 0.1, 2 }, { -6, 0, 0.1, -1 }, { 0, 2, 0.05, 1 }, { 0, 12, 0.5, 0 },
                                   { 0, 1, 0.05, 0 }, { 1, 4, 1, 1 } };
    // The creation order is also the order in saved projects.
    for (int i = 0; i < count; ++i) {
      auto& s = sliders[i];
      s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
      s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 14);
      s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4fc3f7));
      s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
      s.setRange(range[i][0], range[i][1], range[i][2]);
      if (i == count - 1) s.textFromValueFunction = [](double v) {
        const char* names[] { "Tube", "Tape", "Transformer", "Console" };
        return juce::String(names[juce::jlimit(0, 3, juce::roundToInt(v) - 1)]);
      };
      s.setValue(range[i][3]);
      s.updateText();
      s.setDoubleClickReturnValue(true, range[i][3]);
      labels[i].setText(tr2(en[i], de[i]), juce::dontSendNotification);
      labels[i].setJustificationType(juce::Justification::centred);
      labels[i].setFont(juce::Font(12.0f));
      addAndMakeVisible(s);
      addAndMakeVisible(labels[i]);
    }
    limiter.setButtonText(tr2("Limiter on", "Limiter an"));
    limiter.setToggleState(true, juce::dontSendNotification);
    after.setButtonText(tr2("Play processed", "Bearbeitet h\xc3\xb6ren"));
    apply.setButtonText(tr2("Apply", "Anwenden"));
    apply.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2b6c8f));
    apply.onClick = [this] { if (onApply) onApply(); };
    after.onClick = [this] { if (onSwitch) onSwitch(); };
    for (auto* c : std::initializer_list<juce::Component*> { &limiter, &after, &apply }) addAndMakeVisible(c);
#if JTFCL_HAS_SEPARATION
    split.setButtonText(tr2("Separate vocals...", "Vocal trennen..."));
    split.onClick = [] { startSeparation(); };
    addAndMakeVisible(split);
#endif
  }
  Settings settings() const {
    return { sliders[0].getValue(), sliders[1].getValue(), sliders[2].getValue(), sliders[3].getValue(),
             sliders[4].getValue(), sliders[5].getValue(), limiter.getToggleState(), sliders[6].getValue(),
             sliders[7].getValue(), sliders[8].getValue(), sliders[9].getValue() };
  }
  bool processed() const { return after.getToggleState(); }
  void setProcessed(bool on) { after.setToggleState(on, juce::dontSendNotification); }
  void setReady(bool audio, bool result) { apply.setEnabled(audio); after.setEnabled(result); }
  void paint(juce::Graphics& g) override {
    const char* en[] { "Equalizer", "Dynamics", "Stereo, highs", "Analog character" };
    const char* de[] { "Equalizer", "Dynamik", "Stereo, H\xc3\xb6hen", "Analog-Charakter" };
    g.setFont(12.0f);
    for (int i = 0; i < 4; ++i) {
      g.setColour(juce::Colour(0xff1f232b));
      g.fillRoundedRectangle(groups[i].toFloat(), 8.0f);
      g.setColour(juce::Colours::grey);
      g.drawText(tr2(en[i], de[i]), groups[i].reduced(8, 1).removeFromTop(14), juce::Justification::centredLeft);
    }
  }
  void resized() override {
    auto area = getLocalBounds();
    auto side = area.removeFromRight(160).reduced(6, 0);
    apply.setBounds(side.removeFromTop(34));
    limiter.setBounds(side.removeFromTop(28));
    after.setBounds(side.removeFromTop(28));
    split.setBounds(side.removeFromBottom(34));
    const int unit = area.getWidth() / count;
    const int sizes[] { 3, 3, 2, 2 };
    int index = 0;
    for (int g = 0; g < 4; ++g) {
      groups[g] = area.removeFromLeft(unit * sizes[g]).reduced(2, 0);
      auto inner = groups[g].withTrimmedTop(14);
      const int width = inner.getWidth() / sizes[g];
      for (int k = 0; k < sizes[g]; ++k, ++index) {
        auto cell = inner.removeFromLeft(width);
        labels[index].setBounds(cell.removeFromTop(14));
        sliders[index].setBounds(cell);
      }
    }
  }
private:
  static constexpr int count = 10;
  juce::Slider sliders[count];
  juce::Label labels[count];
  juce::ToggleButton limiter, after;
  juce::TextButton apply, split;
  juce::Rectangle<int> groups[4];
};
}
