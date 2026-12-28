# Projektstatus (28.12.2026)
**Phase:** 1 Foundation, noch nicht abgenommen.
**Fertig:** Import (WAV/AIFF/FLAC/MP3, Mono/Stereo), Wellenform, WAV-Export 16/24/32 Bit, jtfcl-ID mit SQLite und Projektzuordnung, Projektschema 2 (Name, Daten, Version, Exportverlauf), Engine-Schnittstellen, Kennung in WAV-Metadaten, macOS ab 10.15.
**Tests:** Automatische Tests siehe GitHub Actions. Manuell auf macOS Intel (Ventura 13.7.8): Projekt öffnen, Export und Exportverlauf in Ordnung (laut Auftraggeber).
**Ungetestet:** FLAC/AIFF-Import, App-Start unter macOS ARM64 und Windows, Metadaten in anderen Audioprogrammen.
**Offen in Phase 1:** Import im Hintergrund-Thread, Deutsch, Analyse-Felder im Projekt (mit Phase 2).
**Einschränkungen:** Erkennung nur aus WAV-Metadaten. Ein vorhandener OriginatorReference-Wert wird ersetzt. ID-Eindeutigkeit nur je lokaler Datenbank. Kein Audio-Watermark, kein Dither, keine Wiedergabe.
**Extern nötig:** JUCE-Lizenz, Signierzertifikate (Apple, Windows).
