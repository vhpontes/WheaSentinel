# WheaSentinel

**Universal Autonomous Hardware Telemetry, PCIe WHEA Resolver & System Tray Monitor for Windows (C++17 / Win32)**

WheaSentinel is a lightweight, zero-HTTP, native Win32 desktop monitor built in C++17. It automatically detects CPU architecture via `__cpuid` to read thermal sensors directly through the signed **PawnIO** kernel driverâ€”supporting both **Intel Core/Xeon** (`IntelMSR.bin` â€” `0x1A2` & `0x19C`) and **AMD Ryzen/EPYC** (`RyzenSMU.bin` â€” SMN `0x00059800`)â€”discovers system GPUs dynamically via **DXGI**, polls AMD Radeon temperatures natively via **AMD Display Library (`atiadlxx.dll`)**, resolves PCIe hardware names on **WHEA-Logger Event ID 17** alerts via the Windows Registry, and provides a dynamic green/red **System Tray** icon with native notifications.

## Key Features (v1.5.0)
- **Universal CPU Telemetry (Intel MSR + AMD Ryzen SMU):** Zero external HTTP/JSON servers required.
- **Automatic PCIe Device Resolver (WHEA ID 17):** Parses `VEN_XXXX&DEV_YYYY` from WHEA event XML and resolves the friendly hardware name from `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`.
- **Dynamic Exclusion List (`C:\tmp\whea_ignore.txt`):** Built-in filter for benign HDMI audio noise (`VEN_1002&DEV_AAE0`) plus user-configurable device IDs (one `VEN_XXXX&DEV_YYYY` per line).
- **Dynamic System Tray Integration:** Crisp 16x16 green/red status icon, real-time thermal tooltip, native Windows balloon alerts, and minimize-to-tray background monitoring.
- **Dynamic Multi-GPU Discovery (DXGI + PDH + ADL):** Automatically detects installed Intel, AMD, and NVIDIA adapters.
- **Standalone UAC Installer (`WheaSentinel_Setup_v1.5.0.exe`):** Single-file C++17 installer that deploys binaries to `C:\Program Files\WheaSentinel`, silently installs PawnIO if missing, and configures an elevated logon task.
- **Bilingual Interface (`EN` / `PT-BR`):** Instant UI toggle persisted in `HKCU\Software\WheaSentinel`.

## Installation
1. Download **`WheaSentinel_Setup_v1.5.0.exe`** from the [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) page and run it as Administrator.
2. Alternatively, extract `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin`, and `RyzenSMU.bin` into the same folder and launch `WheaSentinel.exe` with elevated privileges.

## Build from Source (MinGW-w64)
```powershell
# Main monitor
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++

# Standalone Setup executable (requires PawnIOLib.dll in working directory)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v1.5.0.exe -luser32 -lshell32 -ladvapi32 -static-libgcc -static-libstdc++
```

---
*Developed by Victor Hugo Manata Pontes â€” M-Labs (Powered by MANATA) in collaboration with Gemini.*

