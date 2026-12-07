# AI Handoff Guide — WheaSentinel (v2.0.1)

## Project Overview
**WheaSentinel** (hpontes/WheaSentinel) is a native C++17 / Win32 hardware telemetry monitor, PCIe WHEA-Logger Event ID 17 and AER auditor, continuous CSV recorder, borderless click-through OSD overlay, and SHA-256 signed HTML Compliance report generator for Windows 10/11 (x64).

## Core Architecture & Source Files
- WheaSentinel.cpp: Main application (2.0.1) with universal CPU telemetry via **PawnIO** (IntelMSR.bin per-core P-Core/E-Core + RyzenSMU.bin SMU/CCDs), DXGI + PDH + ADL (tiadlxx.dll) / NVML (
vml.dll) GPU monitoring, GENERIC_READ NVMe S.M.A.R.T. temperature IOCTL (\\.\PhysicalDrive0..7), PCIe registry device & AER bitmask decoder, CSV telemetry writer, click-through OSD mode (WS_EX_LAYERED | WS_EX_TRANSPARENT), [Fleet] JSON Webhook (winhttp.dll) + UDP Syslog (ws2_32.dll), SHA-256 HTML Compliance report (crypt.dll), and native Win32 Settings modal (SettingsWndProc).
- installer.cpp & installer.manifest: Bilingual (PT-BR / EN) elevated installer (WheaSentinel_AutoStart) with GetUserDefaultUILanguage() detection, /pt and /en flags, and \uXXXX Unicode escapes.

## Bilingual Documentation Map
- **English (EN):** README.md, ROADMAP.md, CHANGELOG.md, docs/adr/README.md, and docs/adr/ADR-001 through ADR-008.
- **Portuguese (PT-BR):** README.pt-BR.md, ROADMAP.pt-BR.md, docs/pt-BR/adr/README.md, and docs/pt-BR/adr/ADR-001 through ADR-008.

## Build & Release Commands (MinGW-w64)
`powershell
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static-libgcc -static-libstdc++
`",
    ",
    
1. Preserve language parity between EN and PT-BR files when adding features, roadmap items, or ADRs.
2. Avoid raw non-ASCII characters in C++ string literals that may suffer codepage mojibake; use \uXXXX escapes in wide strings and pass -finput-charset=UTF-8 to g++.
3. Credit Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) when appropriate in project documentation and reports.
