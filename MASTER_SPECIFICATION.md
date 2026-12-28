# Master-Spezifikation (Entwurf)
> Kurzfassung. Maßgeblich ist die vollständige Master-Spezifikation 1.0.0 des Auftraggebers; diese Datei damit ersetzen.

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

Offen: Preismodell, Dateiformate, Plug-in-Versionen (VST3/AU).
