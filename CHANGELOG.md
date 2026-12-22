# Changelog

All notable changes to **WheaSentinel** are documented in this file.

## [Unreleased]
### Added
- **`ui-prototype/` reads the real machine:** CPU / GPU / NVMe / RAM sensors with 24 h history, package power, clock and VID (Intel, PawnIO + administrator), WHEA events from the Windows System log with the same ignored-device filter as the app, HTML report, CSV recording and webhook. Simulated data only with `--simulado`. Its version badge now follows the app version (2.4.0). Run on Windows 11 (Intel + AMD); not part of the release build.
- **`ui-prototype/` Settings and charts (see ADR-017):** a configurable **export folder** (Browse, Open folder, Default, writable check; used by the HTML report, CSV exports, event TXT and telemetry CSV, the 24 h history stays in `C:\tmp`), **Restore defaults**, and the chosen language is remembered across restarts (`whea_ui.ini`). Settings and the expanded chart close with `Esc`, a click outside, or an **X** button. The expanded chart now uses an hours axis with spaced peak labels, and power / clock / VID charts no longer inherit the Y range of the previous sensor.
- **`ui-prototype/`:** visual-only UI prototype (C++17, Dear ImGui + ImPlot, Win32 + DirectX 11, simulated data) now lives in the repository, with the same 8 languages as the app (ES / FR / DE / ZH / JA / RU, per-language font sets, language combo, OSD font per language). It is a separate CMake project and not part of the release build; see `ui-prototype/README.md`. Not yet run on Windows.
- **Multi-language UI and installer:** Spanish (`ES`), French (`FR`), German (`DE`), Simplified Chinese (`ZH`), Japanese (`JA`) and Russian (`RU`) join `PT` and `EN` in the panel, the 24h chart window, the Settings modal, the tray menu and balloons, and the setup / uninstaller (`/es /fr /de /zh /ja /ru` flags). First run follows the Windows UI language. See ADR-015 (EN / PT-BR).
- The panel's language button now shows the current language code and opens a menu with every language in its own name; the choice is saved in `HKCU\Software\WheaSentinel\Language`.
- **Short README translations** (install, flags, troubleshooting) in Spanish, French, German, Simplified Chinese, Japanese and Russian under `docs/i18n/`, linked from `README.md` and `README.pt-BR.md`. The full documentation stays in EN / PT-BR.

- **`UI language screenshots` workflow** (manual, Windows runner): builds the app and the installer, opens the panel, the Settings modal and the setup prompt in each of the 8 languages and publishes the PNGs to the `ui-screenshots-output` branch. It caught and fixed clipped labels (FR / DE / RU buttons, Settings retention label and Save button) and a single `&` swallowed as an accelerator in the EN / DE group titles.
- **NVIDIA GPU thermal throttling detection:** the discrete NVIDIA GPU's current clock throttle reasons are read through NVML (`nvmlDeviceGetCurrentClocksEventReasons`, or `nvmlDeviceGetCurrentClocksThrottleReasons` on older drivers). HW slowdown (`0x08`), SW thermal slowdown (`0x20`) and HW thermal slowdown (`0x40`) raise a new orange marker (history `Events` bit `8`), a hover line *GPU thermal throttling* in the expanded chart and `THROTTLE` entries (WARN start / INFO end with duration) in the daily event log. Power brake, power caps and idle are not counted. AMD GPUs (ADL) are not covered. See ADR-016.
- Intel CPU PROCHOT detection (v2.1.0) is unchanged. AMD Ryzen CPU throttling is still not detected: no validated public register (see ADR-016).

### Changed
- UI fonts are created per language (Segoe UI; Microsoft YaHei UI for ZH, Yu Gothic UI for JA) and swapped at runtime when the language changes.
- Not translated on purpose: the HTML compliance report, CSV headers, daily event log lines and fleet payloads stay in English (audit / parsing artifacts). Translations are machine-drafted pending native-speaker review; not yet run on Windows.

