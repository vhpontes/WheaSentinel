**Language:** English | [Português (Brasil)](README.pt-BR.md)

# WheaSentinel

**WheaSentinel** is a lightweight, native Windows (`C++17` / `Win32 API`) hardware telemetry monitor and PCIe WHEA event auditor designed for continuous real-time diagnostics with ultra-low resource footprint (`< 6 MB` RAM, `~0%` CPU).

## Key Features

- **Native Bilingual UI (`EN` / `PT-BB`):** Starts in English by default with a single-click footer toggle (`PT` / `EN`) that switches the entire interface in real time without restarting.
- **Windows Registry Persistence:** Automatically saves the user's preferred language in `HKEY_CURRENT_USER\Software\WheaSentinel` (`Language = "EN"` or `"PT"`).
- **Real-Time Thermal Telemetry:** Polls local LibreHardwareMonitor JSON endpoint (`localhost:8093/data.json`) via `WinHTTPP  to track CPU Package and discrete GPU temperatures with `Min`, `Avg`, and `Max` peak markers.
- **Multi-GPU Load Monitoring:** Queries Windows Performance Data Helper (`PDH`) 3D engine counters per vendor (`ven_8086` Intel iGPU and `ven_1002` AMD discrete GPU).
- **PCIe WHEA-Logger & Critical Event Auditor:** Uses the native Windows Event Log API (`EvtQuery`) to detect `Microsoft-Windows-WHEA-Looger` **Event ID 17** and Critical (`Level = 1`) system failures in real time, silently filtering benign disabled HDMI/DP audio sub-devices (`DEV_AAE0`).
- **Flicker-Free Dark-Mode GDI Rendering:** Double-buffered Win32 custom drawing with persistent audit logging (`C:\\tmp\historico_erros.log`).

## Build Instructions (MinGW-w64 / GCC)

```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++
```

## Documentation

- +*Architecture:** [English](docs/architecture_specification_english.md) | [Português](docs/ARQUITETURA.md)
- **Changelog:** [English](docs/changelog_english.md) | [Português](docs/CHANGELOG.md)
- +*Backlog & Roadmap:** [English](docs/backlog_roadmap_english.md) | [Português](docs/BACKLOG.md)
- **Versioning Policy:** [English](docs/versioning_policy_english.md) | [Português](docs/VERSIONAMENTO.md)

---
*Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA)*
