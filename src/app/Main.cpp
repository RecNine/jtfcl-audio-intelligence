#include <juce_audio_utils/juce_audio_utils.h>
#include "Player.h"
#include "Project.h"
#include "Report.h"
#include <optional>
#if JTFCL_HAS_LOGO
 #include <BinaryData.h>
#endif
using namespace juce;
using jtfcl::tr2;

class Home : public Component, private ChangeListener {
public:
  Home() {
    formats.registerBasicFormats();
    thumb.addChangeListener(this);
    playback.addChangeListener(this);
    loadLogo();
    import.setButtonText(tr2("Import audio", "Audio importieren"));
    open.setButtonText(tr2("Open project", "Projekt \xc3\xb6" "ffnen"));
    save.setButtonText(tr2("Save project", "Projekt speichern"));
    render.setButtonText(tr2("Export WAV", "WAV exportieren"));
    play.setButtonText(tr2("Play", "Abspielen"));
    details.setButtonText(tr2("Report", "Bericht"));
    for (auto* b : buttons()) addAndMakeVisible(b);
    import.onClick = [this] { choose("*.wav;*.aif;*.aiff;*.flac;*.mp3", false, [this](File f) { askSeparation(f); }); };
    open.onClick = [this] { choose("*.jtfcl", false, [this](File f) {
      auto p = jtfcl::Project::load(f);
      if (!File(p.sourcePath).existsAsFile()) {
        showError(tr2("Audio file of this project not found (moved, renamed or deleted):",
                      "Audiodatei des Projekts nicht gefunden (verschoben, umbenannt oder gel\xc3\xb6scht):") + "\n" + p.sourcePath);
        return;
      }
      loadAsync(File(p.sourcePath), [this, f, p](jtfcl::AudioData d) {
        project = p;
        projectFile = f;
        separationWanted = false;
        registry.reserve(p.watermarkId);
        registry.linkProject(p.watermarkId, f);
        show(std::move(d));
      });
    }); };
    save.onClick = [this] { choose("*.jtfcl", true, [this](File f) { saveProject(f.withFileExtension("jtfcl")); }); };
    render.onClick = [this] { choose("*.wav", true, [this](File f) {
      const auto target = f.withFileExtension("wav");
      jtfcl::exportWav(audio, target, File(project.sourcePath), 24, project.watermarkId);
      project.exports.add({ Time::getCurrentTime().toISO8601(true), target.getFullPathName(), 24 });
      if (projectFile != File()) saveProject(projectFile);
    }); };
    play.onClick = [this] {
      const auto error = playback.toggle();
      if (error.isNotEmpty()) showError(error);
    };
    details.onClick = [this] { showReport(); };
    enableFileButtons(false);
    setSize(900, 700);
  }
  ~Home() override {
    thumb.removeChangeListener(this);
    playback.removeChangeListener(this);
  }
  void resized() override {
    auto row = getLocalBounds().reduced(12).withTrimmedTop(100).removeFromTop(32);
    const int width = row.getWidth() / 6;
    for (auto* b : buttons()) b->setBounds(row.removeFromLeft(width).reduced(3, 0));
  }
  void paint(Graphics& g) override {
    g.fillAll(Colour(0xff15171c));
    auto area = getLocalBounds().reduced(16);
    auto header = area.removeFromTop(90);
    if (logo.isValid()) g.drawImage(logo, header.removeFromLeft(180).toFloat(), RectanglePlacement::xLeft | RectanglePlacement::yMid);
    g.setColour(Colours::white);
    g.setFont(22.0f);
    g.drawText("JTFCL Audio Intelligence", header, Justification::centredRight);
    g.setFont(14.0f);
    g.setColour(Colours::grey);
    g.drawText("Copyright 2026 by JTFCreaLab Studio", area.removeFromBottom(20), Justification::centred);
    g.setColour(Colours::white);
    area.removeFromTop(44);
    auto status = loading ? tr2("Loading and analysing...", "Laden und analysieren...")
                : project.watermarkId.isEmpty() ? tr2("No audio loaded", "Keine Audiodatei geladen")
                : File(project.sourcePath).getFileName() + "   " + project.watermarkId;
    if (separationWanted && !loading)
      status << "   " << tr2("[Separation noted, not yet available]", "[Trennung vorgemerkt, noch nicht verf\xc3\xbc" "gbar]");
    g.drawText(status, area.removeFromBottom(32), Justification::centredLeft);
    auto lower = area.removeFromBottom(area.getHeight() / 2);
    g.setColour(Colour(0xff4fc3f7));
    if (thumb.getTotalLength() > 0) thumb.drawChannels(g, area, 0.0, thumb.getTotalLength(), 1.0f);
    jtfcl::drawSpectrum(g, lower.withTrimmedTop(8), spectrum, audio.sampleRate);
  }
private:
  std::array<TextButton*, 6> buttons() { return { &import, &open, &play, &details, &save, &render }; }
  void changeListenerCallback(ChangeBroadcaster*) override {
    play.setButtonText(playback.playing() ? tr2("Stop", "Stopp") : tr2("Play", "Abspielen"));
    repaint();
  }
  void showReport() {
    if (!analysis) return;
    const auto text = jtfcl::makeReport(File(project.sourcePath).getFileName(), *analysis, spectrum, audio.sampleRate);
    const auto options = MessageBoxOptions().withTitle(tr2("Analysis report", "Analysebericht")).withMessage(text)
      .withButton(tr2("Save as text", "Als Text speichern"))
      .withButton(tr2("Close", "Schlie\xc3\x9f" "en"));
    AlertWindow::showAsync(options, [safe = Component::SafePointer<Home>(this), text](int result) {
      if (safe == nullptr || result != 1) return;
      safe->choose("*.txt", true, [text](File f) {
        if (!f.withFileExtension("txt").replaceWithText(text))
          showError(tr2("Could not save the report.", "Bericht konnte nicht gespeichert werden."));
      });
    });
  }
  // Asked before every import. The separation itself is not implemented yet.
  void askSeparation(File file) {
    const auto options = MessageBoxOptions()
      .withTitle(tr2("Separate vocals and instrumental?", "Vocal und Instrumental trennen?"))
      .withMessage(tr2("Separation is not available yet. Your choice is only noted for now.",
                       "Die Trennung ist noch nicht verf\xc3\xbc" "gbar. Deine Wahl wird vorerst nur vorgemerkt."))
      .withButton(tr2("Yes", "Ja"))
      .withButton(tr2("No", "Nein"))
      .withButton(tr2("Cancel", "Abbrechen"));
    AlertWindow::showAsync(options, [safe = Component::SafePointer<Home>(this), file](int result) {
      if (safe == nullptr || result == 0) return;
      safe->importFile(file, result == 1);
    });
  }
  void importFile(File f, bool separate) {
    loadAsync(f, [this, f, separate](jtfcl::AudioData d) {
      auto id = d.watermarkId;
      if (id.isEmpty()) id = registry.create(); else registry.reserve(id);
      project = { id, f.getFullPathName(), d.sampleRate, d.bits, d.buffer.getNumChannels() };
      project.name = f.getFileNameWithoutExtension();
      projectFile = File();
      separationWanted = separate;
      show(std::move(d));
    });
  }
  // Turns the dark-on-light logo into white-on-transparent for the dark theme.
  void loadLogo() {
#if JTFCL_HAS_LOGO
    auto src = ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);
    if (!src.isValid()) return;
    logo = Image(Image::ARGB, src.getWidth(), src.getHeight(), true);
    for (int y = 0; y < src.getHeight(); ++y)
      for (int x = 0; x < src.getWidth(); ++x) {
        const auto c = src.getPixelAt(x, y);
        logo.setPixelAt(x, y, Colours::white.withAlpha(c.getFloatAlpha() * (1.0f - c.getPerceivedBrightness())));
      }
    logo = logo.rescaled(360, 360 * src.getHeight() / src.getWidth(), Graphics::highResamplingQuality);
#endif
  }
  void enableFileButtons(bool on) {
    for (auto* b : { &play, &details, &save, &render }) b->setEnabled(on);
  }
  void setLoading(bool busy) {
    loading = busy;
    import.setEnabled(!busy); open.setEnabled(!busy);
    enableFileButtons(!busy && project.watermarkId.isNotEmpty());
    repaint();
  }
  // Decodes and analyses on a worker thread; done() runs on the message thread.
  void loadAsync(File file, std::function<void(jtfcl::AudioData)> done) {
    if (playback.playing()) playback.toggle();
    setLoading(true);
    pool.addJob([safe = Component::SafePointer<Home>(this), file, done] {
      auto data = std::make_shared<jtfcl::AudioData>();
      auto bins = std::make_shared<std::vector<float>>();
      jtfcl::AnalysisReport result {};
      String error;
      try {
        *data = jtfcl::loadAudio(file);
        const auto& b = data->buffer;
        result = jtfcl::analyseAudio({ b.getArrayOfReadPointers(), (size_t) b.getNumChannels() },
                                     (size_t) b.getNumSamples(), data->sampleRate);
        *bins = jtfcl::averageSpectrum(b);
      } catch (const std::exception& e) { error = e.what(); }
      MessageManager::callAsync([safe, data, bins, result, error, done] {
        if (safe == nullptr) return;
        if (error.isEmpty()) {
          try { done(std::move(*data)); safe->analysis = result; safe->spectrum = std::move(*bins); }
          catch (const std::exception& e) { showError(e.what()); }
        } else showError(error);
        safe->setLoading(false);
      });
    });
  }
  static void showError(const String& message) {
    AlertWindow::showAsync(MessageBoxOptions().withTitle(tr2("Error", "Fehler")).withMessage(message).withButton("OK"), nullptr);
  }
  void saveProject(const File& f) {
    project.save(f);
    registry.linkProject(project.watermarkId, f);
    projectFile = f;
  }
  void show(jtfcl::AudioData d) {
    audio = std::move(d);
    playback.load(audio.buffer, audio.sampleRate);
    thumb.setSource(new FileInputSource(File(project.sourcePath)));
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
  TextButton import, open, play, details, save, render;
  std::unique_ptr<FileChooser> chooser;
  jtfcl::AudioData audio;
  jtfcl::Project project;
  jtfcl::Playback playback;
  std::vector<float> spectrum;
  std::optional<jtfcl::AnalysisReport> analysis;
  File projectFile;
  Image logo;
  bool loading = false, separationWanted = false;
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
