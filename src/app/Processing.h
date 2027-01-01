#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Profiles.h"
#include "Report.h"
#include "jtfcl/Compressor.h"
#include "jtfcl/Harshness.h"
#include "jtfcl/Mastering.h"
#include "jtfcl/Refine.h"
#include "jtfcl/Restore.h"
#include "jtfcl/Saturation.h"
#include "jtfcl/Spectral.h"
#include "jtfcl/Stereo.h"
namespace jtfcl {
struct Settings { double low = 0, mid = 0, high = 0, threshold = 0, ratio = 2, ceiling = -1; bool limit = true; double width = 1, deharsh = 0, drive = 0, character = 1, bass = 0, clarity = 0, air = 0, click = 0, hum = 0, clip = 0, resonance = 0, denoise = 0, gain = 0; };
inline juce::AudioBuffer<float> process(const juce::AudioBuffer<float>& in, double rate, Settings s) {
  juce::AudioBuffer<float> out;
  out.makeCopyOf(in);
  const auto frames = (size_t) out.getNumSamples();
  std::span<float* const> channels(out.getArrayOfWritePointers(), (size_t) out.getNumChannels());
  // Restoration comes first, before any sound shaping.
  for (int c = 0; c < out.getNumChannels(); ++c) {
    std::span<float> x(out.getWritePointer(c), frames);
    deClip(x, s.clip);
    deClick(x, s.click);
    deHum(x, rate, s.hum < 0.5 ? 0.0 : s.hum < 1.5 ? 50.0 : 60.0);
    spectralRepair(x, s.denoise, s.resonance);
  }
  tameHarshness(channels, frames, rate, s.deharsh);
  bassFoundation(channels, frames, rate, s.bass);
  for (int c = 0; c < out.getNumChannels(); ++c) {
    std::span<float> x(out.getWritePointer(c), frames);
    applyEqBand(x, BandType::lowShelf, rate, 120, s.low);
    applyEqBand(x, BandType::peak, rate, 1000, s.mid, 0.8);
    applyEqBand(x, BandType::highShelf, rate, 8000, s.high);
    midClarity(x, rate, s.clarity);
    saturate(x, rate, static_cast<Character>(juce::roundToInt(s.character)), s.drive);
    airLift(x, rate, s.air);
  }
  if (out.getNumChannels() == 2) applyWidth(out.getWritePointer(0), out.getWritePointer(1), frames, s.width);
  compress(channels, frames, rate, s.threshold, s.ratio);
  out.applyGain(dbToLinear((float) s.gain));
  if (s.limit) limitTruePeak(channels, frames, rate, s.ceiling);
  return out;
}

// Sound controls as knobs on two pages, with profiles as starting points.
class MasterPanel : public juce::Component {
public:
  std::function<void()> onApply, onSwitch;
  MasterPanel() {
    const char* en[] { "Bass", "Mids", "Highs", "From dB", "Ratio", "Limit", "Width", "De-harsh", "Drive", "Type", "Bass base", "Mid clarity", "Air", "De-click", "Hum filter", "De-clip", "Resonance", "De-noise", "Gain dB" };
    const char* de[] { "Bass", "Mitten", "H\xc3\xb6hen", "Ab dB", "Ratio", "Limit", "Breite", "Entsch\xc3\xa4rfen", "Anteil", "Typ", "Bass-Fundament", "Mitten-Klarheit", "Luftigkeit", "Entknacksen", "Brummfilter", "Clip-Reparatur", "Resonanzen", "Entrauschen", "Pegel dB" };
    const double range[count][4] { { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 }, { -12, 12, 0.5, 0 },
                                   { -30, 0, 0.5, 0 }, { 1, 8, 0.1, 2 }, { -6, 0, 0.1, -1 }, { 0, 2, 0.05, 1 }, { 0, 12, 0.5, 0 },
                                   { 0, 1, 0.05, 0 }, { 1, 4, 1, 1 }, { 0, 1, 0.05, 0 }, { 0, 1, 0.05, 0 }, { 0, 1, 0.05, 0 },
                                   { 0, 1, 0.05, 0 }, { 0, 2, 1, 0 }, { 0, 1, 0.05, 0 }, { 0, 1, 0.05, 0 }, { 0, 1, 0.05, 0 }, { 0, 12, 0.5, 0 } };
    // The creation order is also the order in saved projects.
    for (int i = 0; i < count; ++i) {
      auto& s = sliders[i];
      s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
      s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 14);
      s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4fc3f7));
      s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
      s.setRange(range[i][0], range[i][1], range[i][2]);
      if (i == 9) s.textFromValueFunction = [](double v) {
        const char* names[] { "Tube", "Tape", "Transformer", "Console" };
        return juce::String(names[juce::jlimit(0, 3, juce::roundToInt(v) - 1)]);
      };
      if (i == 14) s.textFromValueFunction = [](double v) {
        return v < 0.5 ? tr2("Off", "Aus") : juce::String(v < 1.5 ? "50 Hz" : "60 Hz");
      };
      s.setValue(range[i][3]);
      s.updateText();
      s.setDoubleClickReturnValue(true, range[i][3]);
      labels[i].setText(tr2(en[i], de[i]), juce::dontSendNotification);
      labels[i].setJustificationType(juce::Justification::centred);
      labels[i].setFont(juce::Font(12.0f));
      addChildComponent(s);
      addChildComponent(labels[i]);
    }
    limiter.setButtonText(tr2("Limiter on", "Limiter an"));
    limiter.setToggleState(true, juce::dontSendNotification);
    after.setButtonText(tr2("Play processed", "Bearbeitet h\xc3\xb6ren"));
    more.setButtonText(tr2("More modules", "Weitere Module"));
    apply.setButtonText(tr2("Apply", "Anwenden"));
    apply.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2b6c8f));
    apply.onClick = [this] { if (onApply) onApply(); };
    after.onClick = [this] { if (onSwitch) onSwitch(); };
    more.onClick = [this] { resized(); repaint(); };
    // The limiter must stay the first toggle: saved projects rely on it.
    for (auto* c : std::initializer_list<juce::Component*> { &limiter, &after, &more, &apply }) addAndMakeVisible(c);
    profile.setTextWhenNothingSelected(tr2("Choose profile", "Profil w\xc3\xa4hlen"));
    int id = 1;
    for (const auto& p : profiles) profile.addItem(p.name, id++);
    profile.onChange = [this] { useProfile(profile.getSelectedId() - 1); };
    addAndMakeVisible(profile);
  }
  Settings settings() const {
    auto v = [this](int i) { return sliders[i].getValue(); };
    return { v(0), v(1), v(2), v(3), v(4), v(5), limiter.getToggleState(), v(6), v(7), v(8), v(9), v(10), v(11), v(12), v(13), v(14), v(15), v(16), v(17), v(18) };
  }
  bool processed() const { return after.getToggleState(); }
  void setProcessed(bool on) { after.setToggleState(on, juce::dontSendNotification); }
  void setReady(bool audio, bool result) { apply.setEnabled(audio); after.setEnabled(result); }
  void paint(juce::Graphics& g) override {
    const char* en[] { "Equalizer", "Dynamics", "Stereo, highs", "Analog character", "Refinement", "Restoration", "Output" };
    const char* de[] { "Equalizer", "Dynamik", "Stereo, H\xc3\xb6hen", "Analog-Charakter", "Verfeinerung", "Restaurierung", "Ausgang" };
    g.setFont(12.0f);
    const bool second = more.getToggleState();
    for (int i = 0; i < (second ? 3 : 4); ++i) {
      const int title = second ? 4 + i : i;
      g.setColour(juce::Colour(0xff1f232b));
      g.fillRoundedRectangle(groups[i].toFloat(), 8.0f);
      g.setColour(juce::Colours::grey);
      g.drawText(tr2(en[title], de[title]), groups[i].reduced(8, 1).removeFromTop(14), juce::Justification::centredLeft);
    }
  }
  void resized() override {
    auto area = getLocalBounds();
    auto side = area.removeFromRight(160).reduced(6, 0);
    profile.setBounds(side.removeFromTop(26));
    apply.setBounds(side.removeFromTop(31).withTrimmedTop(3));
    limiter.setBounds(side.removeFromTop(25));
    after.setBounds(side.removeFromTop(25));
    more.setBounds(side.removeFromTop(25));
    const bool second = more.getToggleState();
    for (int i = 0; i < count; ++i) {
      sliders[i].setVisible((i >= firstPage) == second);
      labels[i].setVisible((i >= firstPage) == second);
    }
    const int pages[2][4] { { 3, 3, 2, 2 }, { 3, 5, 1, 0 } };
    const int unit = area.getWidth() / (second ? count - firstPage : firstPage);
    int index = second ? firstPage : 0;
    for (int g = 0; g < 4; ++g) {
      const int n = pages[second ? 1 : 0][g];
      groups[g] = area.removeFromLeft(unit * n).reduced(2, 0);
      auto inner = groups[g].withTrimmedTop(14);
      for (int k = 0, width = n ? inner.getWidth() / n : 0; k < n; ++k, ++index) {
        auto cell = inner.removeFromLeft(width);
        labels[index].setBounds(cell.removeFromTop(14));
        sliders[index].setBounds(cell);
      }
    }
  }
private:
  // Sets the sound controls. Restoration depends on the material and stays as it is.
  void useProfile(int p) {
    if (p < 0) return;
    for (int column = 0; column < 14; ++column) {
      const int i = column < 13 ? column : 18;
      sliders[i].setValue(profiles[p].v[(size_t) column], juce::dontSendNotification);
    }
  }
  static constexpr int count = 19, firstPage = 10;
  juce::Slider sliders[count];
  juce::Label labels[count];
  juce::ToggleButton limiter, after, more;
  juce::TextButton apply;
  juce::ComboBox profile;
  juce::Rectangle<int> groups[4];
};
}
