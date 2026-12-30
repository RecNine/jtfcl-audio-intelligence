# Projektstatus (29.12.2026)
**Ziel:** Prototyp zur eigenen Nutzung (kein Verkauf). KI-generierte Musik verbessern und an Studioproduktionen angleichen.
**Fertig:** Analyse, Bericht, Wiedergabe, EQ, Stereobreite, Kompressor, Limiter, Speichern der Reglerwerte, neues Layout.
**Tests:** Linux x86_64: 3/3 Tests. macOS Intel: Layout und Speichern in Ordnung (laut Auftraggeber).
**Versuch Vocal-Trennung:** Modell sherpa-onnx-spleeter-2stems-fp16 (GitHub k2-fsa/sherpa-onnx, Release source-separation-models, ca. 35 MB; Spleeter, MIT). Reine Modellrechnung mit ONNX Runtime 1.23 auf 1 CPU-Kern (Linux): ca. 2,4 s je Audiominute für beide Modelle. Eingang: STFT 4096/1024, 44,1 kHz, 1024 Bins (bis ca. 11 kHz), Form [2, Blöcke, 512, 1024]. Klangqualität noch nicht geprüft.
**Als Nächstes:** Trennung einbauen (STFT, Masken, Export Vocal/Instrumental/beides).
