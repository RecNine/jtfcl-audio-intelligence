#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Report.h"
#include <map>
namespace jtfcl {
struct Proposal { std::map<int, double> values; juce::String reasons; };

// Rules of thumb on the measurements, not a trained model. Keys are slider positions.
inline Proposal suggest(const AnalysisReport& a, const std::vector<float>& spectrum, double rate) {
  Proposal p;
  auto add = [&](const char* en, const char* de) { p.reasons << "- " << tr2(en, de) << "\n"; };
  double total = 0, bass = 0, highs = 0, upper = 0, top = 0;
  int spikes = 0;
  const double step = spectrum.empty() ? 0 : rate / (2.0 * (double) spectrum.size());
  for (size_t i = 1; i < spectrum.size(); ++i) {
    const double f = (double) i * step, power = std::pow(10.0, spectrum[i] / 10.0);
    total += power;
    if (f < 250) bass += power;
    if (f > 4000) highs += power;
    if (f > 10000 && f < 16000) upper += power / 6000;
    if (f > 16500 && f < 20000) top += power / 3500;
    // A narrow line far above both neighbourhoods.
    if (f > 2000 && i > 8 && i + 8 < spectrum.size() && spectrum[i] > -70
        && spectrum[i] > spectrum[i - 8] + 12 && spectrum[i] > spectrum[i + 8] + 12
        && spectrum[i] >= spectrum[i - 1] && spectrum[i] > spectrum[i + 1]) ++spikes;
  }
  if (a.clippedSamples > 10) { p.values[15] = 1.0; add("Clipping found: repair it.", "\xc3\x9c" "bersteuerungen gefunden: reparieren."); }
  if (spikes > 3) {
    p.values[7] = 6; p.values[16] = 0.3;
    add("Narrow peaks in the highs (possible metallic artefacts): smooth them.",
        "Schmale Spitzen in den H\xc3\xb6hen (m\xc3\xb6gliche metallische Artefakte): gl\xc3\xa4tten.");
  }
  if (total > 0 && highs / total > 0.2) { p.values[7] = 6; add("Very strong highs: soften.", "Sehr starke H\xc3\xb6hen: entsch\xc3\xa4rfen."); }
  if (rate >= 44100 && upper > 0 && top < upper * 0.01) {
    p.values[12] = 0.3;
    add("Highs end early (typical for AI or compressed files): add some air.",
        "H\xc3\xb6hen enden fr\xc3\xbch (typisch f\xc3\xbcr KI- oder komprimierte Dateien): etwas Luftigkeit.");
  }
  if (total > 0 && bass / total > 0.7) { p.values[0] = -2; add("A lot of bass: lower it a little.", "Sehr viel Bass: etwas absenken."); }
  if (a.crestDb > 14) { p.values[3] = -16; p.values[4] = 2; add("Large dynamics: compress gently.", "Gro\xc3\x9f" "e Dynamik: sanft komprimieren."); }
  if (a.correlation && *a.correlation < 0.3) { p.values[6] = 0.85; add("Very wide or out of phase: narrow it.", "Sehr breit oder phasig: etwas schm\xc3\xa4ler."); }
  if (a.integratedLufs && *a.integratedLufs < -15) {
    p.values[18] = juce::jmin(12.0, std::round((-14 - *a.integratedLufs) * 2) / 2);
    add("Quiet: raise towards -14 LUFS.", "Leise: in Richtung -14 LUFS anheben.");
  }
  if (p.reasons.isEmpty()) add("Nothing conspicuous: no changes.", "Nichts Auff\xc3\xa4lliges: keine \xc3\x84nderungen.");
  return p;
}

// Resets all knobs, then sets the proposed ones (sliders keep their creation order).
inline void applyProposal(juce::Component& panel, const Proposal& p) {
  int i = 0;
  for (auto* child : panel.getChildren())
    if (auto* s = dynamic_cast<juce::Slider*>(child)) {
      const auto found = p.values.find(i++);
      s->setValue(found != p.values.end() ? found->second : s->getDoubleClickReturnValue(), juce::dontSendNotification);
    }
}
}
