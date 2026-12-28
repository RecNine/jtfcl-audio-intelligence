# Architektur

    app (JUCE UI)
      -> session (Projekt, Undo, Render-Jobs)
        -> mastering | restoration | intelligence | watermark
          -> core DSP (JUCE-frei)
    services: license | update | metadata

- Threads: Audio (realtime), Analyse/Render (Worker), UI. Austausch über lock-freie Queues und atomare Parameter.
- Hybrid Engine: Intelligence liefert `AnalysisReport`, Regeln (später optional ein lokales Modell) erzeugen einen `MasteringPlan`, die DSP-Kette rendert ihn deterministisch.
- Restoration läuft vor Mastering; Watermark als letzte Audiostufe vor dem Dithering, danach Verifikation.
- Erweiterungen: zuerst statisch registrierte Module hinter `Processor` und einer Registry. Ladbare Binärmodule erst mit stabiler C-ABI und Signaturprüfung.
- Lizenz/Update: Ed25519-Signaturen mit geprüfter Bibliothek, keine eigene Kryptografie; nur öffentliche Schlüssel in der App.

Umgesetzt: `Processor`-Schnittstelle, Gain/Sample-Peak, App-Fenster. Alles andere ist geplant.

## Diagramm (Zielbild)
```mermaid
flowchart TD
  UI --> Application --> Project[Project / Metadata / Presets]
  Application --> Engine[Audio Engine + Processing Graph]
  Engine --> DSP & Analysis & Restoration & Mastering & Watermark
  Application --> Services[Licensing / Update / Modules]
  Engine --> Export
```
Stand Phase 1: `src/core` (DSP, Schnittstellen), `src/io` (Audio, Projekt, ID-Registry), `src/app` (UI). Leere Ordner unter `src/` sind reserviert.
