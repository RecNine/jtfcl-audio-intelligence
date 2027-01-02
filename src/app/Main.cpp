#include <juce_audio_utils/juce_audio_utils.h>
#include "Player.h"
#include "Processing.h"
#include "Project.h"
#include "Report.h"
#include "SettingsStore.h"
#include "Suggest.h"
#include <optional>
#if JTFCL_HAS_SEPARATION
 #include "SeparateSong.h"
#endif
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
    import.setButtonText(tr2("1  Import audio", "1  Audio importieren"));
    details.setButtonText(tr2("2  Analysis report", "2  Analysebericht"));
    split.setButtonText(tr2("3  Separate vocals", "3  Vocal trennen"));
    render.setButtonText(tr2("4  Export WAV", "4  WAV exportieren"));
    open.setButtonText(tr2("Open project", "Projekt \xc3\xb6" "ffnen"));
    save.setButtonText(tr2("Save project", "Projekt speichern"));
    play.setButtonText(tr2("Play", "Abspielen"));
    advise.setButtonText(tr2("Suggest settings", "Vorschlag erstellen"));
    for (auto* b : buttons()) addAndMakeVisible(b);
    addAndMakeVisible(panel);
#if JTFCL_HAS_SEPARATION
    split.onClick = [this] {
      const File song(project.sourcePath);
      if (project.watermarkId.isNotEmpty() && song.existsAsFile()) jtfcl::separateSong(song);
      else jtfcl::startSeparation();
    };
#else
    split.setVisible(false);
#endif
    panel.onApply = [this] { applyProcessing(); };
    panel.onSwitch = [this] { switchMonitor(); };
    advise.onClick = [this] { showSuggestion(); };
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
        registry.reserve(p.watermarkId);
        registry.linkProject(p.watermarkId, f);
        jtfcl::restoreSettings(panel, f);
        show(std::move(d));
      });
    }); };
    save.onClick = [this] { choose("*.jtfcl", true, [this](File f) { saveProject(f.withFileExtension("jtfcl")); }); };
    render.onClick = [this] { choose("*.wav", true, [this](File f) {
      const auto target = f.withFileExtension("wav");
      // Exports what the switch shows: processed or original.
      jtfcl::AudioData out = audio;
      if (panel.processed() && result) out.buffer.makeCopyOf(*result);
      jtfcl::exportWav(out, target, File(project.sourcePath), 24, project.watermarkId);
      project.exports.add({ Time::getCurrentTime().toISO8601(true), target.getFullPathName(), 24 });
      if (projectFile != File()) saveProject(projectFile);
    }); };
    play.onClick = [this] {
      const auto error = playback.toggle();
      if (error.isNotEmpty()) showError(error);
    };
    details.onClick = [this] { showReport(); };
    enableFileButtons(false);
    setSize(1100, 760);
  }
  ~Home() override {
    thumb.removeChangeListener(this);
    playback.removeChangeListener(this);
  }
  void resized() override {
    auto a = areas();
    auto top = a.header.reduced(12, 20);
    save.setBounds(top.removeFromRight(160));
    top.removeFromRight(8);
    open.setBounds(top.removeFromRight(160));
    for (auto* b : { &import, &details, &split, &render }) {
      b->setBounds(a.side.removeFromTop(48));
      a.side.removeFromTop(8);
    }
    panel.setBounds(a.knobs);
    auto bar = a.bar.reduced(8);
    play.setBounds(bar.removeFromLeft(130));
    advise.setBounds(bar.removeFromRight(180));
  }
  void paint(Graphics& g) override {
    auto a = areas();
    g.fillAll(Colour(0xff121418));
    g.setColour(Colour(0xff1a1d23));
    g.fillRect(a.header);
    auto header = a.header.reduced(12, 4);
    if (logo.isValid()) g.drawImage(logo, header.removeFromLeft(140).toFloat(), RectanglePlacement::xLeft | RectanglePlacement::yMid);
    g.setColour(Colours::white);
    g.setFont(21.0f);
    g.drawText("JTFCL Audio Intelligence", header.withTrimmedLeft(12), Justification::centredLeft);
    g.setColour(Colour(0xff1d2027));
    for (auto card : { a.wave, a.spec, a.bar }) g.fillRoundedRectangle(card.toFloat(), 10.0f);
    g.setFont(12.0f);
    g.setColour(Colours::grey);
    g.drawText("Copyright 2026 by JTFCreaLab Studio", a.footer, Justification::centred);
    g.drawText(tr2("Waveform", "Wellenform"), a.wave.reduced(12, 6).removeFromTop(16), Justification::centredLeft);
    g.drawText(tr2("Spectrum (original)", "Spektrum (Original)"), a.spec.reduced(12, 6).removeFromTop(16), Justification::centredLeft);
    g.setColour(Colour(0xff4fc3f7));
    if (thumb.getTotalLength() > 0) thumb.drawChannels(g, a.wave.reduced(12).withTrimmedTop(16), 0.0, thumb.getTotalLength(), 1.0f);
    jtfcl::drawSpectrum(g, a.spec.reduced(12).withTrimmedTop(16), spectrum, audio.sampleRate);
    auto status = loading ? tr2("Working...", "Bitte warten...")
                : project.watermarkId.isEmpty() ? tr2("No audio loaded", "Keine Audiodatei geladen")
                : File(project.sourcePath).getFileName() + "   " + project.watermarkId;
    auto text = a.bar.reduced(8, 4).withTrimmedLeft(146).withTrimmedRight(190);
    g.setFont(13.0f);
    g.setColour(Colours::white);
    g.drawFittedText(result && !loading ? status + "\n" + resultText : status, text, Justification::centredLeft, 2);
  }
