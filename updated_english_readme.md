# WheaSentinel

**Universal Autonomous Hardware Telemetry, PCIe AER Compliance Auditor, Settings Modal & OSD Monitor for Windows (C++17 / Win32)**

[![Release](https://img.shields.io/github/v/release/vhpontes/WheaSentinel?color=4fc3f7&label=Release)](https://github.com/vhpontes/WheaSentinel/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20(x64)-0078d7)](#requirements--installation)
[![Compliance](https://img.shields.io/badge/Audit-SHA--256%20%2B%20SMBIOS-66bb6a)](#key-features-v201)

Read this documentation in **[Português do Brasil (README.pt-BR.md)](README.pt-BR.md)** | **[AI Agent Handoff Guide (AI_HANDOFF.md)](AI_HANDOFF.md)**.

---

## Overview
**WheaSentinel** is a lightweight, zero-HTTP, native Win32 hardware telemetry monitor, PCIe bus auditor, and compliance reporting tool engineered in C++17. It polls CPU (package and per-core/hybrid/CCD), GPU, and multi-drive NVMe S.M.A.R.T. sensors directly via signed kernel drivers and native Windows APIs while auditing Windows Event Logs in real time for **WHEA-Logger Event ID 17** (PCIe AER errors) and critical failures (`Kernel-Power` / `BugCheck`).

## Key Features (v2.0.1)
- **Native Win32 Settings Modal & `config.ini`:** View and modify thresholds, polling intervals, display/OSD options, alerts, CSV logging, and fleet alerting directly inside a native modal dialog (`Cfg` button or System Tray) with instant **Save & Apply** and `config.ini` persistence.
- **Per-Core & Hybrid CPU Thermal Telemetry (Intel MSR + AMD Ryzen SMU):** Auto-detects CPU vendor via `__cpuid`, maps physical cores via `GetLogicalProcessorInformationEx`, classifies Intel hybrid cores via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), polls per-core MSR `0x19C` and AMD Ryzen CCDs (`RyzenSMU.bin`) via signed **PawnIO**, and tracks the real-time **Hotspot Core**.
- **Full Discrete GPU Thermal Coverage (AMD ADL + NVIDIA NVML):** Enumerates adapters via **DXGI**, tracks 3D utilization via **PDH**, and reads native temperatures from **AMD Radeon** (`atiadlxx.dll`) and **NVIDIA GeForce/RTX** (`nvml.dll`).
- **Multi-Drive NVMe S.M.A.R.T. Storage Thermals:** Queries physical drives (`\\.\PhysicalDrive0..7`) using `GENERIC_READ` + `IOCTL_STORAGE_QUERY_PROPERTY` (`StorageDeviceTemperatureProperty`) with zero third-party storage drivers.
- **PCIe Device Resolver & AER Diagnostics (WHEA ID 17):** Resolves `VEN_XXXX&DEV_YYYY` names from `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodes PCIe AER error bitmasks, checks link width, and filters `VEN_1002&DEV_AAE0` plus `C:\tmp\whea_ignore.txt`.
- **SHA-256 Compliance Audit Reports (`Audit`):** Exports self-contained HTML compliance reports (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) with SMBIOS firmware details, OS build, UEFI Secure Boot status, thermal policy table, per-core breakdown, WHEA/AER history, and a Windows CNG (`bcrypt.dll`) **SHA-256** integrity seal.
- **Click-Through OSD, Continuous CSV Recorder & Fleet Alerting:** Toggle borderless click-through OSD mode (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), background CSV telemetry logging (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`), and asynchronous JSON Webhook (`winhttp.dll`) + UDP Syslog (`ws2_32.dll`) alert forwarding.
- **Bilingual UI & Bilingual Setup (`EN` / `PT-BR`):** Instant UI language toggle persisted in Registry and locale-aware setup (`WheaSentinel_Setup_v2.0.1.exe`) with Unicode-safe strings.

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
1. **Recommended (Standalone Bilingual Setup):** Download **`WheaSentinel_Setup_v2.0.1.exe`** from the [Latest Release](https://github.com/vhpontes/WheaSentinel/releases/latest) and run as Administrator.
2. **Portable Execution:** Extract `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin`, and `RyzenSMU.bin` into the same directory and run `WheaSentinel.exe` elevated.

## Build from Source (MinGW-w64)
```powershell
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static-libgcc -static-libstdc++
```

## Documentation & Architecture
- **[AI Agent Handoff Guide](AI_HANDOFF.md)**
- **[Roadmap (English)](ROADMAP.md)** | **[Roadmap (Português)](ROADMAP.pt-BR.md)**
- **[Changelog](CHANGELOG.md)**
- **[Architecture Decision Records (ADRs - EN)](docs/adr/README.md)** | **[Registros de Decisão Arquitetural (ADRs - PT-BR)](docs/pt-BR/adr/README.md)**

---
*Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.*