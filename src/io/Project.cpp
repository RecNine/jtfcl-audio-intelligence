#include "Project.h"
#include "jtfcl/Watermark.h"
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
      || sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS ids(id TEXT PRIMARY KEY, created TEXT DEFAULT CURRENT_TIMESTAMP);"
         "CREATE TABLE IF NOT EXISTS projects(path TEXT PRIMARY KEY, id TEXT NOT NULL)", nullptr, nullptr, nullptr) != SQLITE_OK) {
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
static juce::String query(::sqlite3* db, const char* sql, const juce::String& a, const juce::String& b = {}) {
  sqlite3_stmt* st = nullptr;
  require(sqlite3_prepare_v2(db, sql, -1, &st, nullptr) == SQLITE_OK, "Database error");
  sqlite3_bind_text(st, 1, a.toRawUTF8(), -1, SQLITE_TRANSIENT);
  if (b.isNotEmpty()) sqlite3_bind_text(st, 2, b.toRawUTF8(), -1, SQLITE_TRANSIENT);
  const int rc = sqlite3_step(st);
  juce::String result;
  if (rc == SQLITE_ROW) result = juce::String::fromUTF8(reinterpret_cast<const char*>(sqlite3_column_text(st, 0)));
  sqlite3_finalize(st);
  require(rc == SQLITE_ROW || rc == SQLITE_DONE, "Database error");
  return result;
}
void IdRegistry::linkProject(const juce::String& id, const juce::File& f) {
  query(db, "INSERT OR REPLACE INTO projects(path, id) VALUES(?, ?)", f.getFullPathName(), id);
}
juce::String IdRegistry::idFor(const juce::File& f) {
  return query(db, "SELECT id FROM projects WHERE path = ?", f.getFullPathName());
}
static juce::String audioId(const juce::AudioBuffer<float>& b) {
  const auto found = watermark::detect({ b.getArrayOfReadPointers(), (size_t) b.getNumChannels() }, (size_t) b.getNumSamples());
  return found ? "jtfcl-" + juce::String((juce::int64) *found).paddedLeft('0', 12) : juce::String();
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
  // Metadata first; without it, look for the audio watermark.
  d.watermarkId = isWatermarkId(ref) ? ref : audioId(d.buffer);
  return d;
}
void exportWav(const AudioData& d, const juce::File& target, const juce::File& source, int bits, const juce::String& id) {
  require(target != source, "The original file must not be overwritten");
  require(bits == 16 || bits == 24 || bits == 32, "Invalid bit depth");
  juce::AudioBuffer<float> buffer;
  buffer.makeCopyOf(d.buffer);
  // Never added twice. Very short clips get the metadata only.
  if (id.isNotEmpty() && id.length() == 18 && isWatermarkId(id) && audioId(buffer) != id)
    watermark::embed({ buffer.getArrayOfWritePointers(), (size_t) buffer.getNumChannels() }, (size_t) buffer.getNumSamples(),
                     (std::uint64_t) id.substring(6).getLargeIntValue());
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
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(out.get(), d.sampleRate, (unsigned) buffer.getNumChannels(), bits, meta, 0));
    require(w != nullptr, "Cannot create WAV writer");
    out.release(); // writer owns the stream
    require(w->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples()), "Write error");
  }
  require(tmp.overwriteTargetFileWithTemporary(), "Cannot replace target");
}
void Project::save(const juce::File& f) {
  modified = juce::Time::getCurrentTime().toISO8601(true);
  if (created.isEmpty()) created = modified;
  softwareVersion = appVersion;
  auto* o = new juce::DynamicObject();
  juce::var v(o);
  o->setProperty("schema", 2);
  o->setProperty("watermarkId", watermarkId);
  o->setProperty("source", sourcePath);
  o->setProperty("sampleRate", sampleRate);
  o->setProperty("bits", bits);
  o->setProperty("channels", channels);
  o->setProperty("name", name);
  o->setProperty("created", created);
  o->setProperty("modified", modified);
  o->setProperty("softwareVersion", softwareVersion);
  juce::Array<juce::var> list;
  for (const auto& e : exports) {
    auto* x = new juce::DynamicObject();
    x->setProperty("time", e.time);
    x->setProperty("path", e.path);
    x->setProperty("bits", e.bits);
    list.add(juce::var(x));
  }
  o->setProperty("exports", list);
  require(f.replaceWithText(juce::JSON::toString(v)), "Cannot save project");
}
Project Project::load(const juce::File& f) {
  const auto v = juce::JSON::parse(f);
  const int schema = v["schema"];
  require(schema == 1 || schema == 2, "Unknown or damaged project file");
  Project p { v["watermarkId"].toString(), v["source"].toString(), v["sampleRate"], v["bits"], v["channels"] };
  // Schema 1 has none of the fields below.
  p.name = v.getProperty("name", f.getFileNameWithoutExtension()).toString();
  p.created = v.getProperty("created", "").toString();
  p.modified = v.getProperty("modified", "").toString();
  p.softwareVersion = v.getProperty("softwareVersion", "").toString();
  if (const auto* list = v["exports"].getArray())
    for (const auto& e : *list) p.exports.add({ e["time"].toString(), e["path"].toString(), e["bits"] });
  return p;
}
}