private:
  struct Areas { Rectangle<int> header, footer, side, wave, spec, knobs, bar; };
  Areas areas() const {
    Areas a;
    auto r = getLocalBounds();
    a.header = r.removeFromTop(76);
    a.footer = r.removeFromBottom(26);
    r = r.reduced(12, 8);
    a.side = r.removeFromLeft(180);
    r.removeFromLeft(12);
    a.bar = r.removeFromBottom(52);
    r.removeFromBottom(8);
    a.knobs = r.removeFromBottom(132);
    r.removeFromBottom(8);
    a.wave = r.removeFromTop((r.getHeight() - 8) / 2);
    r.removeFromTop(8);
    a.spec = r;
    return a;
  }
  std::array<TextButton*, 8> buttons() { return { &import, &details, &split, &render, &open, &save, &play, &advise }; }
  void changeListenerCallback(ChangeBroadcaster*) override {
    play.setButtonText(playback.playing() ? tr2("Stop", "Stopp") : tr2("Play", "Abspielen"));
    repaint();
  }
  // Nothing changes until the proposal is accepted; the knobs stay editable afterwards.
  void showSuggestion() {
    if (!analysis) return;
    const auto proposal = jtfcl::suggest(*analysis, spectrum, audio.sampleRate);
    const auto options = MessageBoxOptions().withTitle(tr2("Suggestion", "Vorschlag")).withMessage(proposal.reasons)
      .withButton(tr2("Set knobs", "Regler einstellen"))
      .withButton(tr2("Cancel", "Abbrechen"));
    AlertWindow::showAsync(options, [safe = Component::SafePointer<Home>(this), proposal](int choice) {
      if (safe != nullptr && choice == 1) jtfcl::applyProposal(safe->panel, proposal);
    });
  }
  void applyProcessing() {
    if (playback.playing()) playback.toggle();
    setLoading(true);
    auto input = std::make_shared<AudioBuffer<float>>();
    input->makeCopyOf(audio.buffer);
    pool.addJob([safe = Component::SafePointer<Home>(this), input, rate = audio.sampleRate, settings = panel.settings()] {
      auto out = std::make_shared<AudioBuffer<float>>(jtfcl::process(*input, rate, settings));
      const auto report = jtfcl::analyseAudio({ out->getArrayOfReadPointers(), (size_t) out->getNumChannels() },
                                              (size_t) out->getNumSamples(), rate);
      auto bins = std::make_shared<std::vector<float>>(jtfcl::averageSpectrum(*out));
      MessageManager::callAsync([safe, out, report, bins] {
        if (safe == nullptr) return;
        safe->result = std::move(*out);
        safe->resultReport = report;
        safe->resultSpectrum = std::move(*bins);
        safe->resultText = tr2("Processed: ", "Bearbeitet: ")
          + (report.integratedLufs ? String(*report.integratedLufs, 1) : String("-")) + " LUFS, True Peak " + String(report.truePeakDb, 1) + " dBTP";
        safe->panel.setProcessed(true);
        safe->setLoading(false);
        safe->switchMonitor();
      });
    });
  }
  // Level-matched comparison: the louder version is turned down for listening only.
  void switchMonitor() {
    if (!result) return;
    if (playback.playing()) playback.toggle();
    const bool after = panel.processed();
    AudioBuffer<float> monitor;
    monitor.makeCopyOf(after ? *result : audio.buffer);
    if (analysis && analysis->integratedLufs && resultReport && resultReport->integratedLufs) {
      const double louder = (*resultReport->integratedLufs - *analysis->integratedLufs) * (after ? 1.0 : -1.0);
      if (louder > 0) monitor.applyGain(jtfcl::dbToLinear((float) -louder));
    }
    playback.load(monitor, audio.sampleRate);
    repaint();
  }
  // Shows the final master report while the processed version is selected.
  void showReport() {
    if (!analysis) return;
    const bool final = panel.processed() && result && resultReport;
    const auto name = File(project.sourcePath).getFileName() + (final ? tr2(" (processed)", " (bearbeitet)") : String());
    const auto text = jtfcl::makeReport(name, final ? *resultReport : *analysis, final ? resultSpectrum : spectrum, audio.sampleRate);
    const auto options = MessageBoxOptions().withTitle(tr2("Analysis report", "Analysebericht")).withMessage(text)
      .withButton(tr2("Save as text", "Als Text speichern"))
      .withButton(tr2("Close", "Schlie\xc3\x9f" "en"));
    AlertWindow::showAsync(options, [safe = Component::SafePointer<Home>(this), text](int choice) {
      if (safe == nullptr || choice != 1) return;
      safe->choose("*.txt", true, [text](File f) {
        if (!f.withFileExtension("txt").replaceWithText(text))
          showError(tr2("Could not save the report.", "Bericht konnte nicht gespeichert werden."));
      });
    });
  }
  // Asked before every import.
  void askSeparation(File file) {
#if JTFCL_HAS_SEPARATION
    const auto options = MessageBoxOptions()
      .withTitle(tr2("Separate vocals and instrumental?", "Vocal und Instrumental trennen?"))
      .withMessage(tr2("The song is loaded first, then you choose what to export.",
                       "Der Song wird geladen, danach w\xc3\xa4hlst du, was exportiert wird."))
      .withButton(tr2("Yes", "Ja"))
      .withButton(tr2("No", "Nein"))
      .withButton(tr2("Cancel", "Abbrechen"));
    AlertWindow::showAsync(options, [safe = Component::SafePointer<Home>(this), file](int choice) {
      if (safe == nullptr || choice == 0) return;
      safe->importFile(file, choice == 1);
    });
#else
    importFile(file, false);
#endif
  }
  void importFile(File f, bool separate) {
    loadAsync(f, [this, f, separate](jtfcl::AudioData d) {
      auto id = d.watermarkId;
      if (id.isEmpty()) id = registry.create(); else registry.reserve(id);
      project = { id, f.getFullPathName(), d.sampleRate, d.bits, d.buffer.getNumChannels() };
      project.name = f.getFileNameWithoutExtension();
      projectFile = File();
      show(std::move(d));
#if JTFCL_HAS_SEPARATION
      if (separate) jtfcl::separateSong(f);
#else
      ignoreUnused(separate);
#endif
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
    for (auto* b : { &play, &details, &save, &render, &advise }) b->setEnabled(on);
    panel.setReady(on, on && result.has_value());
  }
  void setLoading(bool busy) {
    loading = busy;
    import.setEnabled(!busy); open.setEnabled(!busy); split.setEnabled(!busy);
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
      jtfcl::AnalysisReport report {};
      String error;
      try {
        *data = jtfcl::loadAudio(file);
        const auto& b = data->buffer;
        report = jtfcl::analyseAudio({ b.getArrayOfReadPointers(), (size_t) b.getNumChannels() },
                                     (size_t) b.getNumSamples(), data->sampleRate);
        *bins = jtfcl::averageSpectrum(b);
      } catch (const std::exception& e) { error = e.what(); }
      MessageManager::callAsync([safe, data, bins, report, error, done] {
        if (safe == nullptr) return;
        if (error.isEmpty()) {
          try { done(std::move(*data)); safe->analysis = report; safe->spectrum = std::move(*bins); }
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
    jtfcl::storeSettings(panel, f);
    registry.linkProject(project.watermarkId, f);
    projectFile = f;
  }
  void show(jtfcl::AudioData d) {
    audio = std::move(d);
    result.reset();
    panel.setProcessed(false);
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
  TextButton import, open, play, details, save, render, split, advise;
  jtfcl::MasterPanel panel;
  std::unique_ptr<FileChooser> chooser;
  jtfcl::AudioData audio;
  jtfcl::Project project;
  jtfcl::Playback playback;
  std::vector<float> spectrum, resultSpectrum;
  std::optional<jtfcl::AnalysisReport> analysis, resultReport;
  std::optional<AudioBuffer<float>> result;
  String resultText;
  File projectFile;
  Image logo;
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
