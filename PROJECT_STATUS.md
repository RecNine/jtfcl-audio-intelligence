# Projektstatus (28.12.2026)
**Phase:** 1 Foundation, noch nicht abgenommen.
**Fertig:** Import (WAV/AIFF/FLAC/MP3, Mono/Stereo), Wellenform, WAV-Export 16/24/32 Bit, Projektdatei (JSON, Schema 1), jtfcl-ID mit SQLite, Engine-Schnittstellen, Kennung im BWF-Feld OriginatorReference (schreiben und beim Import erkennen).
**Tests:** Linux x86_64: Build, 2/2 Tests. CI der anderen Plattformen für diesen Stand siehe GitHub Actions.
**Ungetestet:** Bedienung der Oberfläche, MP3/FLAC/AIFF-Import, App-Start unter macOS und Windows, Metadaten in anderen Audioprogrammen.
**Offen in Phase 1:** Analyse-/Verlauf-Felder im Projekt, Datenbank um Projektzuordnung erweitern, Import im Hintergrund-Thread, Deutsch.
**Einschränkungen:** Erkennung nur aus WAV-Metadaten (entfernbar). Ein vorhandener OriginatorReference-Wert wird beim Export ersetzt. ID-Eindeutigkeit nur je lokaler Datenbank. Kein Audio-Watermark, kein Dither, keine Wiedergabe.
**Extern nötig:** JUCE-Lizenz, Signierzertifikate (Apple, Windows).
**Nächstes:** Phase 1 abschließen, dann Phase 2 (LUFS, True Peak, Spektrum).