## [v2.4.0] - 2026-12-14
### Added
- **Compliance evidence bundle (ZIP / JSON):** **Export Evidence Bundle (ZIP)** (menu of the panel's **Compliance** button, and System Tray) writes `C:\tmp\WheaSentinel_Evidence_<HOST>_YYYYMMDD_HHMMSS.zip` with the sealed HTML compliance report, `bundle.json` (schema `wheasentinel.evidence-bundle/1`: host, window, `COMPLIANT` / `ATTENTION_REQUIRED` status, system identity, thresholds, event counts and list, per-file size and SHA-256), the CSV telemetry slice, the per-minute history and the daily event log of each day in the window, the filtered Windows System event log (`event_log.xml`: WHEA-Logger, Kernel-Power 41, BugCheck 1001, Level 1), the PCIe ignore list, and a `SHA256SUMS.txt` manifest.
- The ZIP SHA-256 is shown when the export ends, recorded in the daily event log (`REPORT`) and saved to a `.zip.sha256` sidecar; Explorer opens with the bundle selected.
- **`[Compliance] BundleHours`** (default 24, 1–168) sets the window; it is also in the Settings modal (Telemetry group).

### Changed
- The panel's **Compliance** button now opens a small menu: **Export Compliance Report (HTML)** or **Export Evidence Bundle (ZIP)**. The HTML report is built by the shared `BuildComplianceHtml()`.
- Version strings bumped to `2.4.0`. See ADR-014 (EN / PT-BR).

## [v2.3.0] - 2026-12-14
### Added
- **Daily event log:** one append-only file per day, `C:\tmp\WheaSentinel_Events_YYYYMMDD.log`, line format `YYYY-MM-DD HH:MM:SS | LEVEL | TYPE | message`. Records app start / close / Windows shutdown, WHEA ID 17 (ignored devices as INFO), Windows Level 1 events with provider and Event ID, thermal threshold crossings and recoveries (duration, peaks), Intel PROCHOT start / end, Clear, ignore device, Settings / config changes, fleet test and Compliance export (with its SHA-256). See ADR-013.
- **Events raised while the app was closed** (e.g. `Kernel-Power 41` after a crash) are written at the next start with their original time. The Level 1 cut-off is now persisted in `C:\tmp\ultimo_recordid_crit.txt`.
- **`[Logs] RetentionDays`** (default `30`, `0` = keep forever), also in the Settings modal: whole days older than the limit are deleted at start-up, at midnight and after saving the Settings. **`[Logs] ReportDays`** (default `14`, 1–90) sets how many days go into the Compliance report.
- **Compliance report "Event Log" tab:** the report now has **Audit Report** and **Event Log** tabs. The new tab navigates between days (◀ / ▶, list, arrow keys), filters by **From / To** time range (with 6-hour presets), level, type and text, shows per-day counters and an hourly timeline (click an hour to filter it), highlights WHEA rows and exports the filtered rows to CSV. The embedded logs are covered by the SHA-256 seal.

### Changed
- The **Log** button and the tray **Open Event Log** item open today's daily file. `C:\tmp\historico_erros.log` is no longer written (it is kept as is).
- Level 1 events are read up to 10 per poll instead of 1, so several critical events between two polls are all counted and logged.
- Settings modal: new **Daily event log retention** field in the Telemetry group (window 28 px taller).
- Version strings bumped to `2.3.0`.

## [v2.2.1] - 2026-12-09
### Fixed
- **`libwinpthread-1.dll` not found on launch:** the release `WheaSentinel.exe` built by CI since the v2.1.0 history writer was linked only with `-static-libgcc -static-libstdc++`, so the MSYS2 UCRT64 toolchain left a dynamic import of `libwinpthread-1.dll`, which is not shipped. On a clean PC the app failed to start right after installation. The app is now linked with `-static`, like the installer, and needs no MinGW runtime DLL.

### Build
- CI now inspects the imports of every built `.exe` (`objdump -p`) and fails the build if any of them still imports `libwinpthread-1.dll`, `libgcc_s_*.dll`, `libstdc++-6.dll`, `libssp-0.dll` or `libgomp-1.dll`.
- Build commands in the READMEs and handoff guides switched from `-static-libgcc -static-libstdc++` to `-static`.
- Version strings bumped to `2.2.1`.

## [v2.2.0] - 2026-12-07
### Added
- **Expanded chart window:** click any 24h chart on the panel (hand cursor) to open that series in a large, resizable window with value and time axes, the alert threshold, and the day's average and peak.
- **Hover read-out:** a crosshair shows the minute's time, average, peak, second series (RAM % / GPU 1) and any WHEA, critical or throttling event.
- **Zoom and pan:** mouse wheel zooms the time axis around the cursor (24h down to 30 minutes, with adaptive time labels), drag pans, double-click returns to the whole day, `Esc` closes.
- **Previous days:** `◀` / `▶` / **Today** buttons and the arrow keys load earlier days from `C:\tmp\WheaSentinel_History_YYYYMMDD.csv`.
- The window is owned by the panel but not modal, so telemetry keeps running; today's view refreshes on every poll.

### Changed
- Version strings bumped to `2.2.0`.

## [v2.1.0] - 2026-12-07
### Added
- **24h Day Charts under each monitored item:** CPU load % / RAM %, CPU temperature (package / hotspot), GPU load (GPU 0 / GPU 1), discrete GPU temperature, and one chart per NVMe drive, from 0h to 24h of the current day. One bucket per minute keeps the average (area) and the peak (line); the alert threshold is drawn as a dashed line, WHEA (red), critical (purple) and throttling (orange) events as vertical markers, plus a 3h grid, a *now* marker, and today's peak.
- **Daily history file:** completed minutes are appended to `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` (`_Avg` / `_Max` per series, `Events` bitmask) and reloaded at startup, so the day's chart survives restarts. NVMe columns follow `\\.\PhysicalDriveN`.
- **Intel thermal throttling / PROCHOT detection:** current bits 0 and 2 of `IA32_THERM_STATUS` (per core) and `IA32_PACKAGE_THERM_STATUS`; shown as `| PROCHOT` in the CPU thermometer title and as orange chart markers. Not available on AMD Ryzen.
- **`[Display] ShowDayCharts`** (default `1`) and a **24h charts under each item** checkbox in the Settings modal. Charts are hidden in OSD mode and the panel resizes to fit them.

### Fixed
- **NVMe temperature never read:** `IOCTL_STORAGE_QUERY_PROPERTY` used `PropertyId = 54` (`StorageDevicePhysicalTopologyProperty`) instead of `52` (`StorageDeviceTemperatureProperty`), so drives always showed *no S.M.A.R.T. sensor*.

### Changed
- Version strings (window title, Settings modal, Compliance report, Webhook / Syslog, WinHTTP user agent, installer and manifest) bumped to `2.1.0`.

## [v2.0.2] - 2026-12-07
### Fixed
- **Settings Modal now actually ships:** v2.0.1 announced the native Settings modal, but its source never reached `WheaSentinel.cpp` (the v2.0.1 commit left the file identical to v2.0.0). v2.0.2 implements `SettingsWndProc`: a dark-themed, owner-disabled modal covering every `[Thresholds]`, `[Display]`, `[Alerts]`, `[Telemetry]`, and `[Fleet]` key, with range clamping, Webhook URL / Syslog host validation, `Enter` / `Esc` / `Tab` keyboard navigation, live **Save & Apply**, and an **Open config.ini** shortcut.
- Added the `Cfg` / `Config` panel button and the **Settings (Modal)** / **Configurações (Modal)** tray entry; PT-BR modal strings use `\uXXXX` escapes.
- Bumped stale version strings (window title, Compliance report, Webhook JSON `version`, Syslog tag, WinHTTP user agent, installer prompts) to `2.0.2`.

### Installer
- **Fixed broken Start Menu shortcut and PawnIO auto-install:** both passed `$env:ProgramData` / `$env:TEMP` inside single quotes to PowerShell, so the paths were never expanded and the steps failed silently.
- **Native shortcuts via `IShellLinkW`:** `Start Menu\Programs\WheaSentinel\` (app + uninstall links) and a Public Desktop shortcut, resolved with `SHGetKnownFolderPath`; app shortcuts launch the elevated `WheaSentinel_AutoStart` task (no UAC prompt). The pre-v2.0.2 Start Menu link is cleaned up.
- **Programs and Features entry** (`HKLM\...\Uninstall\WheaSentinel`: name, version, publisher, icon, size, install location, uninstall strings).
- **Uninstaller:** the setup copies itself to `uninstall.exe`; `/uninstall [/quiet]` stops the app, deletes the task, shortcuts, files, and registry entries, keeping the PawnIO driver and `C:\tmp` data. Added `/quiet` for unattended install. Installer build now links `-lole32 -luuid`.

### Application Icon
- Added an original application icon (`WheaSentinel.ico`, 16–256 px: dark tile, blue shield, green pulse line) embedded via the new `WheaSentinel.rc` in `WheaSentinel.exe` (window, taskbar, Start Menu / Desktop shortcuts, Apps & features) and via `installer.rc` in the setup / `uninstall.exe`. The app build now runs `windres WheaSentinel.rc -O coff -o WheaSentinel.res` and links `WheaSentinel.res`.

### Documentation
- Restored the English `README.md` (it had been overwritten with the PT-BR text), documented the Settings Modal in both READMEs, added ADR-009 (EN / PT-BR), fixed the PT-BR ADR index (missing ADR-007) and the `0x` hex literals lost in ADR-007, and rewrote the corrupted `AI_HANDOFF.md`.

## [v2.0.1] - 2026-12-07
### Added
- **Native Win32 Settings Modal (`SettingsWndProc`):** Added an in-app dark-themed configuration modal (`Cfg` / `Config` button and System Tray menu) with **Save & Apply** live reload and `config.ini` synchronization.

## [v2.0.0] - 2026-12-07
### Added
- **Asynchronous Fleet Alerting (`[Fleet]`):** Added background HTTP/HTTPS JSON Webhook (`winhttp.dll`) and UDP Syslog (`ws2_32.dll`) dispatch for WHEA PCIe ID 17, critical system events, and thermal threshold breaches, plus a 1-click System Tray connectivity test.

## [v1.9.0] - 2026-12-07
### Added
- **Per-Core CPU Thermal Telemetry & Hybrid Topology:** Enumerates physical cores via `GetLogicalProcessorInformationEx`, classifies Intel hybrid cores via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), polls per-core MSR `0x19C` and AMD Ryzen CCDs (`0x00059954` / `0x00059958`), tracks the real-time **Hotspot Core**, and extends CSV and HTML Compliance reports.
- **Bilingual Unicode-Safe Installer:** Added automatic Windows UI language detection (`PT-BR` / `EN`), `/pt` and `/en` flags, and `\uXXXX` Unicode escapes in `installer.cpp`.

## [v1.8.0] - 2026-12-07
### Added
- **Continuous CSV Telemetry Recorder:** Logs CPU, GPU, NVMe, RAM, and WHEA metrics to `C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv` with configurable `CsvIntervalSec`.
- **Transparent Click-Through OSD Overlay:** Borderless layered window mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`) with adjustable `OsdOpacity`.
- **Expanded `config.ini`:** Added `[Display]`, `[Alerts]`, and `[Telemetry]` sections with hot-reload support.

