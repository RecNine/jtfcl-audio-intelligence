# Projektstatus (28.12.2026)
**Phase:** 1 Foundation, noch nicht abgenommen.
**Fertig:** Import (WAV/AIFF/FLAC/MP3, Mono/Stereo), Wellenform, WAV-Export 16/24/32 Bit, Projektdatei (JSON, Schema 1), jtfcl-ID mit SQLite, Engine-Schnittstellen.
**Tests:** GitHub Actions (Run 4): Build und Tests erfolgreich unter macOS ARM64, macOS Intel, Windows x64, Linux x86_64. Lokal unter Linux: App läuft unter Xvfb 6 s ohne Absturz.
**Ungetestet:** Bedienung der Oberfläche, MP3/FLAC/AIFF-Import, App-Start unter macOS und Windows.
**Offen in Phase 1:** vorhandene Kennung in Dateien erkennen (Metadaten), Analyse-/Verlauf-Felder im Projekt, Datenbank um Projektzuordnung erweitern, Import im Hintergrund-Thread, Deutsch.
**Einschränkungen:** ID-Eindeutigkeit nur je lokaler Datenbank. Export ohne Metadaten, Watermark und Dither. Keine Wiedergabe.
**Extern nötig:** JUCE-Lizenz, Signierzertifikate (Apple, Windows).
**Nächstes:** Phase 1 abschließen, dann Phase 2 (LUFS, True Peak, Spektrum).
