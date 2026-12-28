#include "Project.h"
#include <cstdio>
#define CHECK(x) if (!(x)) { std::puts("FAIL: " #x); return 1; }
int main() {
  auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("jtfcl", "");
  CHECK(dir.createDirectory());
  {
    jtfcl::IdRegistry r(dir.getChildFile("ids.db"));
    auto id = r.create();
    CHECK(id.length() == 18 && id.startsWith("jtfcl-") && id.substring(6).containsOnly("0123456789"));
    CHECK(!r.reserve(id));
    jtfcl::AudioData a { {2, 1000}, 48000.0, 24 };
    a.buffer.clear(); a.buffer.setSample(1, 10, 0.5f);
    auto wav = dir.getChildFile("a.wav");
    for (int bits : {16, 24, 32}) {
      jtfcl::exportWav(a, wav, {}, bits);
      auto b = jtfcl::loadAudio(wav);
      CHECK(b.bits == bits && b.sampleRate == 48000.0 && b.buffer.getNumSamples() == 1000);
      CHECK(std::abs(b.buffer.getSample(1, 10) - 0.5f) < 1e-4f);
    }
    bool refused = false;
    try { jtfcl::exportWav(a, wav, wav, 24); } catch (const std::exception&) { refused = true; }
    CHECK(refused);
    jtfcl::exportWav(a, wav, {}, 24, id);
    CHECK(jtfcl::loadAudio(wav).watermarkId == id);
    CHECK(!jtfcl::isWatermarkId("jtfcl-abc"));
    auto pf = dir.getChildFile("p.jtfcl");
    jtfcl::Project { id, wav.getFullPathName(), 48000.0, 24, 2 }.save(pf);
    auto p = jtfcl::Project::load(pf);
    CHECK(p.watermarkId == id && p.created.isNotEmpty() && p.softwareVersion == jtfcl::appVersion);
    p.exports.add({ "t", "x.wav", 24 });
    p.save(pf);
    CHECK(jtfcl::Project::load(pf).exports.size() == 1);
    CHECK(pf.replaceWithText("{\"schema\":1,\"watermarkId\":\"" + id + "\"}"));
    CHECK(jtfcl::Project::load(pf).name == "p");
    r.linkProject(id, pf);
    CHECK(r.idFor(pf) == id);
  }
  dir.deleteRecursively();
  std::puts("OK");
}
