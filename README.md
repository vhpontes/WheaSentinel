# WheaSentinel

**Universal Autonomous Hardware Telemetry, PCIe AER Compliance Auditor, Settings Modal & OSD Monitor for Windows (C++17 / Win32)**

[![Release](https://img.shields.io/github/v/release/vhpontes/WheaSentinel?color=4fc3f7&label=Release)](https://github.com/vhpontes/WheaSentinel/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20(x64)-0078d7)](#requirements--installation)
[![Compliance](https://img.shields.io/badge/Audit-SHA--256%20%2B%20SMBIOS-66bb6a)](#key-features-v202)

Read this documentation in **[Português do Brasil (README.pt-BR.md)](README.pt-BR.md)** | **[AI Agent Handoff Guide (AI_HANDOFF.md)](AI_HANDOFF.md)**.

---

## Overview
**WheaSentinel** is a lightweight, zero-HTTP, native Win32 hardware telemetry monitor, PCIe bus auditor, and compliance reporting tool engineered in C++17. It polls CPU (package and per-core/hybrid/CCD), GPU, and multi-drive NVMe S.M.A.R.T. sensors directly via signed kernel drivers and native Windows APIs while auditing Windows Event Logs in real time for **WHEA-Logger Event ID 17** (PCIe AER errors) and critical failures (`Kernel-Power` / `BugCheck`).

## Key Features (v2.1.0)
- **24h Day Charts & Throttling Markers:** A 0h–24h chart under each monitored item (CPU load / RAM, CPU, GPU load, GPU and every NVMe drive) with per-minute average and peak, alert-threshold line, WHEA / critical / PROCHOT markers, and a daily history CSV that survives restarts. See [24h Day Charts](#24h-day-charts-v210).
- **Native Win32 Settings Modal & `config.ini`:** View and modify thresholds, polling intervals, display/OSD options, alerts, CSV logging, and fleet alerting directly inside a native dark-themed modal (`Cfg` button or System Tray **Settings (Modal)**) with input validation, instant **Save & Apply**, and `config.ini` persistence.
- **Per-Core & Hybrid CPU Thermal Telemetry (Intel MSR + AMD Ryzen SMU):** Auto-detects CPU vendor via `__cpuid`, maps physical cores via `GetLogicalProcessorInformationEx`, classifies Intel hybrid cores via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), polls per-core MSR `0x19C` and AMD Ryzen CCDs (`RyzenSMU.bin`) via signed **PawnIO**, and tracks the real-time **Hotspot Core**.
- **Full Discrete GPU Thermal Coverage (AMD ADL + NVIDIA NVML):** Enumerates adapters via **DXGI**, tracks 3D utilization via **PDH**, and reads native temperatures from **AMD Radeon** (`atiadlxx.dll`) and **NVIDIA GeForce/RTX** (`nvml.dll`).
- **Multi-Drive NVMe S.M.A.R.T. Storage Thermals:** Queries physical drives (`\\.\PhysicalDrive0..7`) using `GENERIC_READ` + `IOCTL_STORAGE_QUERY_PROPERTY` (`StorageDeviceTemperatureProperty`) with zero third-party storage drivers.
- **PCIe Device Resolver & AER Diagnostics (WHEA ID 17):** Resolves `VEN_XXXX&DEV_YYYY` names from `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodes PCIe AER error bitmasks, checks link width, and filters `VEN_1002&DEV_AAE0` plus `C:\tmp\whea_ignore.txt`.
- **SHA-256 Compliance Audit Reports (`Audit`):** Exports self-contained HTML compliance reports (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) with SMBIOS firmware details, OS build, UEFI Secure Boot status, thermal policy table, per-core breakdown, WHEA/AER history, and a Windows CNG (`bcrypt.dll`) **SHA-256** integrity seal.
- **Click-Through OSD, Continuous CSV Recorder & Fleet Alerting:** Toggle borderless click-through OSD mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), background CSV telemetry logging (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`), and asynchronous JSON Webhook (`winhttp.dll`) + UDP Syslog (`ws2_32.dll`) alert forwarding.
- **Bilingual UI & Bilingual Setup (`EN` / `PT-BR`):** Instant UI language toggle persisted in Registry and locale-aware setup (`WheaSentinel_Setup_v2.1.0.exe`) with Unicode-safe strings.

## Settings Modal
Open it with the **`Cfg`** button on the panel (**`Config`** in PT-BR) or with **Settings (Modal)** in the System Tray menu (the tray entry also works in click-through OSD mode). The main panel is disabled while the modal is open.

| Group | Fields | Allowed range |
| :--- | :--- | :--- |
| `[Thresholds]` | Polling interval, CPU / GPU / NVMe alert | 500–10000 ms; 50–115 °C; 50–115 °C; 45–95 °C |
| `[Display]` | Start minimized, Always on top, Click-through OSD, OSD opacity, 24h charts | opacity 80–255 |
| `[Alerts]` | Beep on WHEA / critical events, Tray balloons | — |
| `[Telemetry]` | Continuous CSV log, CSV interval | 1–3600 s |
| `[Fleet]` | Webhook on/off + URL, Syslog on/off + host + port | URL must start with `http://` or `https://`; port 1–65535 |

- **Save & Apply** (or `Enter`) validates the form, writes every key to the active `config.ini`, reloads it, and applies it live: polling timer, always-on-top / OSD mode, CSV recorder, and fleet forwarding. Out-of-range numbers are clamped to the limits above.
- **Cancel** (or `Esc`) discards changes; **Open config.ini** opens the raw file in Notepad. The footer shows which file is in use (`config.ini` next to the executable, otherwise `C:\tmp\whea_config.ini`).
- `StartMinimized` takes effect on the next launch. `WindowX` / `WindowY` are not edited in the modal; the current panel position is preserved.

## 24h Day Charts (v2.1.0)
Each monitored item has a chart of the current day underneath it, from **0h to 24h**, so a technician can see the whole day at a glance instead of only the current reading.

| Chart | Area | Line |
| :--- | :--- | :--- |
| CPU / RAM | CPU load % (per-minute average) | RAM used % |
| CPU temperature | Package / hotspot °C (average) | Per-minute peak |
| GPU load | GPU 0 load % | GPU 1 load % (if present) |
| GPU temperature | Discrete GPU °C (average) | Per-minute peak |
| NVMe *n* (one per drive) | Drive °C (average) | Per-minute peak |

- **Resolution:** one point per minute (1,440 per day) storing the average and the peak, so short spikes are not lost.
- **Markers:** dashed red line at the alert threshold from `config.ini`; vertical columns where a **WHEA ID 17** (red), a **critical event** (purple) or **CPU thermal throttling / PROCHOT** (orange, Intel) happened; a blue line marks *now*. The top-right corner shows today's peak (red when it crossed the threshold).
- **History file:** every completed minute is appended to `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` (plain CSV with `_Avg` / `_Max` columns and an `Events` bitmask: `1` WHEA, `2` critical, `4` throttling). The file is reloaded at startup, so closing or restarting the app keeps the day's chart. A new day starts at midnight.
- **On / off:** `[Display] ShowDayCharts` or the **24h charts under each item** checkbox in the Settings modal. Charts are always hidden in OSD mode; the panel grows to fit them.
- **Throttling detection (Intel):** reads the *current* thermal-status and PROCHOT bits (0 and 2) of `IA32_THERM_STATUS` (per core) and `IA32_PACKAGE_THERM_STATUS`. While asserted, the CPU thermometer title shows `| PROCHOT`. AMD Ryzen has no equivalent public register, so no throttling marker is shown there.

## Configuration (`config.ini`)
```ini
[Thresholds]
PollIntervalMs=2000
CpuTempAlertC=85
GpuTempAlertC=85
NvmeTempAlertC=70

[Display]
StartMinimized=0
AlwaysOnTop=1
WindowX=20
WindowY=20
OsdMode=0
OsdOpacity=215
ShowDayCharts=1

[Alerts]
EnableBeep=1
EnableTrayBalloons=1

[Telemetry]
EnableCsvLog=0
CsvIntervalSec=5

[Fleet]
EnableWebhook=0
WebhookUrl=
EnableSyslog=0
SyslogHost=127.0.0.1
SyslogPort=514
```

## Requirements & Installation
1. **Recommended (Standalone Bilingual Setup):** Download **`WheaSentinel_Setup_v2.1.0.exe`** from the [Latest Release](https://github.com/vhpontes/WheaSentinel/releases/latest) and run as Administrator. It installs to `C:\Program Files\WheaSentinel`, registers the elevated `WheaSentinel_AutoStart` logon task, creates **Start Menu** (`WheaSentinel` folder with app + uninstall links) and **Desktop** shortcuts, and registers WheaSentinel in **Programs and Features** / **Apps & features**. Flags: `/pt`, `/en`, `/quiet`.
   - **Uninstall:** use **Apps & features**, the Start Menu link **Uninstall WheaSentinel**, or run `"C:\Program Files\WheaSentinel\uninstall.exe" /uninstall` (add `/quiet` for silent removal). The PawnIO driver and the reports/logs in `C:\tmp` are kept.
2. **Portable Execution:** Extract `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin`, and `RyzenSMU.bin` into the same directory and run `WheaSentinel.exe` elevated.

## Build from Source (MinGW-w64)
```powershell
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static-libgcc -static-libstdc++
```
```powershell
# Installer (needs WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin, RyzenSMU.bin in the folder)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v2.1.0.exe -luser32 -lshell32 -ladvapi32 -lole32 -luuid -static-libgcc -static-libstdc++
```

## Documentation & Architecture
- **[AI Agent Handoff Guide](AI_HANDOFF.md)**
- **[Roadmap (English)](ROADMAP.md)** | **[Roadmap (Português)](ROADMAP.pt-BR.md)**
- **[Changelog](CHANGELOG.md)**
- **[Architecture Decision Records (ADRs - EN)](docs/adr/README.md)** | **[Registros de Decisão Arquitetural (ADRs - PT-BR)](docs/pt-BR/adr/README.md)**

---
*Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.*