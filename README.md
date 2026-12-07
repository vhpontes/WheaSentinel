# WheaSentinel

**Universal Autonomous Hardware Telemetry & PCIe WHEA Event Sentinel for Windows (C++17 / Win32)**

WheaSentinel is a lightweight, zero-HTTP, native Win32 desktop monitor built in C++17. It automatically detects CPU architecture via `__cpuid` to read thermal sensors directly through the signed **PawnIO** kernel driver—supporting both **Intel Core/Xeon** (`IntelMSR.bin` — `0x1A2` & `0x19C`) and **AMD Ryzen/EPYC** (`RyzenSMU.bin` — SMN `0x00059800`)—discovers system GPUs dynamically via **DXGI**, polls AMD Radeon temperatures natively via **AMD Display Library (`atiadlxx.dll`)**, and audits Windows System Event Logs in real time for **WHEA-Logger Event ID 17** and critical failures.

## Key Features (v1.3.0)
- **Universal CPU Telemetry (Intel MSR + AMD Ryzen SMU):** Zero external HTTP/JSON servers required.
- **Dynamic Multi-GPU Discovery (DXGI + PDH + ADL):** Automatically detects installed Intel, AMD, and NVIDIA adapters.
- **Real-Time Dual Thermometers:** Live thermal bars with Min / Average / Max tracking and visual peak markers.
- **WHEA PCIe Event Sentinel:** Filters benign HDMI audio noise (`VEN_1002&DEV_AAE0`) while alerting immediately on genuine PCIe bus errors.
- **Bilingual Interface (`EN` / `PT-BR`):** Instant UI toggle persisted in `HKCU\Software\WheaSentinel`.

## Build
```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++
```

---
*Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.*
