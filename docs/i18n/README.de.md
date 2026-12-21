# WheaSentinel

[English](../../README.md) | [Português](../../README.pt-BR.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md) | [Русский](README.ru.md)

**Autonome Hardware-Telemetrie, PCIe-AER-Compliance-Prüfung und OSD-Monitor für Windows (C++17 / Win32).**

> Übersetzte Kurzfassung. Die vollständige, aktuelle Dokumentation steht in [README.md](../../README.md) (Englisch) und [README.pt-BR.md](../../README.pt-BR.md) (Portugiesisch).

## Was das Programm tut
WheaSentinel liest die Temperatur von CPU (Package und pro Kern, Intel-Hybridkerne P/E und AMD-Ryzen-CCDs), GPU (AMD ADL / NVIDIA NVML) und NVMe-SSDs (S.M.A.R.T.) und überwacht das Windows-Ereignisprotokoll in Echtzeit auf **WHEA-Logger ID 17** (PCIe-AER-Fehler), `Kernel-Power` und `BugCheck`.

## Hauptfunktionen
- 24-Stunden-Diagramme unter jedem Eintrag, vergrößertes Fenster, Alarmschwelle und Markierungen für WHEA / kritisch / PROCHOT.
- Natives **Einstellungen**-Fenster (Schaltfläche `Config` oder Infobereich-Menü), das `config.ini` schreibt.
- Mit **SHA-256** versiegelter HTML-Compliance-Bericht und **Beweispaket (ZIP)** mit `bundle.json` und `SHA256SUMS.txt`.
- Tägliches Ereignisprotokoll, transparenter OSD-Modus (Click-Through), kontinuierliches CSV-Protokoll und Flottenweiterleitung (JSON-Webhook / UDP-Syslog).
- Oberfläche und Installer in 8 Sprachen. Die Sprache wird über die Schaltfläche am unteren Rand gewählt und in der Registry gespeichert; beim ersten Start gilt die Windows-Sprache.

## Installation
1. **`WheaSentinel_Setup_v2.4.0.exe`** von [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) herunterladen und als Administrator starten. Installiert nach `C:\Program Files\WheaSentinel`, legt eine erhöhte Autostart-Aufgabe, Verknüpfungen und den Eintrag unter *Installierte Apps* an. Parameter: `/de` (oder andere Sprache: `/pt /en /es /fr /zh /ja /ru`) und `/quiet`.
2. Deinstallieren: *Installierte Apps*, Startmenü-Verknüpfung oder `uninstall.exe /uninstall [/quiet]`.
3. Immer **als Administrator** starten: ohne Erhöhung sind Kernel-Sensoren und NVMe nicht lesbar.

## Häufige Probleme
- *Warte auf Treiber...*: `PawnIOLib.dll`, `IntelMSR.bin` oder `RyzenSMU.bin` fehlt oder der PawnIO-Treiber ist nicht installiert. Den Installer verwenden.
- Keine GPU-Temperatur: Grafiktreiber aktualisieren (`atiadlxx.dll` / `nvml.dll`).
- Kein NVMe-Sensor: als Administrator starten; manche USB-Bridges / RAID / Intel RST liefern keine Temperatur.
- Alarm **WHEA PCIe (ID 17)**: Compliance-Bericht öffnen; er nennt das Gerät `VEN_XXXX&DEV_YYYY`. Karte neu einsetzen, anderen Slot testen, BIOS und Treiber aktualisieren.

## Hinweise
- HTML-Bericht, CSV-Kopfzeilen, Ereignisprotokoll und Flottennachrichten bleiben absichtlich auf Englisch (Audit-Artefakte).
- Die Übersetzungen sind ein maschineller Entwurf; Korrekturen sind willkommen (Pull Request oder Issue).
- Lizenz Apache-2.0. Siehe auch: [ADR-015](../adr/ADR-015-multilanguage-ui-and-installer.md), [Datenschutz](../PRIVACY.md), [Sicherheit](../../SECURITY.md).

*Entwickelt von Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
