# Changelog

All notable changes to **WheaSentinel** are documented in this file.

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