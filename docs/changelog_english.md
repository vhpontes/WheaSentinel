# Changelog
> **Obsolete (v1.x).** This document describes the old Libre Hardware Monitor based version and no longer matches the current program. See [README.md](../README.md), [CHANGELOG.md](../CHANGELOG.md) and the [ADRs](adr/README.md).

## [1.1.0] - 2026-12-07
### Added
- Native bilingual support (English / Portuguese) embedded in the C++17 binary with an instant footer toggle button (PT / EN).
- Automatic language preference persistence in the Windows Registry (HKEY_CURRENT_USER\Software\WheaSentinel, Language value).
- Linked -ladvapi32 and added #ifndef UNICODE include guards for zero-warning compilation.

All notable changes to this project are documented in this file, adhering to [Keep a Changelog](https://keepachangelog.com/en/1.0.0/) and [Semantic Versioning](https://semver.org/).

---

## [1.0.1] - 2026-12-04

### Fixed
* **Deterministic JSON Block Parser (`ExtractTempBySensorId`):** Fixed thermal sensor extraction from Libre Hardware Monitor's `http://localhost:8093/data.json` endpoint. Because `"Value"` precedes `"SensorId"` inside each JSON leaf object, the parser now isolates the exact `{ ... }` block matching the target sensor, fixing missing readings for the **AMD Radeon 550** (`/gpu-amd/0/temperature/0`) and preventing cross-reads with `Distance to TjMax` on the CPU.

### Changed
* **Project Rebranding to `WheaSentinel`:** Renamed the repository, source file (`WheaSentinel.cpp`), compiled binary (`WheaSentinel.exe`), window class, HTTP User-Agent, and global Mutex (`Global\WheaSentinelCppMutex`).
* **Versioned Directory Consolidation:** Consolidated source code and binary inside `C:\Projetos\WheaSentinel\`, keeping only dynamic runtime files (`historico_erros.log` and `ultimo_recordid_whea.txt`) in `C:\tmp\`.
* **UAC-Free Scheduled Task:** Configured `AutoStart_Painel_Monitor` with `RunLevel Limited` pointing directly to the native binary.

---

## [1.0.0] - 2026-12-04

### Added
* **Complete Rewrite in C++17 / Win32 API:** Full native port from the PowerShell/WPF prototype compiled via MSYS2 UCRT64 (`g++ -mwindows -municode`), reducing RAM usage from ~55 MB to `< 6 MB` and removing the VBScript launcher (`iniciar_oculto.vbs`).
* **Single-Instance Lock:** Added `CreateMutexW` (`Global\WheaSentinelCppMutex`) to prevent duplicate instances.
* **Dual Graphical Thermometers (30 °C – 100 °C Scale):**
  * Independent temperature bars for **CPU Package** and **AMD Radeon 550** rendered via double-buffered GDI (`BitBlt`).
  * Vertical red peak marker and continuous **`Min | Avg | Max`** session statistics.
* **Native Hardware & Event Log Monitoring:**
  * CPU load via `GetSystemTimes`, RAM usage via `GlobalMemoryStatusEx`, and Multi-GPU 3D load (`ven_8086` and `ven_1002`) via `pdh.lib`.
  * Asynchronous `System` channel querying via `wevtapi.lib` (`EvtQuery`) for **WHEA-Logger (ID 17)** and critical failures (`Level = 1`).
* **Persistence & Controls:** Automatic logging to `C:\tmp\historico_erros.log` with **Open Log** and **Reset Alerts** buttons.

---

## [0.3.0] - 2026-12-04 (PowerShell / WPF Prototype)

### Added
* **WPF Visual Thermometers:** Temperature progress bars (30 °C to 100 °C) with a red peak indicator and `Min | Avg | Max` statistics for CPU and Radeon 550.
* **`Open Log` Button:** Quick-launch button to open `C:\tmp\historico_erros.log` in Notepad directly from the monitor window.

---

## [0.2.0] - 2026-12-04 (PowerShell / WPF Prototype)

### Added
* **Persistent Log File:** Automatic logging of new WHEA ID 17 events and critical system failures to `C:\tmp\historico_erros.log` with timestamps and `RecordId`.
* **PCIe Device Noise Filter:** Silent suppression of corrected errors originating exclusively from `VEN_1002&DEV_AAE0` (Radeon 550 HDMI/DP audio controller).

---

## [0.1.0] - 2026-12-04 (Initial Prototype)

### Added
* First working PowerShell + XAML WPF (*Always on Top*) prototype monitoring CPU, RAM, Intel UHD 770, Radeon 550, WHEA-Logger events, and critical errors via `Get-WinEvent`.
