// Command line check: jtfcl_separate model.onnx input vocals.wav instrumental.wav
#include "Project.h"
#include "Separator.h"
#include <cstdio>
int main(int argc, char** argv) {
  if (argc != 5) { std::puts("usage: model.onnx input vocals.wav instrumental.wav"); return 2; }
  auto file = [&](int i) { return juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[i])); };
  try {
    auto audio = jtfcl::loadAudio(file(2));
    auto stems = jtfcl::separate(file(1), audio.buffer, audio.sampleRate);
    jtfcl::AudioData out = audio;
    out.buffer.makeCopyOf(stems.vocals);
    jtfcl::exportWav(out, file(3), file(2), 24);
    out.buffer.makeCopyOf(stems.instrumental);
    jtfcl::exportWav(out, file(4), file(2), 24);
  } catch (const std::exception& e) { std::puts(e.what()); return 1; }
  std::puts("OK");
  return 0;
}
