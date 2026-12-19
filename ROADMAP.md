# WheaSentinel — Product & Engineering Roadmap

## Completed Milestones
- [x] **v1.0.0 — Core Win32 & WHEA Sentinel:** Double-buffered GDI interface, PDH multi-GPU 3D utilization, and real-time `WHEA-Logger Event ID 17` / `Kernel-Power` auditing.
- [x] **v1.1.0 — Bilingual UX & Thermal Analytics:** Instant `EN` / `PT-BR` localization persisted in Registry and Min/Avg/Max thermal tracking with peak markers.
- [x] **v1.2.0 — Autonomous Kernel & GPU Telemetry:** Replaced external HTTP servers with signed PawnIO kernel MSRs (`IntelMSR.bin`) and AMD Display Library (`atiadlxx.dll`).
- [x] **v1.3.0 — Universal Intel & AMD Ryzen Support:** Added `__cpuid` vendor detection, AMD SMU thermal polling (`RyzenSMU.bin`), and dynamic DXGI GPU discovery.
- [x] **v1.4.0 — PCIe Hardware Resolver & System Tray:** Automated Windows Registry PCIe device lookup for WHEA alerts, `whea_ignore.txt` filtering, dynamic System Tray icon, and standalone `.exe` installer.
- [x] **v1.5.0 — Full Ecosystem GPU & Report Suite:** Added NVIDIA `nvml.dll` GPU thermals, HTML diagnostic reports, and 1-click PCIe device ignore.
- [x] **v1.6.0 & v1.7.0 — PCIe AER Diagnostics, Multi-NVMe & SHA-256 Compliance:** Added PCIe AER bitmask decoding, link width inspection, `GENERIC_READ` multi-drive NVMe telemetry, and SMBIOS + SHA-256 signed HTML Compliance Audit reports.
- [x] **v1.8.0 — Continuous CSV Telemetry, Click-Through OSD & Full INI Config:** Added background CSV telemetry logging, borderless click-through OSD overlay mode, and hot-reloadable `config.ini` settings.
- [x] **v1.9.0 — Per-Core CPU Thermal & Hybrid Topology:** Added physical core topology mapping, Intel P-Core/E-Core classification (`CPUID 0x1A`), per-core MSR/CCD hotspot tracking, and bilingual Unicode-safe setup.
- [x] **v2.0.0 & v2.0.1 — Fleet Telemetry & Native Settings Modal:** Added asynchronous JSON Webhook (`winhttp.dll`) and UDP Syslog (`ws2_32.dll`) alert forwarding plus a native Win32 Settings modal dialog with live **Save & Apply**.
- [x] **v2.0.2 — Settings Modal Delivered:** Shipped the native Win32 Settings modal (`SettingsWndProc`) missing from the v2.0.1 source, with validation, keyboard navigation, live **Save & Apply**, a complete installer (Start Menu / Desktop shortcuts, Programs and Features entry, `/uninstall`), and bilingual documentation fixes.

## Future Explorations
- [x] **v2.1.0 — 24h Day Charts & Thermal Throttling Markers:** A 0h–24h chart under each monitored item (per-minute average and peak, alert threshold, WHEA / critical / PROCHOT markers) backed by a daily history CSV that survives restarts.
- [x] **v2.2.0 — Expanded Chart Window:** Click-to-expand view of any 24h chart with hover read-out, mouse-wheel zoom, drag-to-pan and navigation to previous days.
- [x] **v2.2.1 — Self-Contained Release Build:** Static link of the MinGW runtime (`libwinpthread-1.dll` launch error fixed) and a CI check that rejects binaries importing MinGW runtime DLLs.
- [x] **v2.3.0 — Daily Event Log & Compliance Log Tab:** One event log file per day with retention, catch-up of WHEA / Level 1 events raised while the app was closed, and an **Event Log** tab in the Compliance report with day navigation, time-range, level, type and text filters, hourly timeline and CSV export.
- [x] **v2.4.0 — Compliance Evidence Bundle Export:** One-click ZIP with the sealed HTML report, a `bundle.json` summary, the CSV telemetry slice, minute history and daily event logs for the last *N* hours, the filtered System event log (WHEA, Kernel-Power 41, BugCheck, critical) and a `SHA256SUMS.txt` manifest.

## Planned / Under Evaluation
- [ ] **v2.5.0 — Throttling beyond Intel PROCHOT (proposed):** Intel thermal throttling / PROCHOT is already detected since v2.1.0 (bits 0 and 2 of `IA32_THERM_STATUS` / `IA32_PACKAGE_THERM_STATUS`, the `HIST_EV_THROTTLE` chart marker and `THROTTLE` log entries). The open question is **AMD Ryzen**, which has no equivalent public register and shows no marker today. Scope: investigate whether the existing `RyzenSMU.bin` module or another signed PawnIO module can report a throttle state reliably; ship it only if it can be validated on real AMD hardware, otherwise keep the current "not available on AMD" behaviour documented.

## Pending Validation on Windows
Items that cannot be confirmed from source alone and need a real Windows PC:
- [ ] Export an Evidence Bundle (v2.4.0) on a real machine: open the ZIP in Explorer, check `SHA256SUMS.txt` and the `.zip.sha256` sidecar against `Get-FileHash`, and confirm `event_log.xml` content.
- [ ] Multi-language UI (ADR-015): switch through all 8 languages on Windows; check CJK / Cyrillic glyphs, button truncation, the Settings modal, the chart window, tray menu and OSD; run the setup with each `/xx` flag and check the Start Menu shortcut.
- [ ] Confirm the installed v2.4.0 build starts on a clean PC (no MinGW DLL imports) and that the PawnIO driver is installed by the setup.
- [ ] Compare the full `IntelMSR.bin` / `RyzenSMU.bin` files with the official PawnIO release hashes (only the AMX part was verified from source).
- [ ] Throttling marker / `| PROCHOT` title on an Intel machine under a forced thermal load; behaviour on AMD Ryzen.
- [ ] Enable **Private vulnerability reporting** in the GitHub repository settings so that `SECURITY.md` points to a working channel.

---
*Maintained by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*