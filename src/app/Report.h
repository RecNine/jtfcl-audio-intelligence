#pragma once
#include <juce_core/juce_core.h>
#include "jtfcl/Analysis.h"
#include <cmath>
#include <vector>
namespace jtfcl {
// English is the primary language, German the second; follows the system setting.
inline juce::String tr2(const char* en, const char* de) {
  static const bool german = juce::SystemStats::getUserLanguage().startsWithIgnoreCase("de");
  return juce::String::fromUTF8(german ? de : en);
}

// Plain-language report. Thresholds are rules of thumb, not standards.
inline juce::String makeReport(const juce::String& file, const AnalysisReport& a, const std::vector<float>& spectrum, double rate) {
  auto n = [](double v) { return juce::String(v, 1); };
  juce::String r, hints;
  r << tr2("Analysis report: ", "Analysebericht: ") << file << "\n\n";
  r << tr2("Loudness: ", "Lautheit: ") << (a.integratedLufs ? n(*a.integratedLufs) + " LUFS" : tr2("not measurable", "nicht messbar")) << "\n";
  if (a.integratedLufs && *a.integratedLufs > -9)
    hints << tr2("- Very loud. Streaming services usually turn such masters down.\n",
                 "- Sehr laut. Streamingdienste regeln so etwas meist herunter.\n");
  if (a.integratedLufs && *a.integratedLufs < -20)
    hints << tr2("- Quiet compared with typical releases.\n", "- Leise im Vergleich zu \xc3\xbc" "blichen Ver\xc3\xb6" "ffentlichungen.\n");
  r << "True Peak: " << n(a.truePeakDb) << " dBTP\n";
  if (a.truePeakDb > -1)
    hints << tr2("- Little headroom: keep true peak at -1 dBTP or lower.\n",
                 "- Wenig Reserve: True Peak besser auf -1 dBTP oder darunter.\n");
  r << tr2("Dynamics (crest factor): ", "Dynamik (Crest-Faktor): ") << n(a.crestDb) << " dB\n";
  if (a.crestDb < 8)
    hints << tr2("- Heavily compressed or limited.\n", "- Stark komprimiert oder limitiert.\n");
  r << tr2("Stereo correlation: ", "Stereo-Korrelation: ") << (a.correlation ? juce::String(*a.correlation, 2) : juce::String("-")) << "\n";
  if (a.correlation && *a.correlation < 0)
    hints << tr2("- Possible phase problem; check in mono.\n", "- M\xc3\xb6gliches Phasenproblem; in Mono pr\xc3\xbc" "fen.\n");
  r << tr2("Clipped samples: ", "\xc3\x9c" "bersteuerte Samples: ") << juce::String((juce::int64) a.clippedSamples) << "\n";
  if (a.clippedSamples > 0)
    hints << tr2("- Clipping found; use a cleaner source if possible.\n",
                 "- \xc3\x9c" "bersteuerung gefunden; wenn m\xc3\xb6glich eine sauberere Quelle nutzen.\n");
  double band[3] {}, total = 0;
  for (size_t i = 1; i < spectrum.size(); ++i) {
    const double f = (double) i * rate / (2.0 * (double) spectrum.size());
    const double p = std::pow(10.0, spectrum[i] / 10.0);
    band[f < 250 ? 0 : f < 4000 ? 1 : 2] += p;
    total += p;
  }
  if (total > 0) {
    auto pc = [&](int i) { return juce::String(juce::roundToInt(100 * band[i] / total)) + " %"; };
    r << tr2("Energy: bass (below 250 Hz) ", "Energie: Bass (unter 250 Hz) ") << pc(0)
      << tr2(", mids ", ", Mitten ") << pc(1) << tr2(", highs (above 4 kHz) ", ", H\xc3\xb6hen (\xc3\xbc" "ber 4 kHz) ") << pc(2) << "\n";
  }
  r << "\n" << tr2("Notes (rules of thumb, trust your ears):", "Hinweise (Faustregeln, das Geh\xc3\xb6r entscheidet):") << "\n"
    << (hints.isEmpty() ? tr2("- Nothing conspicuous in these measurements.\n", "- Keine Auff\xc3\xa4lligkeiten in diesen Messwerten.\n") : hints);
  return r;
}
}
