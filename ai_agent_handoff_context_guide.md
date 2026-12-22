# WheaSentinel — AI Agent Handoff & Context Guide (v2.4.0)

## 1. Mission & Project Identity
- **Repository:** `vhpontes/WheaSentinel` (`main` branch, next tag `v2.4.0`; pushing a `v*` tag builds and publishes the release from `.github/workflows/build.yml`)
- **Primary Language & Stack:** C++17, native Win32 APIs (`user32`, `gdi32`, `dxgi`, `pdh`, `wevtapi`, `shell32`, `comctl32`, `advapi32`, `bcrypt`, `winhttp`, `ws2_32`), compiled with **MinGW-w64** (`g++` and `windres`).
- **Design Philosophy:** Zero external HTTP/JSON server dependency, deterministic low-overhead background telemetry, full bilingual support (`EN` and `PT-BR`), and native Win32 UI/UX.
- **Authors / Attribution:** Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.

---

## 2. Current State (`v2.4.0`)
1. **Universal CPU & Per-Core Thermal Telemetry:**
   - Detects CPU vendor via `__cpuid(0)` (`GenuineIntel` vs. `AuthenticAMD`) and loads the signed **PawnIO** kernel driver (`PawnIOLib.dll`) plus signed bytecode modules (`IntelMSR.bin` and `RyzenSMU.bin`).
   - Enumerates physical cores via `GetLogicalProcessorInformationEx(RelationProcessorCore)`, classifies Intel hybrid cores via `CPUID` leaf `0x1A` (`0x40` = `P-Core`, `0x20` = `E-Core`), polls per-core `IA32_THERM_STATUS` (`0x19C`) using `SetThreadAffinityMask`, and reads AMD SMU/CCD thermal registers (`0x00059800`, `0x00059954`, `0x00059958`) to track the real-time **Hotspot Core**.
2. **GPU & Multi-Drive NVMe Telemetry:**
   - Enumerates adapters via DXGI (`IDXGIFactory::EnumAdapters`), tracks 3D utilization via PDH (`\GPU Engine(*engtype_3D)\Utilization Percentage`), and polls discrete GPU temperatures via AMD ADL (`atiadlxx.dll`) or NVIDIA NVML (`nvml.dll`).
   - Polls `\\.\PhysicalDrive0..7` with `GENERIC_READ` using `IOCTL_STORAGE_QUERY_PROPERTY` (`PropertyId = 52`, `StorageDeviceTemperatureProperty`) and reads product model names (`PropertyId = 0`).
