# Master-Spezifikation (Entwurf)
> Kurzfassung. Maßgeblich ist die vollständige Master-Spezifikation 1.0.0 des Auftraggebers zusammen mit den Ergänzungen unten.

Zielgruppe: Musiker, Produzenten, Studios, Archive. Nicht-destruktiv, offline-fähig.

| Bereich | Anforderung |
|---|---|
| Hybrid Mastering | Regelbasierte DSP-Kette (EQ, Dynamik, Stereo, True-Peak-Limiter); Analyse/Modell schlägt nur Parameter vor, Nutzer kann alles ändern |
| Audio Intelligence | LUFS (ITU-R BS.1770), True Peak, Spektrum, Dynamik, Fehlererkennung, Referenzvergleich |
| Restoration | De-Click, De-Clip, De-Hum, De-Noise, De-Ess; Vorher/Nachher und Differenzsignal |
| Eigene DSP | Deterministisch, 44,1–192 kHz, intern Float |
| Audio-Watermark | Optional, unhörbar, Ziel: übersteht Neukodierung; Robustheit und Hörbarkeit messen |
| Metadata-Watermark | Signierter Herkunftsdatensatz in BWF/iXML/ID3; entfernbar, daher kein Kopierschutz |
| Lizenz | Signierte Lizenzdatei, offline prüfbar, Kulanzfrist |
| Update | Signiertes Manifest, Nutzer bestätigt, Rollback |

## Ergänzung 1 (29.12.2026): Vocal-/Instrumental-Trennung
- Jede importierte Musikdatei wird in zwei Spuren getrennt: Vocal und Instrumental.
- Export wählbar: nur Vocal, nur Instrumental oder beides als getrennte Dateien.
- Offline auf dem Rechner, im Hintergrund, mit Fortschrittsanzeige; Original bleibt unverändert.
- Benötigt ein lokales ML-Modell. Code und Modellgewichte müssen kommerziell nutzbar lizenziert sein (LICENSES.md).
- Trennung ist nie perfekt; Qualität wird gemessen und angehört, nicht versprochen.

Offen: Preismodell, Dateiformate, Plug-in-Versionen (VST3/AU).
