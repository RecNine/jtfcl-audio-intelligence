#pragma once
#include "jtfcl/Processor.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>
// Interfaces only. No implementation exists yet.
namespace jtfcl {
using Audio = std::span<const float* const>;
struct Finding { std::string id, message; float confidence; };
struct Step { std::string moduleId; int version; bool enabled; };
struct Analyzer { virtual ~Analyzer() = default; virtual std::vector<Finding> analyse(Audio, int frames, double rate) = 0; };
struct Planner { virtual ~Planner() = default; virtual std::vector<Step> propose(const std::vector<Finding>&) = 0; };
struct Module : Processor { virtual std::string id() const = 0; virtual int version() const = 0; };
struct Watermarker {
  virtual ~Watermarker() = default;
  virtual void embed(std::span<float* const>, int frames, double rate, const std::string& id) = 0;
  virtual std::optional<std::string> detect(Audio, int frames, double rate) = 0;
};
struct LicenseProvider { virtual ~LicenseProvider() = default; virtual bool allows(const std::string& feature) const = 0; };
struct UpdateSource { virtual ~UpdateSource() = default; virtual std::optional<std::string> signedManifest() = 0; };
}
