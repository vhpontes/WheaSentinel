# AI Handoff Guide — WheaSentinel (v2.4.0)

> Short version. The full context guide is **[ai_agent_handoff_context_guide.md](ai_agent_handoff_context_guide.md)**.

## Project Overview
**WheaSentinel** (`vhpontes/WheaSentinel`) is a native C++17 / Win32 hardware telemetry monitor, PCIe WHEA-Logger Event ID 17 and AER auditor, continuous CSV recorder, borderless click-through OSD overlay, fleet alert forwarder, and SHA-256 signed HTML Compliance report generator for Windows 10/11 (x64).

## Core Architecture & Source Files
- `WheaSentinel.cpp`: Main application (v2.4.0) in a single file:
  - universal CPU telemetry via **PawnIO** (`IntelMSR.bin` per-core P-Core / E-Core, `RyzenSMU.bin` SMU / CCDs);
  - GPU monitoring via DXGI + PDH + AMD ADL (`atiadlxx.dll`) / NVIDIA NVML (`nvml.dll`);
  - NVMe S.M.A.R.T. temperature via `GENERIC_READ` storage IOCTL (`\\.\PhysicalDrive0..7`);
  - multi-language UI (PT, EN, ES, FR, DE, ZH, JA, RU): `LangPack` / `ChartText` / `ChartDetailText` / `SettingsText` tables with `*_PACKS[]` arrays and `LANG_INFO[]`, popup language menu, per-language UI font (`CreateUiFonts`), same table scheme in `installer.cpp` (`INST_LANGS[]`), see ADR-015;
  - PCIe registry device resolver and AER bitmask decoder for WHEA ID 17;
  - CSV telemetry writer and click-through OSD mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`);
  - `[Fleet]` JSON Webhook (`winhttp.dll`) and UDP Syslog (`ws2_32.dll`);
  - SHA-256 HTML Compliance report (`bcrypt.dll`);
  - native Win32 **Settings modal** (`SettingsWndProc`, `ShowSettingsModal`, `SaveSettingsFromModal`, `ApplyRuntimeConfig`);
  - **24h day charts** (`RecordDayHistory`, `DrawDayChart`, history CSV `C:\tmp\WheaSentinel_History_YYYYMMDD.csv`) and Intel PROCHOT / throttling flag (`g_cpuThrottling`), see ADR-011;
  - **daily event log** (`LogEvent`, `LogEventAt`, `PurgeOldEventLogs`, files `C:\tmp\WheaSentinel_Events_YYYYMMDD.log`, `[Logs] RetentionDays` / `ReportDays`) with start-up catch-up of WHEA / Level 1 events raised while the app was closed, and the Compliance report **Event Log** tab (`BuildEventLogDaysScript`, `LOG_TAB_CSS` / `LOG_TAB_HTML` / `LOG_TAB_JS`), see ADR-013;
  - **expanded chart window** (`ShowChartDetail`, `ChartWndProc`, `PaintChartWindow`): click-to-expand, hover read-out, zoom / pan, previous days, see ADR-012;
  - **compliance evidence bundle** (`ExportComplianceBundle`, `BuildComplianceHtml`, `CollectFilteredEventLog`, `BuildStoredZip`): ZIP with HTML report, `bundle.json`, CSV slice, minute history, daily event logs, filtered System event log and `SHA256SUMS.txt`, see ADR-014.
- `installer.cpp`, `installer.rc` & `installer.manifest`: bilingual (PT-BR / EN) elevated installer (`WheaSentinel_AutoStart`) with `GetUserDefaultUILanguage()` detection, `/pt`, `/en` and `/quiet` flags, `\uXXXX` Unicode escapes, native Start Menu / Desktop shortcuts, Programs and Features entry, and a self-copy `uninstall.exe` (`/uninstall`). Build with `-lole32 -luuid`.

## Bilingual Documentation Map
- **English (EN):** `README.md`, `ROADMAP.md`, `CHANGELOG.md`, `docs/adr/README.md`, `docs/adr/ADR-001` through `ADR-015`.
- **Portuguese (PT-BR):** `README.pt-BR.md`, `ROADMAP.pt-BR.md`, `docs/pt-BR/adr/README.md`, `docs/pt-BR/adr/ADR-001` through `ADR-015`.

## Build Command (MinGW-w64)
```powershell
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static
```

## Rules for Agents
1. Read the current file before editing it; do code (`.cpp` / installer), build and Windows test first, then docs.
2. Preserve language parity between EN and PT-BR files when adding features, roadmap items, or ADRs.
3. Avoid raw non-ASCII characters in new C++ wide-string literals; use `\uXXXX` escapes and pass `-finput-charset=UTF-8` to g++.
4. Do not generate Markdown through PowerShell double-quoted strings: the backtick is an escape character there and has already corrupted this file and ADR-007 once (`` `a ``, `` `b ``, `` `n ``, `` `0 `` were eaten). Write files with a single-quoted here-string (`@' ... '@`) or an editor.
5. Credit Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) where appropriate in documentation and reports.
