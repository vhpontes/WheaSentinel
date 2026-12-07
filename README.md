**Language:** English | [Português (Brasil)](README.pt-BR.md)

# WheaSentinel (C++ / Win32)

Native floating monitor (*Always on Top*) for Windows developed in **C++17 / Win32 API**, engineered for real-time thermal telemetry, processing/graphics load tracking, and immediate detection of PCIe bus errors (**WHEA-Logger ID 17**) and critical system events.

![Version](https://img.shields.io/badge/version-1.0.1-blue)
![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-lightgrey)
![Language](https://img.shields.io/badge/C%2B%2B-17%20Win32%20API-00599C)

---

## Key Features

* **Minimal Resource Footprint:** Single native binary (`< 6 MB` RAM, ~0% idle CPU), zero external runtime dependencies (`.NET`, PowerShell, or helper scripts), and no background console window.
* **Dual Real-Time Thermometers (30 °C – 100 °C Scale):**
  * **CPU Package (`Intel Core i7-12700`):** Dynamic progress bar with visual temperature alerts (`< 75 °C` green, `75–84 °C` orange, `≥ 85 °C` red), red vertical peak marker, and continuous **`Min | Avg | Max`** statistics.
  * **Dedicated GPU (`AMD Radeon 550`):** Independent thermal scale with continuous session peak and average tracking.
* **Multi-GPU & System Load Monitoring:**
  * Total **CPU** utilization (`GetSystemTimes`) and **RAM** usage (`GlobalMemoryStatusEx`).
  * Per-vendor 3D engine utilization via **PDH** counters (`ven_8086` for Intel UHD 770 and `ven_1002` for AMD Radeon 550).
* **Hardware & Event Log Auditing (Windows Event Log API):**
  * Asynchronous reading of the `System` channel via `EvtQuery` for **`Microsoft-Windows-WHEA-Logger` (ID 17)** events and critical failures (**Level 1** — `Kernel-Power`, `BugCheck`).
  * **Known-Noise Filter:** Silently discards corrected errors originating exclusively from the disabled HDMI/DP audio controller (`VEN_1002&DEV_AAE0`), while preserving visual alerts, audible beeps, and log persistence for any other PCIe device.
* **Persistent History & Quick Controls:**
  * Automatic logging to `C:\tmp\historico_erros.log` with ISO timestamps and `RecordId`.
  * **Open Log** button (opens the log file in Notepad) and **Reset Alerts** button (resets error counters, event read pointers, and `Min | Avg | Max` statistics).

---

## Prerequisites

* **Operating System:** Windows 10 / Windows 11 (x64).
* **Thermal Telemetry:** [Libre Hardware Monitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor) running with the **Remote Web Server** active on port **`8093`** (`http://localhost:8093/data.json`).
* **Compiler (for building from source):** MSYS2 UCRT64 (`g++` with C++17 support) or Visual Studio Build Tools (`cl.exe`).

---

## Building from Source

### Via MSYS2 UCRT64 (`g++`)
```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe `
    -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 `
    -static-libgcc -static-libstdc++
```

### Via Visual Studio (`cl.exe` — Developer PowerShell)
```powershell
cl /O2 /EHsc /utf-8 WheaSentinel.cpp /Fe:WheaSentinel.exe /link /SUBSYSTEM:WINDOWS
```

---

## Automatic Startup on Windows (No UAC Prompt)

The executable runs entirely in standard user space (`RunLevel Limited`), requiring no privilege elevation at logon:

```powershell
$action = New-ScheduledTaskAction -Execute "C:\Projetos\WheaSentinel\WheaSentinel.exe" -WorkingDirectory "C:\Projetos\WheaSentinel"
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited

Register-ScheduledTask -TaskName "AutoStart_Painel_Monitor" -Action $action -Trigger $trigger -Principal $principal -Force
```

---

## Project Structure

```text
WheaSentinel/
├── WheaSentinel.cpp         # Full source code (Win32 GUI, WinHTTP, PDH, and Event Log API)
├── WheaSentinel.exe         # Native compiled binary (x64)
├── docs/
│   ├── ARQUITETURA.md       # Technical specification, sensor map, and event pipeline
│   └── VERSIONAMENTO.md     # SemVer policy, Conventional Commits, and release workflow
├── BACKLOG.md               # Roadmap and planned features
├── CHANGELOG.md             # Detailed version history and milestones
├── .gitignore               # Ignores runtime temporary files (*.log, pointers, and objects)
└── README.md                # Main project documentation
```

---

## Additional Documentation

* [Technical Architecture & Specification (`docs/ARQUITETURA.md`)](docs/ARQUITETURA.md)
* [Versioning & Release Policy (`docs/VERSIONAMENTO.md`)](docs/VERSIONAMENTO.md)
* [Changelog (`CHANGELOG.md`)](CHANGELOG.md)
* [Backlog & Roadmap (`BACKLOG.md`)](BACKLOG.md)

---

## Credits & Authorship

* **Development & Architecture:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)
* **Repository & Profile:** [@vhpontes](https://github.com/vhpontes) | [LinkedIn](https://www.linkedin.com/in/vhpontes/)
* **Technical Assistance:** Developed in collaboration with Gemini.
