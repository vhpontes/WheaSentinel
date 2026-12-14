# WheaSentinel

**Universal Autonomous Hardware Telemetry, PCIe AER Compliance Auditor, Settings Modal & OSD Monitor for Windows (C++17 / Win32)**

[![Release](https://img.shields.io/github/v/release/vhpontes/WheaSentinel?color=4fc3f7&label=Release)](https://github.com/vhpontes/WheaSentinel/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20(x64)-0078d7)](#requirements--installation)
[![Compliance](https://img.shields.io/badge/Audit-SHA--256%20%2B%20SMBIOS-66bb6a)](#key-features-v230)

Read this documentation in **[Português do Brasil (README.pt-BR.md)](README.pt-BR.md)** | **[AI Agent Handoff Guide (AI_HANDOFF.md)](AI_HANDOFF.md)**.

---

## Overview
**WheaSentinel** is a lightweight, zero-HTTP, native Win32 hardware telemetry monitor, PCIe bus auditor, and compliance reporting tool engineered in C++17. It polls CPU (package and per-core/hybrid/CCD), GPU, and multi-drive NVMe S.M.A.R.T. sensors directly via signed kernel drivers and native Windows APIs while auditing Windows Event Logs in real time for **WHEA-Logger Event ID 17** (PCIe AER errors) and critical failures (`Kernel-Power` / `BugCheck`).

![WheaSentinel v2.1.0 with 24h charts and the Settings modal (PT-BR UI)](docs/images/wheasentinel-v2.1.0-pt-BR.png)

## Key Features (v2.3.0)
- **24h Day Charts, Expanded View & Throttling Markers:** A 0h–24h chart under each monitored item (CPU load / RAM, CPU, GPU load, GPU and every NVMe drive) with per-minute average and peak, alert-threshold line, WHEA / critical / PROCHOT markers, a daily history CSV that survives restarts, and a click-to-expand window with hover read-out, zoom and previous days. See [24h Day Charts](#24h-day-charts-v210).
- **Native Win32 Settings Modal & `config.ini`:** View and modify thresholds, polling intervals, display/OSD options, alerts, CSV logging, and fleet alerting directly inside a native dark-themed modal (`Cfg` button or System Tray **Settings (Modal)**) with input validation, instant **Save & Apply**, and `config.ini` persistence.
- **Per-Core & Hybrid CPU Thermal Telemetry (Intel MSR + AMD Ryzen SMU):** Auto-detects CPU vendor via `__cpuid`, maps physical cores via `GetLogicalProcessorInformationEx`, classifies Intel hybrid cores via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), polls per-core MSR `0x19C` and AMD Ryzen CCDs (`RyzenSMU.bin`) via signed **PawnIO**, and tracks the real-time **Hotspot Core**.
- **Full Discrete GPU Thermal Coverage (AMD ADL + NVIDIA NVML):** Enumerates adapters via **DXGI**, tracks 3D utilization via **PDH**, and reads native temperatures from **AMD Radeon** (`atiadlxx.dll`) and **NVIDIA GeForce/RTX** (`nvml.dll`).
- **Multi-Drive NVMe S.M.A.R.T. Storage Thermals:** Queries physical drives (`\\.\PhysicalDrive0..7`) using `GENERIC_READ` + `IOCTL_STORAGE_QUERY_PROPERTY` (`StorageDeviceTemperatureProperty`) with zero third-party storage drivers.
- **PCIe Device Resolver & AER Diagnostics (WHEA ID 17):** Resolves `VEN_XXXX&DEV_YYYY` names from `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodes PCIe AER error bitmasks, checks link width, and filters `VEN_1002&DEV_AAE0` plus `C:\tmp\whea_ignore.txt`.
- **SHA-256 Compliance Audit Reports (`Audit`):** Exports self-contained HTML compliance reports (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) with SMBIOS firmware details, OS build, UEFI Secure Boot status, thermal policy table, per-core breakdown, WHEA/AER history, and a Windows CNG (`bcrypt.dll`) **SHA-256** integrity seal.
- **Compliance Evidence Bundle (ZIP / JSON, v2.3.0):** One click (**Compliance** button → **Export Evidence Bundle (ZIP)**, or the System Tray) packs the sealed HTML report, a `bundle.json` summary, the CSV telemetry slice and the 24h minute history for the last *N* hours, the filtered Windows System event log, and a `SHA256SUMS.txt` manifest into `C:\tmp\WheaSentinel_Evidence_<HOST>_YYYYMMDD_HHMMSS.zip`. See [Compliance Evidence Bundle](#compliance-evidence-bundle-v230).
- **Click-Through OSD, Continuous CSV Recorder & Fleet Alerting:** Toggle borderless click-through OSD mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), background CSV telemetry logging (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`), and asynchronous JSON Webhook (`winhttp.dll`) + UDP Syslog (`ws2_32.dll`) alert forwarding.
- **Bilingual UI & Bilingual Setup (`EN` / `PT-BR`):** Instant UI language toggle persisted in Registry and locale-aware setup (`WheaSentinel_Setup_v2.3.0.exe`) with Unicode-safe strings.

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
- **Expanded view (v2.2.0):** click any chart (the cursor turns into a hand) to open it in a large, resizable window with value and time axes and the day's average and peak. Hover to read the exact minute (time, average, peak, second series, events); use the **mouse wheel** to zoom the time axis from 24h down to 30 minutes, **drag** to pan, **double-click** to see the whole day again and **Esc** to close. **◀ / ▶ / Today** (or the arrow keys) show previous days from the history CSV files.
- **On / off:** `[Display] ShowDayCharts` or the **24h charts under each item** checkbox in the Settings modal. Charts are always hidden in OSD mode; the panel grows to fit them.
- **Throttling detection (Intel):** reads the *current* thermal-status and PROCHOT bits (0 and 2) of `IA32_THERM_STATUS` (per core) and `IA32_PACKAGE_THERM_STATUS`. While asserted, the CPU thermometer title shows `| PROCHOT`. AMD Ryzen has no equivalent public register, so no throttling marker is shown there.

## Compliance Evidence Bundle (v2.3.0)
Click **Compliance** on the panel and choose **Export Evidence Bundle (ZIP)** (the same menu still offers the HTML report), or use the System Tray entry. The window is `[Compliance] BundleHours` (default 24 h, 1–168), editable in the Settings modal. When it finishes, a dialog shows the path, the counts and the ZIP SHA-256, and Explorer opens with the file selected.

| File in the ZIP | Content |
| :--- | :--- |
| `compliance_report.html` | The same SHA-256-sealed HTML report as **Export Compliance Report (HTML)** |
| `bundle.json` | Schema `wheasentinel.evidence-bundle/1`: host, window, `COMPLIANT` / `ATTENTION_REQUIRED` status, system identity, thresholds, event counts and list, and the size and SHA-256 of every other file |
| `telemetry_slice.csv` | Rows of `WheaSentinel_Telemetry_YYYYMMDD.csv` inside the window (header only if CSV logging was off) |
| `history/WheaSentinel_History_YYYYMMDD.csv` | Per-minute history of each day that overlaps the window |
| `event_log.xml` | System log events in the window: every **WHEA-Logger** event, **Kernel-Power 41**, **BugCheck 1001** and any **Level 1 (Critical)** event, as rendered by `EvtRender` (up to 5000) |
| `app_event_log.txt`, `whea_ignore.txt` | WheaSentinel's own event log and the PCIe ignore list, when present |
| `SHA256SUMS.txt` | SHA-256 of every file above (`sha256sum -c` / `Get-FileHash` format) |

The status in `bundle.json` is `COMPLIANT` only when the window has no unignored WHEA ID 17, no Kernel-Power 41, no BugCheck 1001 and no Level 1 event. A `.zip.sha256` sidecar is written next to the ZIP. The ZIP is stored without compression, so it opens in Windows Explorer and any unzip tool. Check it in PowerShell:
```powershell
Get-FileHash .\WheaSentinel_Evidence_*.zip -Algorithm SHA256   # compare with the .zip.sha256 sidecar
```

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

[Compliance]
BundleHours=24

[Fleet]
EnableWebhook=0
WebhookUrl=
EnableSyslog=0
SyslogHost=127.0.0.1
SyslogPort=514
```

## Requirements & Installation
1. **Recommended (Standalone Bilingual Setup):** Download **`WheaSentinel_Setup_v2.3.0.exe`** from the [Latest Release](https://github.com/vhpontes/WheaSentinel/releases/latest) and run as Administrator. It installs to `C:\Program Files\WheaSentinel`, registers the elevated `WheaSentinel_AutoStart` logon task, creates **Start Menu** (`WheaSentinel` folder with app + uninstall links) and **Desktop** shortcuts, and registers WheaSentinel in **Programs and Features** / **Apps & features**. Flags: `/pt`, `/en`, `/quiet`.
   - **Uninstall:** use **Apps & features**, the Start Menu link **Uninstall WheaSentinel**, or run `"C:\Program Files\WheaSentinel\uninstall.exe" /uninstall` (add `/quiet` for silent removal). The PawnIO driver and the reports/logs in `C:\tmp` are kept.
2. **Portable Execution:** Download **`WheaSentinel_Portable_v2.3.0.zip`** (or extract `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin`, and `RyzenSMU.bin`) into one folder and run `WheaSentinel.exe` elevated. The PawnIO driver must already be installed for CPU temperatures.

## Build from Source (MinGW-w64)
```powershell
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static
```
```powershell
# Installer (needs WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin, RyzenSMU.bin in the folder)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v2.3.0.exe -luser32 -lshell32 -ladvapi32 -lole32 -luuid -static
```

## For Technicians: Troubleshooting
Run WheaSentinel **as Administrator**. Without elevation the kernel sensors (CPU MSR / SMU) and the NVMe drives cannot be read.

| What you see | Likely cause | What to do |
| :--- | :--- | :--- |
| `Sensors: Partial` in the header | CPU (PawnIO) or GPU temperature is not available | Check the two rows below. |
| `CPU Intel MSR` / `AMD SMU` shows *Waiting for driver...* | `PawnIOLib.dll`, `IntelMSR.bin` or `RyzenSMU.bin` is not next to `WheaSentinel.exe`, the PawnIO driver is not installed, or the app is not elevated | Use the installer (it installs PawnIO), or keep the four files together in the portable folder and run elevated. |
| No GPU temperature | AMD: `atiadlxx.dll`; NVIDIA: `nvml.dll`. Both come with the GPU driver | Update or reinstall the GPU driver. Integrated GPUs only show load. |
| `NVMe Storage: No S.M.A.R.T. thermal sensor` | Not elevated; the drive sits behind a USB bridge, RAID or Intel RST/VMD controller that does not pass `StorageDeviceTemperatureProperty` | Run elevated; on RST/VMD systems try the Microsoft `stornvme` driver. Versions before v2.1.0 never read NVMe temperatures (wrong property id). |
| CPU thermometer title shows `\| PROCHOT` / orange columns in the CPU chart | The CPU is thermally throttling right now (Intel) | Check cooling, paste, fan curves and power limits. |
| Red columns in the charts / `WHEA PCIe (ID 17)` alert | A PCIe AER error was logged | Open **Log** or export the **Compliance** report: it names the device (`VEN_XXXX&DEV_YYYY`), the AER bits and the link width. Reseat the card / riser, test another slot, update chipset drivers and BIOS. |
| Purple columns / `System (Critical)` alert | `Kernel-Power 41` or `BugCheck` (unexpected shutdown / BSOD) | Correlate the time with the temperature and WHEA charts of the same minute. |
| A device floods WHEA alerts and is known to be harmless | — | Tray menu **Ignore Device (VEN_XXXX&DEV_YYYY)**; the list lives in `C:\tmp\whea_ignore.txt`. |

### Files WheaSentinel writes
| File | Content |
| :--- | :--- |
| `config.ini` next to the `.exe`, otherwise `C:\tmp\whea_config.ini` | All settings |
| `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` | Per-minute average / peak of every series and the event bitmask (`1` WHEA, `2` critical, `4` throttling) used by the 24h charts |
| `C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv` | Continuous telemetry when **CSV** is enabled |
| `C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html` | Compliance report with SHA-256 seal |
| `C:\tmp\WheaSentinel_Evidence_<HOST>_YYYYMMDD_HHMMSS.zip` (+ `.zip.sha256`) | Compliance evidence bundle |
| `C:\tmp\historico_erros.log` | WHEA / critical event log |
| `C:\tmp\whea_ignore.txt` | Ignored PCIe devices |

### Verifying a download
Every release lists the SHA-256 of each file in `SHA256SUMS.txt` and in the release notes. In PowerShell:
```powershell
Get-FileHash .\WheaSentinel_Setup_v2.3.0.exe -Algorithm SHA256
```

## Tested Hardware
| CPU | GPU | Storage | Windows | Status |
| :--- | :--- | :--- | :--- | :--- |
| Intel Core hybrid (P / E cores, UHD 770) | AMD Radeon 550 (ADL) | ADATA IM2P33F3A NVMe | Windows 11 x64 | ✅ v2.1.0: CPU per-core, GPU, NVMe, 24h charts |

Tested something else? Open a **[Hardware report](https://github.com/vhpontes/WheaSentinel/issues/new?template=hardware_report.yml)** so the table grows. Bugs go to **[Bug report](https://github.com/vhpontes/WheaSentinel/issues/new?template=bug_report.yml)**.

## Documentation & Architecture
- **[AI Agent Handoff Guide](AI_HANDOFF.md)**
- **[Roadmap (English)](ROADMAP.md)** | **[Roadmap (Português)](ROADMAP.pt-BR.md)**
- **[Changelog](CHANGELOG.md)**
- **[Architecture Decision Records (ADRs - EN)](docs/adr/README.md)** | **[Registros de Decisão Arquitetural (ADRs - PT-BR)](docs/pt-BR/adr/README.md)**

---
*Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.*