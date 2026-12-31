#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Project.h"
#include "Report.h"
#include "Separator.h"
namespace jtfcl {
namespace detail {
inline void message(const juce::String& title, const juce::String& text) {
  juce::AlertWindow::showAsync(juce::MessageBoxOptions().withTitle(title).withMessage(text).withButton("OK"), nullptr);
}
// The separation model needs stereo at 44.1 kHz.
inline juce::AudioBuffer<float> toModelFormat(const juce::AudioBuffer<float>& in, double rate) {
  const double ratio = rate / 44100.0;
  const int frames = (int) (in.getNumSamples() / ratio);
  juce::AudioBuffer<float> out(2, frames);
  for (int c = 0; c < 2; ++c) {
    const int source = juce::jmin(c, in.getNumChannels() - 1);
    if (rate == 44100.0) out.copyFrom(c, 0, in, source, 0, frames);
    else {
      juce::LagrangeInterpolator resampler;
      resampler.process(ratio, in.getReadPointer(source), out.getWritePointer(c), frames, in.getNumSamples(), 0);
    }
  }
  return out;
}
// Runs in the background with a progress window and deletes itself.
class SeparationTask : public juce::ThreadWithProgressWindow {
public:
  SeparationTask(juce::File m, juce::File in, juce::File dir, int what)
    : ThreadWithProgressWindow(tr2("Separating vocals...", "Vocal wird getrennt..."), true, true, 60000),
      model(m), input(in), folder(dir), choice(what) {}
  void run() override {
    try {
      auto audio = loadAudio(input);
      const auto mix = toModelFormat(audio.buffer, audio.sampleRate);
      auto stems = separate(model, mix, 44100.0, [this](double p) { setProgress(p); return !threadShouldExit(); });
      audio.sampleRate = 44100.0;
      auto write = [&](juce::AudioBuffer<float>& buffer, const char* suffix) {
        const auto target = folder.getChildFile(input.getFileNameWithoutExtension() + " - " + suffix + ".wav").getNonexistentSibling();
        audio.buffer.makeCopyOf(buffer);
        exportWav(audio, target, input, 24, audio.watermarkId);
        result << "\n" << target.getFileName();
      };
      if (choice != 2) write(stems.vocals, "Vocals");
      if (choice != 1) write(stems.instrumental, "Instrumental");
    } catch (const std::exception& e) { error = e.what(); }
  }
  void threadComplete(bool cancelled) override {
    if (!cancelled) {
      if (error.isNotEmpty()) detail::message(tr2("Error", "Fehler"), error);
      else detail::message(tr2("Saved to ", "Gespeichert in ") + folder.getFullPathName(), result);
    }
    delete this;
  }
private:
  juce::File model, input, folder;
  int choice; // 1 vocals, 2 instrumental, 3 both
  juce::String result, error;
};
inline void pick(const juce::String& title, const juce::String& pattern, int flags, std::function<void(juce::File)> then) {
  auto chooser = std::make_shared<juce::FileChooser>(title, juce::File(), pattern);
  chooser->launchAsync(flags, [chooser, then](const juce::FileChooser& c) {
    if (c.getResult() != juce::File()) then(c.getResult());
  });
}
}

// Model file (remembered), audio file, what to export, target folder.
inline void startSeparation() {
  using Browser = juce::FileBrowserComponent;
  const int openFile = Browser::openMode | Browser::canSelectFiles;
  const auto memory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("JTFCL/model.txt");
  const juce::File model(memory.loadFileAsString());
  if (!model.existsAsFile()) {
    detail::pick(tr2("Choose the model file (htdemucs-wet.onnx)", "Modelldatei w\xc3\xa4hlen (htdemucs-wet.onnx)"), "*.onnx", openFile,
                 [memory](juce::File chosen) {
      memory.getParentDirectory().createDirectory();
      memory.replaceWithText(chosen.getFullPathName());
      startSeparation();
    });
    return;
  }
  detail::pick(tr2("Choose the song", "Song w\xc3\xa4hlen"), "*.wav;*.aif;*.aiff;*.flac;*.mp3", openFile, [model](juce::File song) {
    // MessageBoxOptions shows no buttons at all with four of them, so build the window directly.
    auto* window = new juce::AlertWindow(tr2("What should be exported?", "Was soll exportiert werden?"),
      tr2("This takes several minutes and needs about 3 GB of memory.",
          "Das dauert einige Minuten und braucht etwa 3 GB Arbeitsspeicher."), juce::MessageBoxIconType::NoIcon);
    window->addButton(tr2("Vocals", "Nur Vocal"), 1);
    window->addButton(tr2("Instrumental", "Nur Instrumental"), 2);
    window->addButton(tr2("Both", "Beides"), 3);
    window->addButton(tr2("Cancel", "Abbrechen"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    window->enterModalState(true, juce::ModalCallbackFunction::create([model, song](int choice) {
      if (choice == 0) return;
      detail::pick(tr2("Choose the target folder", "Zielordner w\xc3\xa4hlen"), "*",
                   juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                   [model, song, choice](juce::File folder) { (new detail::SeparationTask(model, song, folder, choice))->launchThread(); });
    }), true);
  });
}
}
