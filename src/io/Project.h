#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
struct sqlite3;
namespace jtfcl {
juce::String makeWatermarkId(int digits = 12);
class IdRegistry {
public:
  explicit IdRegistry(const juce::File& db);
  ~IdRegistry();
  bool reserve(const juce::String& id); // false if taken
  juce::String create();
private:
  ::sqlite3* db = nullptr;
};
struct AudioData { juce::AudioBuffer<float> buffer; double sampleRate = 0; int bits = 0; juce::StringPairArray metadata {}; juce::String watermarkId {}; };
bool isWatermarkId(const juce::String&);
AudioData loadAudio(const juce::File&);
void exportWav(const AudioData&, const juce::File& target, const juce::File& source, int bits, const juce::String& id = {});
struct Project {
  juce::String watermarkId, sourcePath;
  double sampleRate = 0; int bits = 0, channels = 0;
  void save(const juce::File&) const;
  static Project load(const juce::File&);
};
}
