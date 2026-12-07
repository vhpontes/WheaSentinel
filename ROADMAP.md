# WheaSentinel — Product & Engineering Roadmap

## Completed Milestones
- [x] **v1.0.0 — Core Win32 & WHEA Sentinel:** Double-buffered GDI interface, PDH multi-GPU 3D utilization, and real-time WHEA-Logger Event ID 17 / Kernel-Power Event Log auditing.
- [x] **v1.1.0 — Bilingual UX & Thermal Analytics:** Instant EN / PT-BR localization persisted in Registry and Min/Avg/Max thermal tracking with peak markers.
- [x] **v1.2.0 — Autonomous Kernel & GPU Telemetry:** Eliminated external HTTP servers by adopting signed PawnIO kernel MSRs (IntelMSR.bin) and AMD Display Library (tiadlxx.dll).
- [x] **v1.3.0 — Universal Intel & AMD Ryzen Support:** Added __cpuid vendor detection, AMD SMU thermal polling (RyzenSMU.bin), and dynamic DXGI GPU discovery.
- [x] **v1.4.0 — PCIe Hardware Resolver & System Tray:** Automated Windows Registry PCIe device lookup for WHEA alerts, whea_ignore.txt filtering, dynamic System Tray icon, and standalone .exe installer.
- [x] **v1.5.0 — Full Ecosystem GPU & Report Suite:** Added NVIDIA 
vml.dll GPU thermals, HTML diagnostic reports, and 1-click PCIe device ignore.
- [x] **v1.6.0 & v1.7.0 — PCIe AER Diagnostics, Multi-NVMe & SHA-256 Compliance:** Added PCIe AER bitmask decoding, link width inspection, GENERIC_READ multi-drive NVMe telemetry, and SMBIOS + SHA-256 signed HTML Compliance Audit reports.
- [x] **v1.8.0 — Continuous CSV Telemetry, Click-Through OSD & Full INI Config:** Added background CSV telemetry logging, borderless click-through OSD overlay mode, and 14 customizable parameters in config.ini with live hot-reload.

## Future Explorations
- [ ] **v1.9.0 — Per-Core CPU Thermal & Frequency Distribution:** Optional drill-down tooltip or expanded view showing hottest physical/P-core/E-core index and boost clock telemetry.
- [ ] **v2.0.0 — Fleet Webhook / Syslog Alert Forwarding:** Optional opt-in JSON webhook or UDP Syslog forwarding for enterprise workstation fleets experiencing hardware WHEA faults.

---
*Maintained by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