3. **WHEA PCIe ID 17 Resolver, AER Diagnostics & Ignore List:**
   - Queries `System` event log for `Microsoft-Windows-WHEA-Logger` Event ID `17` and critical system events (`Level=1`).
   - Extracts `VEN_XXXX&DEV_YYYY`, resolves friendly names and link width from `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodes AER error bitmasks (`ErrorStatus` / `CorrectableErrorStatus`), and filters `VEN_1002&DEV_AAE0` plus entries in `C:\tmp\whea_ignore.txt`.
4. **Native Settings Modal, `config.ini`, Click-Through OSD & CSV Recorder:**
   - Native dark-themed Win32 Settings modal (`SettingsWndProc`, see ADR-009) accessible from the `Cfg` (EN) / `Config` (PT-BR) button or System Tray (`Settings (Modal)` / `Configurações (Modal)`), persisted to `config.ini` (in the executable directory or `C:\tmp\whea_config.ini`).
   - Built at runtime with `CreateWindowExW` (no `.rc` dialog); owner-disabled modal with `IsDialogMessageW` keyboard navigation; **Save & Apply** validates (Webhook URL `http(s)://`, Syslog host), clamps ranges, writes every key, then calls `LoadOrCreateConfig()` + `ApplyRuntimeConfig()` (shared with tray **Reload config.ini**).
   - **History note:** v2.0.1 announced this modal, but its commit left `WheaSentinel.cpp` identical to v2.0.0. The code actually ships in v2.0.2.
   - Supports borderless click-through OSD mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), continuous CSV logging (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`), and hot-reloading.
5. **SHA-256 Compliance Reports & Fleet Alerting (`[Fleet]`):**
   - Exports dark-themed HTML compliance reports (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) with SMBIOS firmware info, OS build, UEFI Secure Boot state, thermal policy table, per-core table, WHEA/AER history, and a Windows CNG (`bcrypt.dll`) **SHA-256** integrity seal.
   - **v2.3.0:** the report has two tabs (**Audit Report**, **Event Log**). The Event Log tab embeds the last `[Logs] ReportDays` daily event logs as escaped JSON (`BuildEventLogDaysScript`) and filters them in plain JS (`LOG_TAB_JS`): day navigation, From / To time range, level / type / text, hourly timeline, CSV export (ADR-013).
   - **Daily event log (v2.3.0):** `LogEvent` / `LogEventAt` append `YYYY-MM-DD HH:MM:SS | LEVEL | TYPE | message` to `C:\tmp\WheaSentinel_Events_YYYYMMDD.log`; `PurgeOldEventLogs` applies `[Logs] RetentionDays`. At start-up `CheckSystemEvents(true, true)` logs WHEA / Level 1 events newer than the persisted cut-offs (`ultimo_recordid_whea.txt`, `ultimo_recordid_crit.txt`) with their original time. `historico_erros.log` is legacy and no longer written.
   - Dispatches asynchronous (`CreateThread`) HTTP/HTTPS JSON webhooks (`winhttp.dll`) and UDP Syslog messages (`ws2_32.dll`) for WHEA ID 17, critical events, and thermal breaches.
6. **Bilingual Setup & Uninstaller (`WheaSentinel_Setup_v2.4.0.exe`, see ADR-010):**
   - Installs to `C:\Program Files\WheaSentinel`, registers the `WheaSentinel_AutoStart` logon task (`/RL HIGHEST`), creates native `IShellLinkW` shortcuts (Start Menu folder + Public Desktop, launching the task) and the `HKLM\...\Uninstall\WheaSentinel` entry; copies itself to `uninstall.exe` for `/uninstall [/quiet]`. Flags: `/pt`, `/en`, `/es`, `/fr`, `/de`, `/zh`, `/ja`, `/ru`, `/quiet`.
   - Auto-detects Windows UI language (`GetUserDefaultUILanguage()`) with `/pt /en /es /fr /de /zh /ja /ru` CLI flags (ADR-015) and `\uXXXX` Unicode escapes to avoid codepage *mojibake*.
7. **24h Day Charts & Throttling Markers (v2.1.0, see ADR-011):**
   - One bucket per minute (average + peak) per series, appended to `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` and reloaded at startup; charts drawn with GDI under each item (`DrawDayChart`), toggled by `[Display] ShowDayCharts`, hidden in OSD mode.
   - Click any chart to open the expanded window (`ShowChartDetail`, see ADR-012): hover read-out, mouse-wheel zoom, drag-to-pan, previous days from the history CSV.
   - Intel throttling / PROCHOT from current bits 0 and 2 of `IA32_THERM_STATUS` / `IA32_PACKAGE_THERM_STATUS` (`g_cpuThrottling`); not available on AMD.
   - NVIDIA GPU thermal slowdown (unreleased, ADR-016): `ReadGpuThrottle()` reads NVML throttle reasons (masks `0x08 | 0x20 | 0x40`) into `g_gpuThrottling`, history bit `HIST_EV_GPU_THROTTLE = 0x08`.
8. **Compliance Evidence Bundle (v2.4.0, see ADR-014):**
   - `ExportComplianceBundle()` (panel **Compliance** button menu or tray **Export Evidence Bundle (ZIP)**) writes `C:\tmp\WheaSentinel_Evidence_<HOST>_YYYYMMDD_HHMMSS.zip` + `.zip.sha256`: `compliance_report.html` (from `BuildComplianceHtml()`), `bundle.json` (schema `wheasentinel.evidence-bundle/1`), `telemetry_slice.csv`, `history/*.csv`, `event_logs/WheaSentinel_Events_*.log`, `event_log.xml` (`CollectFilteredEventLog()`: WHEA-Logger, Kernel-Power 41, BugCheck 1001, Level 1), `whea_ignore.txt`, `SHA256SUMS.txt`.
   - Window from `[Compliance] BundleHours` (1–168, default 24, in the Settings modal). The ZIP is built in memory in stored mode (`BuildStoredZip()`, CRC-32, UTF-8 names, no ZIP64) to avoid zlib / COM dependencies.

---

## 3. Build & Release Workflow (PowerShell + MinGW-w64)
Always compile with `-finput-charset=UTF-8` so non-ASCII strings in `.cpp` files are interpreted as UTF-8 rather than the system ANSI codepage.

```powershell
Set-Location "C:\Projetos\WheaSentinel"

# 1. Stop running instance and compile WheaSentinel.exe
Stop-Process -Name "WheaSentinel" -Force -ErrorAction SilentlyContinue
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe `
    -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 `
    -static

# 2. Compile standalone UAC installer (requires PawnIOLib.dll temporarily in working dir)
Copy-Item "C:\Program Files\PawnIO\PawnIOLib.dll" -Destination ".\PawnIOLib.dll" -Force
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v2.4.0.exe `
    -luser32 -lshell32 -ladvapi32 -lole32 -luuid -static
Remove-Item "PawnIOLib.dll", "installer.res" -Force -ErrorAction SilentlyContinue
```

---

## 4. Key Files & Conventions for Future Agents
- `WheaSentinel.cpp`: Main application source code (single-file C++17 Win32 monitor + settings modal + telemetry + compliance + fleet alerting).
- `installer.cpp` & `installer.manifest`: Self-extracting elevated setup embedding `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin`, and `RyzenSMU.bin`.
- `README.md` / `README.pt-BR.md`: Bilingual overview, features, INI reference, build commands, and documentation links.
- `CHANGELOG.md`: Chronological release log.
- `ROADMAP.md` / `ROADMAP.pt-BR.md`: Completed milestones and future planned work.
- `LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md`, `docs/PRIVACY.md` / `docs/pt-BR/PRIVACIDADE.md` & `SECURITY.md`: third-party / compliance facing facts (requirements, data read / written / sent, vulnerability reporting).
- `docs/adr/` & `docs/pt-BR/adr/`: Architecture Decision Records (`ADR-001` through `ADR-015`) kept synchronized across English and Portuguese.
- **Documentation Rule:** Whenever adding features or changing behavior, update **both** English (`README.md`, `ROADMAP.md`, `docs/adr/`) and Portuguese (`README.pt-BR.md`, `ROADMAP.pt-BR.md`, `docs/pt-BR/adr/`) docs along with `CHANGELOG.md` and `AI_HANDOFF.md`.
- **Tooling Rule:** Never write Markdown through PowerShell double-quoted strings (the backtick escapes corrupted `AI_HANDOFF.md` and ADR-007 before v2.0.2). Read the current file before overwriting, and change code first (build + test on Windows), docs second.

## 5. Open Items
- Windows smoke test of v2.3.0 (daily event log, start-up catch-up, Compliance **Event Log** tab; PR #7) and v2.4.0 (evidence bundle ZIP / `bundle.json` / `SHA256SUMS.txt`; PR #9). Neither has been run on Windows yet, and CI only runs on PRs targeting `main`, so PR #9 gets no CI until PR #7 is merged.
- Tag order: merge PR #7, retarget / merge PR #9, then tag `v2.4.0` (the release workflow checks the version in `WheaSentinel.cpp`, `installer.cpp` and `CHANGELOG.md`).
- **Licence: Apache-2.0** (`LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md`, `licenses/LGPL-2.1.txt`; SPDX header at the top of `WheaSentinel.cpp` / `installer.cpp`). `IntelMSR.bin` / `RyzenSMU.bin` provenance was verified 2026-12-19 (AMX part rebuilt from PawnIO.Modules `b232c3a`, byte-identical; see `THIRD_PARTY_NOTICES.md`). Redo that check when updating the `.bin` files. Keep `THIRD_PARTY_NOTICES.md` in sync when bundled binaries or dependencies change; CI adds these files to the portable ZIP.
- `docs/ARQUITETURA.md`, `docs/BACKLOG.md`, `docs/CHANGELOG.md` and their `*_english.md` twins described v1.x (Libre Hardware Monitor web server) and were removed (2026-12-22). Current design lives in `docs/adr/` and `docs/pt-BR/adr/`.
- `WheaSentinel.cpp` still has older lines with raw UTF-8 accents in PT-BR strings (safe with `-finput-charset=UTF-8`, but not yet converted to `\uXXXX`).
- Third-party facing docs: `docs/PRIVACY.md` / `docs/pt-BR/PRIVACIDADE.md` (requirements, what is read / written / sent) and `SECURITY.md`. Update them whenever the network behaviour, written files or `[Fleet]` payload change.
