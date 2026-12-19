# Privacy, Data Handling & Requirements

> Português: [docs/pt-BR/PRIVACIDADE.md](pt-BR/PRIVACIDADE.md)

This page is for people who must evaluate WheaSentinel before installing it (IT, security, procurement, partners). It describes what the program needs, what it reads, what it writes and what, if anything, leaves the machine. It matches the source of v2.4.0; the code in `WheaSentinel.cpp` and `installer.cpp` is the reference.

## 1. In short
- **Runs entirely locally.** There is no account, no cloud service, no analytics, no crash upload and no automatic update check.
- **Nothing is sent over the network unless you turn it on.** The two optional outputs (`[Fleet]` JSON webhook and UDP syslog) are **off by default** (`EnableWebhook=0`, `EnableSyslog=0`).
- The only other network access is in the **installer**: if the PawnIO driver is missing, it downloads the PawnIO setup from the public GitHub release of `namazso/PawnIO.Setup` (via `api.github.com`).
- Reports and logs are plain files in `C:\tmp`; nothing is uploaded or shared by the program.

## 2. Requirements
| Item | Requirement |
| :--- | :--- |
| OS | Windows 10 / 11, x64 |
| Privileges | Administrator (the executable and the installer request elevation; the installer registers the `WheaSentinel_AutoStart` scheduled task with highest privileges) |
| CPU temperatures | **PawnIO** signed kernel driver (installed by the setup if absent) plus `PawnIOLib.dll`, `IntelMSR.bin` and `RyzenSMU.bin` next to the executable. Without it the app still runs and reports `Sensors: Partial` |
| GPU temperatures | `atiadlxx.dll` (AMD) or `nvml.dll` (NVIDIA), both shipped with the GPU driver |
| Disk | `C:\Program Files\WheaSentinel` (installer) and `C:\tmp` (reports, logs, CSV) |
| Runtime libraries | None to install: the executables are statically linked (CI rejects builds that import MinGW runtime DLLs) |

Install, portable use and uninstall are described in the [README](../README.md#requirements--installation). Uninstalling keeps the PawnIO driver and the files in `C:\tmp`.

## 3. What it reads on the machine
- CPU, GPU and NVMe temperatures and load (PawnIO MSR / SMU access, DXGI, PDH, ADL, NVML, `IOCTL_STORAGE_QUERY_PROPERTY`).
- Windows System event log: **WHEA-Logger ID 17**, Kernel-Power 41, BugCheck 1001 and Level 1 (Critical) events.
- PCIe device identity from the registry (`VEN_XXXX&DEV_YYYY`, device name, link width) and system identity: computer name, motherboard vendor / product and BIOS version (`HKLM\HARDWARE\DESCRIPTION\System\BIOS`), CPU and GPU names.

It does not read documents, browsing data, credentials, screen contents, keystrokes or the network traffic of other programs.

## 4. What it writes (all local)
| File | Content |
| :--- | :--- |
| `<install dir>\config.ini` (fallback `C:\tmp\whea_config.ini`) | Settings (thresholds, display, alerts, logs, fleet, compliance) |
| `HKCU\Software\WheaSentinel` | UI language preference |
| `C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv` | Optional telemetry CSV (`EnableCsvLog`, default off) |
| `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` | Per-minute history behind the 24h charts |
| `C:\tmp\WheaSentinel_Events_YYYYMMDD.log` | Daily event log; deleted after `[Logs] RetentionDays` (default 30) |
| `C:\tmp\WheaSentinel_Compliance_*.html` | SHA-256-sealed compliance report, created only when you export it |
| `C:\tmp\WheaSentinel_Evidence_<HOST>_*.zip` (+ `.zip.sha256`) | Evidence bundle, created only when you export it: report, `bundle.json`, telemetry slice, history, event logs, `event_log.xml` (Windows events as rendered by `EvtRender`), ignore list, `SHA256SUMS.txt` |

Event messages and the bundle can contain the **computer name**, hardware identifiers and the text of Windows events. Review a bundle before sending it to someone else. Files are not encrypted; protect `C:\tmp` with normal NTFS permissions.

## 5. What can leave the machine (optional, off by default)
Enabled in **Settings → Fleet** (or `[Fleet]` in `config.ini`) and sent only when an alert fires (WHEA, critical event, threshold):

- **JSON webhook** (`POST`, WinHTTP): `source`, `version`, `host` (computer name), `timestamp`, `event_type`, `severity`, `hardware_id`, `summary`, `telemetry` (`cpu_pkg_c`, `cpu_hotspot_c`, `gpu_c`, `nvme_max_c`) and a `content` text. The URL may be `http://` or `https://`; use `https://` for anything outside a trusted network.
- **UDP syslog** to `SyslogHost:SyslogPort`: one line with the same fields. UDP syslog is **not encrypted or authenticated**.

The destination is entirely yours; WheaSentinel does not contact any other server for this.

## 6. Third-party components
- **PawnIO** (signed driver and library by namazso): used for CPU MSR / SMU access. Installed by the setup from its official GitHub release; `PawnIOLib.dll` is taken from the latest WheaSentinel release by CI.
- GPU vendor libraries already present on the system (AMD ADL, NVIDIA NVML) are loaded dynamically, not redistributed.

## 7. Licence and security
- WheaSentinel is licensed under the **Apache License 2.0** ([LICENSE](../LICENSE), [NOTICE](../NOTICE)). It grants copyright and patent rights, requires keeping the notices, and gives no warranty. Third-party components keep their own licences: see [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) (PawnIOLib and the `.bin` modules, signed modules from PawnIO whose compiled code was verified against the upstream sources, are LGPL-2.1-or-later; the PawnIO driver is GPL-2.0-or-later and is not redistributed). The icon and images are AI-generated.
- Vulnerability reporting: see [SECURITY.md](../SECURITY.md).
- Every release publishes `SHA256SUMS.txt`; see "Verifying a download" in the [README](../README.md#verifying-a-download).
