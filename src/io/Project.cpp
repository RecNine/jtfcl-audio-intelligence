#include "Project.h"
#include <sqlite3.h>
#include <stdexcept>
#if JUCE_WINDOWS
 #include <windows.h>
 #include <bcrypt.h>
#elif JUCE_LINUX
 #include <sys/random.h>
#else
 #include <stdlib.h>
#endif
namespace jtfcl {
static void require(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
static int secureDigit() {
  unsigned char b = 0;
  do {
#if JUCE_WINDOWS
    require(BCryptGenRandom(nullptr, &b, 1, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0, "Random generator failed");
#elif JUCE_LINUX
    require(getrandom(&b, 1, 0) == 1, "Random generator failed");
#else
    arc4random_buf(&b, 1);
#endif
  } while (b >= 250); // avoid modulo bias
  return b % 10;
}
juce::String makeWatermarkId(int digits) {
  require(digits >= 8 && digits <= 32, "Invalid ID length");
  juce::String s("jtfcl-");
  for (int i = 0; i < digits; ++i) s << secureDigit();
  return s;
}
bool isWatermarkId(const juce::String& s) {
  const auto digits = s.substring(6);
  return s.startsWith("jtfcl-") && digits.length() >= 8 && digits.length() <= 32 && digits.containsOnly("0123456789");
}
IdRegistry::IdRegistry(const juce::File& file) {
  file.getParentDirectory().createDirectory();
  if (sqlite3_open(file.getFullPathName().toRawUTF8(), &db) != SQLITE_OK
      || sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS ids(id TEXT PRIMARY KEY, created TEXT DEFAULT CURRENT_TIMESTAMP)", nullptr, nullptr, nullptr) != SQLITE_OK) {
    sqlite3_close(db);
    throw std::runtime_error("Cannot open ID database");
  }
}
IdRegistry::~IdRegistry() { sqlite3_close(db); }
bool IdRegistry::reserve(const juce::String& id) {
  sqlite3_stmt* st = nullptr;
  require(sqlite3_prepare_v2(db, "INSERT INTO ids(id) VALUES(?)", -1, &st, nullptr) == SQLITE_OK, "Database error");
  sqlite3_bind_text(st, 1, id.toRawUTF8(), -1, SQLITE_TRANSIENT);
  const int rc = sqlite3_step(st);
  sqlite3_finalize(st);
  require(rc == SQLITE_DONE || rc == SQLITE_CONSTRAINT, "Database error");
  return rc == SQLITE_DONE;
}
juce::String IdRegistry::create() {
  for (;;) { auto id = makeWatermarkId(); if (reserve(id)) return id; }
}
AudioData loadAudio(const juce::File& file) {
  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file));
  require(r != nullptr, "Unsupported or damaged file");
  require(r->numChannels >= 1 && r->numChannels <= 2, "Only mono and stereo are supported");
  require(r->lengthInSamples > 0 && r->lengthInSamples <= (1 << 28), "File is empty or too long");
  AudioData d { {(int) r->numChannels, (int) r->lengthInSamples}, r->sampleRate, (int) r->bitsPerSample };
  require(r->read(&d.buffer, 0, d.buffer.getNumSamples(), 0, true, true), "Read error");
  d.metadata = r->metadataValues;
  const auto ref = d.metadata[juce::WavAudioFormat::bwavOriginatorRef];
  if (isWatermarkId(ref)) d.watermarkId = ref;
  return d;
}
void exportWav(const AudioData& d, const juce::File& target, const juce::File& source, int bits, const juce::String& id) {
  require(target != source, "The original file must not be overwritten");
  require(bits == 16 || bits == 24 || bits == 32, "Invalid bit depth");
  juce::TemporaryFile tmp(target);
  {
    std::unique_ptr<juce::OutputStream> out(tmp.getFile().createOutputStream());
    require(out != nullptr, "Cannot write file");
    juce::WavAudioFormat wav;
    auto meta = d.metadata;
    if (id.isNotEmpty()) {
      require(isWatermarkId(id), "Invalid watermark ID");
      meta.set(juce::WavAudioFormat::bwavOriginatorRef, id);
      // JUCE writes no bext chunk if the reference is the only field set.
      if (meta[juce::WavAudioFormat::bwavOriginator].isEmpty())
        meta.set(juce::WavAudioFormat::bwavOriginator, "JTFCL");
    }
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(out.get(), d.sampleRate, (unsigned) d.buffer.getNumChannels(), bits, meta, 0));
    require(w != nullptr, "Cannot create WAV writer");
    out.release(); // writer owns the stream
    require(w->writeFromAudioSampleBuffer(d.buffer, 0, d.buffer.getNumSamples()), "Write error");
  }
  require(tmp.overwriteTargetFileWithTemporary(), "Cannot replace target");
}
void Project::save(const juce::File& f) const {
  auto* o = new juce::DynamicObject();
  juce::var v(o);
  o->setProperty("schema", 1);
  o->setProperty("watermarkId", watermarkId);
  o->setProperty("source", sourcePath);
  o->setProperty("sampleRate", sampleRate);
  o->setProperty("bits", bits);
  o->setProperty("channels", channels);
  require(f.replaceWithText(juce::JSON::toString(v)), "Cannot save project");
}
Project Project::load(const juce::File& f) {
  const auto v = juce::JSON::parse(f);
  require((int) v["schema"] == 1, "Unknown or damaged project file");
  return { v["watermarkId"].toString(), v["source"].toString(), v["sampleRate"], v["bits"], v["channels"] };
}
}
