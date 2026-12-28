# Projektstatus (28.12.2026)
**Phase:** 1 Foundation, noch nicht abgenommen.
**Fertig:** Import (WAV/AIFF/FLAC/MP3, Mono/Stereo), Wellenform, WAV-Export 16/24/32 Bit, Projektdatei (JSON, Schema 1), jtfcl-ID mit SQLite, Engine-Schnittstellen, Kennung im BWF-Feld OriginatorReference (schreiben und beim Import erkennen), macOS-Mindestversion 10.15, App-Download aus GitHub Actions (macOS).
**Tests:** Automatische Tests siehe GitHub Actions. Manuell auf macOS Intel (Ventura 13.7.8): WAV-Import, Export, ID beim Reimport, MP3-Import, Projekt speichern und öffnen ohne Fehler (laut Auftraggeber).
**Ungetestet:** FLAC/AIFF-Import, App-Start unter macOS ARM64 und Windows, Metadaten in anderen Audioprogrammen.
**Offen in Phase 1:** Analyse-/Verlauf-Felder im Projekt, Datenbank um Projektzuordnung erweitern, Import im Hintergrund-Thread, Deutsch.
**Einschränkungen:** Erkennung nur aus WAV-Metadaten (entfernbar). Ein vorhandener OriginatorReference-Wert wird beim Export ersetzt. ID-Eindeutigkeit nur je lokaler Datenbank. Kein Audio-Watermark, kein Dither, keine Wiedergabe.
**Extern nötig:** JUCE-Lizenz, Signierzertifikate (Apple, Windows).
**Nächstes:** Phase 1 abschließen, dann Phase 2 (LUFS, True Peak, Spektrum).
