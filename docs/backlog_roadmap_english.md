# Backlog & Roadmap — WheaSentinel
> **Obsolete (v1.x).** This document describes the old Libre Hardware Monitor based version and no longer matches the current program. See [README.md](../README.md), [CHANGELOG.md](../CHANGELOG.md) and the [ADRs](adr/README.md).

This document tracks planned enhancements, technical improvements, and upcoming features for future releases of **WheaSentinel**.

---

## Under Review / Next Release (`v1.1.0`)

### 1. External Configuration File (`config.ini`)
* **Goal:** Allow users to customize runtime settings without editing `.cpp` source code or recompiling the binary.
* **Planned Parameters:**
  * Libre Hardware Monitor web server host and port (default: `localhost:8093`).
  * Target `SensorId` paths for CPU and dedicated GPU (making adaptation effortless if sensor indices shift after a driver/BIOS update).
  * Thermal warning and critical thresholds (`WarnTemp = 75`, `CritTemp = 85`).
  * List of ignored PCIe hardware IDs for the WHEA filter (default: `VEN_1002&DEV_AAE0`).
  * Custom file path for `historico_erros.log`.

### 2. Automatic Sensor Discovery Fallback
* **Goal:** If a hardcoded `SensorId` (`/intelcpu/0/temperature/14` or `/gpu-amd/0/temperature/0`) is not found in `data.json`, automatically search for the node matching `"Text": "CPU Package"` and the primary temperature sensor under `/gpu-amd/`.
* **Benefit:** Full resilience against sensor index reordering across Libre Hardware Monitor releases.

### 3. System Tray Icon (`Shell_NotifyIcon`)
* **Goal:** Allow minimizing or hiding the floating window to the Windows notification area with double-click restore and a quick context menu (*Open Log*, *Reset Alerts*, *Exit*).

---

## Future Improvements (`v1.2.0+`)

### 4. Session Report Export (CSV / Thermal Summary)
* **Goal:** Add an option to export a statistical session summary (`Min`, `Avg`, `Max` temperatures and event counts) to CSV for thermal stability analysis after heavy workloads.

### 5. RAM & GPU Utilization Progress Bars
* **Goal:** Display compact graphical progress bars for RAM usage percentage and 3D engine utilization across Intel UHD 770 and AMD Radeon 550.

### 6. Configurable Thermal Alert (Toast Notification / Optional Beep)
* **Goal:** Trigger an audible alert or native Windows toast notification if CPU or GPU temperature remains above the critical threshold for more than `10 consecutive seconds`.

### 7. Persistent Window Coordinates
* **Goal:** Save window `(Left, Top)` coordinates when dragged across the screen and restore the exact position on subsequent Windows startups.

---

## Completed (`Done`)

* [x] Full port from PowerShell/WPF to native C++17 / Win32 API (`WheaSentinel.exe`).
* [x] Deterministic JSON block parser (`{ ... }`) for simultaneous CPU Package and Radeon 550 monitoring.
* [x] Dual graphical thermometers (30 °C – 100 °C) with red peak marker and `Min | Avg | Max` statistics.
* [x] Silent WHEA noise filter for `VEN_1002&DEV_AAE0` and automatic persistence to `C:\tmp\historico_erros.log`.
* [x] UAC-free Windows logon autostart configuration (`RunLevel Limited`).