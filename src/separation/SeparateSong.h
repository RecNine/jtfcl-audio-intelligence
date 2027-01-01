#pragma once
#include "SeparationTask.h"
namespace jtfcl {
// Separation of a song that is already chosen: export choice, then target folder.
inline void separateSong(const juce::File& song) {
  const auto memory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("JTFCL/model.txt");
  const juce::File model(memory.loadFileAsString());
  if (!model.existsAsFile()) {
    detail::pick(tr2("Choose the model file (htdemucs-wet.onnx)", "Modelldatei w\xc3\xa4hlen (htdemucs-wet.onnx)"), "*.onnx",
                 juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [memory, song](juce::File chosen) {
      memory.getParentDirectory().createDirectory();
      memory.replaceWithText(chosen.getFullPathName());
      separateSong(song);
    });
    return;
  }
  auto* window = new juce::AlertWindow(tr2("What should be exported?", "Was soll exportiert werden?"),
    song.getFileName() + "\n" + tr2("This takes several minutes and needs about 3 GB of memory.",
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
}
}
