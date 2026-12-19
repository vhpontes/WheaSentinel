# Technical Architecture & Specification — WheaSentinel
> **Obsolete (v1.x).** This document describes the old Libre Hardware Monitor based version and no longer matches the current program. See [README.md](../README.md), [CHANGELOG.md](../CHANGELOG.md) and the [ADRs](adr/README.md).

## 1. Architecture Overview

`WheaSentinel` is built as an **event-driven pure Win32 application**, eliminating intermediate interpretation layers or managed runtime frameworks. The entire collection, processing, and rendering pipeline executes within a single native process protected by a global single-instance Mutex (`Global\WheaSentinelCppMutex`).

```text
+-------------------------------------------------------------------------+
|                         WheaSentinel.exe (Win32)                        |
|                                                                         |
|  +------------------+   +-------------------+   +--------------------+  |
|  | WinHTTP Client   |   | Kernel & PDH API  |   | Windows Event Log  |  |
|  | localhost:8093   |   | GetSystemTimes    |   | EvtQuery (System)  |  |
|  | /data.json       |   | GPU Engine (*3D)  |   | WHEA 17 & Level 1  |  |
|  +--------+---------+   +---------+---------+   +---------+----------+  |
|           |                       |                       |             |
|           v                       v                       v             |
|  +-------------------------------------------------------------------+  |
|  |                  Update Loop (WM_TIMER: 2000 ms)                  |  |
|  |  * Continuous statistical tracking (Min / Avg / Max)              |  |
|  |  * PCIe noise filtering (DEV_AAE0) & .log file persistence        |  |
|  +---------------------------------+---------------------------------+  |
|                                    |                                    |
|                                    v                                    |
|  +-------------------------------------------------------------------+  |
|  |           Double-Buffered GDI Rendering (PaintWindow)             |  |
|  |  * Graphical thermometers (30 °C – 100 °C) with peak marker       |  |
|  |  * Flicker-free drawing (BitBlt from memory-compatible HDC)       |  |
|  +-------------------------------------------------------------------+  |
+-------------------------------------------------------------------------+
```

---

## 2. Telemetry & Auditing Subsystems

### 2.1 Thermal Telemetry (`FetchLhmJson` & `ExtractTempBySensorId`)
* **Transport:** Lightweight synchronous HTTP request via `winhttp.lib` (`GET http://localhost:8093/data.json`) with `500 ms` timeouts to avoid blocking the UI thread if the Libre Hardware Monitor web server is offline (`LHM Web Off`).
* **Deterministic Parsing:** Because Libre Hardware Monitor serializes the `"Value"` property before `"SensorId"` inside each JSON leaf object, the parser locates the exact sensor identifier and isolates its enclosing `{ ... }` JSON block before extracting the numeric value, preventing collisions with adjacent nodes:
  * **CPU Package (`Intel Core i7-12700`):** `/intelcpu/0/temperature/14`
  * **AMD Radeon 550 Core:** `/gpu-amd/0/temperature/0`

### 2.2 CPU, Memory & Multi-GPU Load
* **CPU (`GetSystemTimes`):** Computes delta ticks between `Idle`, `Kernel`, and `User` times over the 2-second sampling window (`(diffTotal - diffIdle) * 100 / diffTotal`).
* **RAM (`GlobalMemoryStatusEx`):** Reads `ullTotalPhys` and `ullAvailPhys` in bytes and converts them to gigabytes (`1024³`).
* **GPUs (`pdh.lib`):** Queries `\GPU Engine(*engtype_3D)\Utilization Percentage` via `PdhGetFormattedCounterArrayW`, aggregating 3D engine utilization separately by PCI Vendor ID:
  * `ven_8086`: Intel UHD Graphics 770 (iGPU).
  * `ven_1002`: AMD Radeon 550 (dGPU).

### 2.3 Hardware Event Auditing (`CheckSystemEvents`)
Uses the native `wevtapi.lib` (`EvtQuery` with `EvtQueryReverseDirection`) directly against the Windows `System` channel:
* **WHEA-Logger (Event ID 17):** Monitors corrected PCI Express bus errors. Each event is evaluated against the last processed `RecordId` persisted in `C:\tmp\ultimo_recordid_whea.txt`.
  * **Configured Exception:** Events containing `VEN_1002&DEV_AAE0` (Radeon 550 HDMI/DisplayPort audio controller) advance the pointer silently without triggering an alarm.
  * **All Other Devices:** Increment the visual alert counter, switch the status card background to alert red (`#4A1818`), emit an audible warning (`Beep(1000, 300)`), and append an entry to `C:\tmp\historico_erros.log`.
* **Critical Events (`Level = 1`):** Captures severe kernel failures (`Kernel-Power` ID 41, `BugCheck`), triggering a visual alert, audible tone (`Beep(750, 450)`), and immediate log persistence.

---

## 3. Graphical Interface & Rendering

* **Window Style:** `WS_EX_TOPMOST | WS_EX_TOOLWINDOW` with fixed dimensions (`412 × 408 px`), ensuring persistent visibility over IDEs, terminals, and browsers without cluttering the primary taskbar.
* **Double Buffering (`PaintWindow`):** All UI elements are composited onto an off-screen `HBITMAP` (`CreateCompatibleDC`) and blitted in a single `BitBlt` call, completely eliminating flicker during 2-second refresh cycles.
* **Thermometer Scale:** Linear mapping between `30 °C` (`0%` bar width) and `100 °C` (`100%` bar width), featuring a `3 px` red vertical marker indicating the session peak (`maxVal`) recorded since startup or since the last click on **Reset Alerts**.
  * **Color Thresholds:** Green (`#66BB6A`) for `< 75 °C`, Orange (`#FFB74D`) between `75 °C` and `84 °C`, and Red (`#FF5252`) for `≥ 85 °C`.

---

## 4. Runtime File Persistence

| File Path | Purpose | Format / Behavior |
| :--- | :--- | :--- |
| `C:\tmp\historico_erros.log` | Permanent history of genuine alerts (WHEA ID 17 and Critical events). | UTF-8 plain text with ISO timestamp (`YYYY-MM-DD HH:MM:SS`) and `RecordId`. |
| `C:\tmp\ultimo_recordid_whea.txt` | Pointer for the last processed WHEA event. | Unsigned integer (`ULONGLONG`) updated on each polling cycle. |

---

## 5. Maintenance & Troubleshooting

| Panel Symptom | Probable Cause | Resolution |
| :--- | :--- | :--- |
| **`LHM Web Off`** at top-right | Libre Hardware Monitor is closed or its web server is disabled. | Open Libre Hardware Monitor and enable **Options -> Remote Web Server -> Run** on port `8093`. |
| **CPU or GPU thermometer shows `--`** | Sensor index shifted after a driver or BIOS update. | Open `http://localhost:8093/data.json`, verify the matching `SensorId`, and update `TickMonitor()`. |
| **`Open Log` button opens an empty file** | No critical failures or new WHEA errors have occurred since startup. | Expected behavior; the log file is populated automatically upon the first genuine event. |

---

**Author:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)  
**GitHub:** [@vhpontes](https://github.com/vhpontes)