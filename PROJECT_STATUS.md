# Projektstatus (29.12.2026)
**Ziel:** Prototyp zur eigenen Nutzung (kein Verkauf). KI-generierte Musik verbessern und an Studioproduktionen angleichen.
**Fertig:** Analyse, Bericht, Wiedergabe, EQ, Stereobreite, Kompressor, Limiter, Speichern der Reglerwerte, neues Layout.
**Tests:** Linux x86_64: 3/3 Tests. macOS Intel: Layout und Speichern in Ordnung (laut Auftraggeber).
**Vocal-Trennung, Rechenzeit je Audiominute, 1 CPU-Kern (Linux):** Spleeter (ONNX) ca. 2,4 s nur Modell; HT-Demucs v4 (PyTorch, Architektur mit Zufallsgewichten) ca. 36 s. Auf macOS Intel nicht gemessen.
**Entscheidung:** HT-Demucs zuerst, Modell austauschbar halten. Kandidat: ONNX-Fassung (ca. 174 MB, Eingang [1, 2, 343980]) auf Hugging Face; Spleeter als Ausweichlösung. Stem Fission ist für diesen Rechner zu groß.
**Als Nächstes:** ONNX Runtime 1.23 einbinden, Trennung und Export (Vocal, Instrumental, beides).
