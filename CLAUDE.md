# Entwicklungsregeln
- Nie direkt auf main; Feature-Branch + Pull Request, Merge nur mit Freigabe.
- C++20, JUCE, CMake. `src/core` bleibt JUCE-frei und testbar.
- Audio-Thread: keine Allokation, Locks, I/O, Exceptions.
- Jedes DSP-Modul implementiert `jtfcl::Processor` und hat Tests.
- Offline zuerst: Audio verlässt den Rechner nicht ohne Zustimmung.
- Keine Schlüssel/Secrets im Repo. Neue Abhängigkeiten zuerst in LICENSES.md.
- PROJECT_STATUS.md bei jedem PR aktualisieren; nur Getestetes als fertig melden.