## [v1.7.0] - 2026-12-07
### Added
- **PCIe AER & Link Diagnostics (v1.6.0 milestone):** Decodes PCIe Advanced Error Reporting bitmasks and checks link width in WHEA ID 17 events.
- **Multi-Drive NVMe S.M.A.R.T. Fix (`GENERIC_READ`):** Fixed `CreateFileW` permissions for `stornvme.sys` across `\\.\PhysicalDrive0..7`.
- **Hardware Compliance Report with SHA-256 Seal:** Added SMBIOS firmware details, OS build, UEFI Secure Boot status, thermal policy table, and Windows CNG (`bcrypt.dll`) SHA-256 signature.

## [v1.5.0] - 2026-12-07
### Added
- Native NVIDIA GPU thermal telemetry (`nvml.dll`), HTML diagnostic reports, and 1-click PCIe device ignore.

## [v1.4.0] - 2026-12-07
### Added
- WHEA ID 17 PCIe device name resolver via Registry (`HKLM\SYSTEM\CurrentControlSet\Enum\PCI`), `C:\tmp\whea_ignore.txt`, dynamic System Tray icon, and standalone C++17 Setup executable.

## [v1.3.0] - 2026-12-07
### Added
- Universal CPU architecture detection (`__cpuid`) for Intel MSR (`IntelMSR.bin`) and AMD Ryzen SMU (`RyzenSMU.bin`), plus DXGI multi-GPU discovery.

## [v1.2.0] - 2026-12-07
### Changed
- Removed external HTTP/JSON server dependency in favor of direct PawnIO kernel MSR reading and AMD Display Library (`atiadlxx.dll`).

## [v1.1.0] - 2026-12-04
### Added
- Bilingual UI toggle (`EN` / `PT-BR`) persisted in Registry and Min/Avg/Max thermal statistics with peak markers.

## [v1.0.0] - 2026-12-04
### Added
- Initial native C++17 / Win32 release with double-buffered GDI rendering, PDH multi-GPU 3D load tracking, and Windows Event Log auditing for `WHEA-Logger Event ID 17`.