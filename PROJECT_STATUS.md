# Projektstatus (29.12.2026)
**Vocal-Trennung:** Kern fertig (`src/separation`, ONNX Runtime 1.23.2), noch nicht in der App.
**Modell:** Release `modell-v1`, `htdemucs-wet.onnx` (HT-Demucs v4, MIT), SHA-256 319e5c46b4959c91976b7e3eb18f99a38dffb73a8e6976aa35fc40552c24b085.
**Tests:** Linux x86_64, 1 Kern: 3/3 Tests; 20 s synthetisches Signal mit echtem Modell getrennt, 27 s Rechenzeit, ca. 2,5 GB Arbeitsspeicher. Klangqualität und macOS noch nicht getestet.
**Einschränkungen:** nur Stereo mit 44,1 kHz; für macOS ist ONNX Runtime 1.23 erst ab macOS 13.4 vorgesehen.
**Als Nächstes:** Einbau in die App (Modelldatei wählen, Fortschritt, Abbrechen, Resampling, Export Vocal/Instrumental/beides), ONNX-Bibliothek in das App-Paket legen.
