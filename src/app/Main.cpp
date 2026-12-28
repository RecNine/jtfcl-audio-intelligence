#include <juce_audio_utils/juce_audio_utils.h>
#include "Project.h"
using namespace juce;

class Home : public Component, private ChangeListener {
public:
  Home() {
    formats.registerBasicFormats();
    thumb.addChangeListener(this);
    for (auto* b : { &import, &open, &save, &render }) addAndMakeVisible(b);
    import.onClick = [this] { choose("*.wav;*.aif;*.aiff;*.flac;*.mp3", false, [this](File f) {
      loadAsync(f, [this, f](jtfcl::AudioData d) {
      auto id = d.watermarkId;
      if (id.isEmpty()) id = registry.create(); else registry.reserve(id);
      project = { id, f.getFullPathName(), d.sampleRate, d.bits, d.buffer.getNumChannels() };
      project.name = f.getFileNameWithoutExtension();
      projectFile = File();
      show(std::move(d));
    }); }); };
    open.onClick = [this] { choose("*.jtfcl", false, [this](File f) {
      auto p = jtfcl::Project::load(f);
      loadAsync(File(p.sourcePath), [this, f, p](jtfcl::AudioData d) {
      project = p;
      projectFile = f;
      registry.reserve(p.watermarkId);
      registry.linkProject(p.watermarkId, f);
      show(std::move(d));
    }); }); };
    save.onClick = [this] { choose("*.jtfcl", true, [this](File f) { saveProject(f.withFileExtension("jtfcl")); }); };
    render.onClick = [this] { choose("*.wav", true, [this](File f) {
      jtfcl::exportWav(audio, f.withFileExtension("wav"), File(project.sourcePath), 24, project.watermarkId);
      project.exports.add({ Time::getCurrentTime().toISO8601(true), f.withFileExtension("wav").getFullPathName(), 24 });
      if (projectFile != File()) saveProject(projectFile);
    }); };
    save.setEnabled(false); render.setEnabled(false);
    setSize(900, 480);
  }
  ~Home() override { thumb.removeChangeListener(this); }
  void resized() override {
    auto row = getLocalBounds().reduced(12).removeFromTop(32);
    for (auto* b : { &import, &open, &save, &render }) b->setBounds(row.removeFromLeft(170).reduced(4, 0));
  }
  void paint(Graphics& g) override {
    g.fillAll(Colour(0xff15171c));
    auto area = getLocalBounds().reduced(16).withTrimmedTop(48);
    g.setColour(Colours::white);
    g.drawText(loading ? "Loading..." : project.watermarkId.isEmpty() ? "No audio loaded" : File(project.sourcePath).getFileName() + "   " + project.watermarkId,
               area.removeFromBottom(24), Justification::centredLeft);
    g.setColour(Colour(0xff4fc3f7));
    if (thumb.getTotalLength() > 0) thumb.drawChannels(g, area, 0.0, thumb.getTotalLength(), 1.0f);
  }
private:
  void changeListenerCallback(ChangeBroadcaster*) override { repaint(); }
  void setLoading(bool busy) {
    loading = busy;
    import.setEnabled(!busy); open.setEnabled(!busy);
    save.setEnabled(!busy && project.watermarkId.isNotEmpty());
    render.setEnabled(save.isEnabled());
    repaint();
  }
  // Decodes on a worker thread; done() runs on the message thread.
  void loadAsync(File file, std::function<void(jtfcl::AudioData)> done) {
    setLoading(true);
    pool.addJob([safe = Component::SafePointer<Home>(this), file, done] {
      auto data = std::make_shared<jtfcl::AudioData>();
      String error;
      try { *data = jtfcl::loadAudio(file); }
      catch (const std::exception& e) { error = e.what(); }
      MessageManager::callAsync([safe, data, error, done] {
        if (safe == nullptr) return;
        if (error.isEmpty()) {
          try { done(std::move(*data)); }
          catch (const std::exception& e) { showError(e.what()); }
        } else showError(error);
        safe->setLoading(false);
      });
    });
  }
  static void showError(const String& message) {
    AlertWindow::showAsync(MessageBoxOptions().withTitle("Error").withMessage(message).withButton("OK"), nullptr);
  }
  void saveProject(const File& f) {
    project.save(f);
    registry.linkProject(project.watermarkId, f);
    projectFile = f;
  }
  void show(jtfcl::AudioData d) {
    audio = std::move(d);
    thumb.setSource(new FileInputSource(File(project.sourcePath)));
    save.setEnabled(true); render.setEnabled(true);
    repaint();
  }
  void choose(const String& pattern, bool saving, std::function<void(File)> action) {
    chooser = std::make_unique<FileChooser>("JTFCL", File(), pattern);
    const int flags = saving ? (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting) : FileBrowserComponent::openMode;
    chooser->launchAsync(flags | FileBrowserComponent::canSelectFiles, [action](const FileChooser& c) {
      if (c.getResult() == File()) return;
      try { action(c.getResult()); }
      catch (const std::exception& e) { showError(e.what()); }
    });
  }
  jtfcl::IdRegistry registry { File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("JTFCL/ids.db") };
  AudioFormatManager formats;
  AudioThumbnailCache cache { 2 };
  AudioThumbnail thumb { 512, formats, cache };
  TextButton import { "Import audio" }, open { "Open project" }, save { "Save project" }, render { "Export WAV 24-bit" };
  std::unique_ptr<FileChooser> chooser;
  jtfcl::AudioData audio;
  jtfcl::Project project;
  File projectFile;
  bool loading = false;
  ThreadPool pool { 1 }; // declared last: stops before other members are destroyed
};
class Window : public DocumentWindow {
public:
  Window() : DocumentWindow("JTFCL Audio Intelligence", Colours::black, allButtons) {
    setUsingNativeTitleBar(true);
    setContentOwned(new Home(), true);
    setResizable(true, false);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
  }
  void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
};
class App : public JUCEApplication {
  std::unique_ptr<Window> window;
  const String getApplicationName() override { return "JTFCL Audio Intelligence"; }
  const String getApplicationVersion() override { return jtfcl::appVersion; }
  void initialise(const String&) override { window = std::make_unique<Window>(); }
  void shutdown() override { window.reset(); }
};
START_JUCE_APPLICATION(App)
