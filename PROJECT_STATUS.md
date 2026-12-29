# Projektstatus (29.12.2026)
**Phase:** 1 Foundation umgesetzt (Abnahme nach Test dieses Pakets), Phase 2 Analyse begonnen.
**Neu:** Audio wird im Hintergrund geladen; Logo (sobald resources/logo.png vorliegt) und Copyright-Zeile; Oberfläche Englisch/Deutsch nach Systemsprache; klare Meldung bei fehlender Audiodatei; Messungen: Integrated LUFS, True Peak, Sample Peak, RMS, Crest, Stereo-Korrelation, Clipping.
**Tests:** Linux x86_64: 3/3 Tests (LUFS und True Peak gegen synthetische Referenzsignale), Start mit Logo per Bildschirmfoto geprüft. Weitere Plattformen erst am Projektende; während der Entwicklung nur macOS Intel.
**Offen Phase 2:** Short-Term und Momentary LUFS, Spektrumanalyse, Transienten/Frequenzbalance, ausführlicher Analysebericht, Speicherung im Projekt. Offizielle EBU-Testdateien noch nicht geprüft.
**Einschränkungen:** Erkennung der Kennung nur aus WAV-Metadaten. Kein Audio-Watermark, keine Wiedergabe.
**Extern nötig:** JUCE-Lizenz, Signierzertifikate.
