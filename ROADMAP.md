# WheaSentinel — Product & Engineering Roadmap

## Completed Milestones
- [x] **v1.0.0 — Core Win32 & WHEA Sentinel:** Double-buffered GDI interface, PDH multi-GPU 3D utilization, and real-time WHEA-Logger Event ID 17 / Kernel-Power Event Log auditing.
- [x] **v1.1.0 — Bilingual UX & Thermal Analytics:** Instant EN / PT-BR localization persisted in Registry and Min/Avg/Max thermal tracking with peak markers.
- [x] **v1.2.0 — Autonomous Kernel & GPU Telemetry:** Eliminated external HTTP servers by adopting signed PawnIO kernel MSRs (IntelMSR.bin) and AMD Display Library (tiadlxx.dll).
- [x] **v1.3.0 — Universal Intel & AMD Ryzen Support:** Added __cpuid vendor detection, AMD SMU thermal polling (RyzenSMU.bin), and dynamic DXGI GPU discovery.
- [x] **v1.4.0 — PCIe Hardware Resolver & System Tray:** Automated Windows Registry PCIe device lookup for WHEA alerts, whea_ignore.txt filtering, dynamic System Tray icon, and standalone .exe installer.
- [x] **v1.5.0 — Full Ecosystem Telemetry & Diagnostic Suite:** Added NVIDIA 
vml.dll GPU thermals, native NVMe S.M.A.R.T. temperature monitoring via Storage IOCTL, one-click HTML diagnostic reports, and 1-click PCIe ignore.

## Planned & Future Enhancements
- [ ] **v1.6.0 — PCIe AER Register & Link Speed/Width Diagnostics:** Decode PCIe Advanced Error Reporting (AER) severity masks and detect link degradation (e.g., PCIe x16 dropping to x4/x1 or Gen4 dropping to Gen1) when WHEA ID 17 fires.
- [ ] **v1.7.0 — Multi-Drive NVMe & Configurable Alert Thresholds:** Support per-drive NVMe temperature breakdown in tooltips/UI and a lightweight settings dialog (or config.ini) to customize CPU/GPU/NVMe thermal alarm thresholds and polling intervals.
- [ ] **v1.8.0 — CSV Telemetry Recorder & Stress-Test Overlay:** Optional background CSV logging of temperature/load curves for long-term stability benchmarking and optional click-through OSD mode.

---
*Maintained by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
