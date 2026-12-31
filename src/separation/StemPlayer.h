#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../app/Player.h"
#include "Project.h"
#include "Report.h"
namespace jtfcl {
// Window to listen to the separated files. Switching keeps the position.
class StemPlayer : public juce::Component, private juce::ChangeListener {
public:
  StemPlayer(juce::File vocalsFile, juce::File instrumentalFile) {
    const juce::File files[] { vocalsFile, instrumentalFile };
    const char* en[] { "Vocals", "Instrumental" };
    const char* de[] { "Vocal", "Instrumental" };
    for (int i = 0; i < 2; ++i) {
      buttons[i].setButtonText(tr2(en[i], de[i]));
      buttons[i].setEnabled(files[i].existsAsFile());
      buttons[i].onClick = [this, file = files[i]] { play(file); };
      addAndMakeVisible(buttons[i]);
    }
    stop.setButtonText(tr2("Stop", "Stopp"));
    stop.onClick = [this] { if (playback.playing()) playback.toggle(); };
    addAndMakeVisible(stop);
    info.setText(tr2("Saved in ", "Gespeichert in ") + (vocalsFile != juce::File() ? vocalsFile : instrumentalFile).getParentDirectory().getFullPathName(),
                 juce::dontSendNotification);
    addAndMakeVisible(info);
    playback.addChangeListener(this);
    setSize(520, 130);
  }
  ~StemPlayer() override { playback.removeChangeListener(this); }
  void resized() override {
    auto area = getLocalBounds().reduced(12);
    info.setBounds(area.removeFromBottom(40));
    auto row = area.removeFromTop(44);
    const int width = row.getWidth() / 3;
    buttons[0].setBounds(row.removeFromLeft(width).reduced(4, 0));
    buttons[1].setBounds(row.removeFromLeft(width).reduced(4, 0));
    stop.setBounds(row.reduced(4, 0));
  }
  static void show(const juce::File& vocals, const juce::File& instrumental) {
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new StemPlayer(vocals, instrumental));
    options.dialogTitle = tr2("Listen to the tracks", "Spuren anh\xc3\xb6ren");
    options.dialogBackgroundColour = juce::Colour(0xff1d2027);
    options.resizable = false;
    options.launchAsync();
  }
private:
  void changeListenerCallback(juce::ChangeBroadcaster*) override { repaint(); }
  void play(const juce::File& file) {
    if (playback.playing()) playback.toggle();
    try {
      auto audio = loadAudio(file);
      playback.load(audio.buffer, audio.sampleRate);
      info.setText(file.getFileName(), juce::dontSendNotification);
      const auto error = playback.toggle();
      if (error.isNotEmpty()) info.setText(error, juce::dontSendNotification);
    } catch (const std::exception& e) { info.setText(e.what(), juce::dontSendNotification); }
  }
  juce::TextButton buttons[2], stop;
  juce::Label info;
  Playback playback;
};
}
