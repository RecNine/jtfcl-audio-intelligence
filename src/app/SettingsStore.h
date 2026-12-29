#pragma once
#include "Processing.h"
namespace jtfcl {
// Adds the slider values to a saved project file. Sliders keep their creation order.
inline void storeSettings(juce::Component& panel, const juce::File& file) {
  auto json = juce::JSON::parse(file);
  auto* object = json.getDynamicObject();
  if (object == nullptr) throw std::runtime_error("Cannot save settings");
  juce::Array<juce::var> values;
  bool limiterSeen = false;
  for (auto* child : panel.getChildren()) {
    if (auto* s = dynamic_cast<juce::Slider*>(child)) values.add(s->getValue());
    if (auto* t = dynamic_cast<juce::ToggleButton*>(child); t != nullptr && !limiterSeen) {
      object->setProperty("limiter", t->getToggleState());
      limiterSeen = true; // the first toggle is the limiter
    }
  }
  object->setProperty("settings", values);
  if (!file.replaceWithText(juce::JSON::toString(json))) throw std::runtime_error("Cannot save settings");
}

// Projects without stored values get the defaults.
inline void restoreSettings(juce::Component& panel, const juce::File& file) {
  const auto json = juce::JSON::parse(file);
  const auto* values = json["settings"].getArray();
  int i = 0;
  bool limiterSeen = false;
  for (auto* child : panel.getChildren()) {
    if (auto* s = dynamic_cast<juce::Slider*>(child)) {
      const bool stored = values != nullptr && i < values->size();
      s->setValue(stored ? (double) (*values)[i] : s->getDoubleClickReturnValue(), juce::dontSendNotification);
      ++i;
    }
    if (auto* t = dynamic_cast<juce::ToggleButton*>(child); t != nullptr && !limiterSeen) {
      t->setToggleState(json.getProperty("limiter", true), juce::dontSendNotification);
      limiterSeen = true;
    }
  }
}
}
