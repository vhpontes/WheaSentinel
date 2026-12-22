# Architecture Decision Records (ADRs)

This directory documents the core architectural decisions behind **WheaSentinel**.

| ADR | Title | Status |
| :--- | :--- | :--- |
| [ADR-001](ADR-001-autonomous-kernel-telemetry.md) | Autonomous Kernel & GPU Telemetry without External HTTP Servers | Accepted |
| [ADR-002](ADR-002-universal-cpu-and-gpu-discovery.md) | Universal CPU Architecture Detection (`__cpuid`) and Dynamic Multi-GPU Telemetry | Accepted |
| [ADR-003](ADR-003-whea-pcie-registry-resolution-and-tray.md) | Automated PCIe Hardware Resolution via Registry and System Tray UX | Accepted |
| [ADR-004](ADR-004-native-nvme-ioctl-and-standalone-setup.md) | Driverless NVMe Storage IOCTL Telemetry and Self-Extracting C++17 Setup | Accepted |
| [ADR-005](ADR-005-pcie-aer-diagnostics-and-sha256-compliance.md) | PCIe AER Decoding and SHA-256 Signed Hardware Compliance Reports | Accepted |
| [ADR-006](ADR-006-clickthrough-osd-csv-and-ini-configuration.md) | Click-Through OSD Overlay, Continuous CSV Logging, and Hot-Reloadable INI Config | Accepted |
| [ADR-007](ADR-007-per-core-hybrid-telemetry-and-bilingual-setup.md) | Per-Core Hybrid CPU Thermal Telemetry and Unicode-Safe Bilingual Setup | Accepted |
| [ADR-008](ADR-008-fleet-webhook-and-syslog-forwarding.md) | Asynchronous Fleet Alert Forwarding via JSON Webhook and UDP Syslog | Accepted |
| [ADR-009](ADR-009-native-win32-settings-modal.md) | Native Win32 Settings Modal with Write-Then-Reload Persistence | Accepted |
| [ADR-010](ADR-010-installer-shortcuts-and-uninstaller.md) | Native Installer Shortcuts, Programs and Features Registration, and Self-Copy Uninstaller | Accepted |
| [ADR-011](ADR-011-24h-day-charts-and-minute-history.md) | 24h Day Charts with Per-Minute History and Throttling Markers | Accepted |
| [ADR-012](ADR-012-expanded-chart-window.md) | Expanded Chart Window with Hover Read-Out, Zoom and Previous Days | Accepted |
| [ADR-013](ADR-013-daily-event-log-and-compliance-log-tab.md) | Daily Event Log Files with Retention and an "Event Log" Tab in the Compliance Report | Accepted |
| [ADR-014](ADR-014-compliance-evidence-bundle.md) | Compliance Evidence Bundle as a Self-Hashed Stored ZIP | Accepted |
| [ADR-015](ADR-015-multilanguage-ui-and-installer.md) | Multi-Language UI and Installer (PT-BR, EN, ES, FR, DE, ZH, JA, RU) | Accepted |
| [ADR-016](ADR-016-nvidia-gpu-throttling-detection-via-nvml.md) | NVIDIA GPU Thermal Throttling Detection via NVML | Proposed |
| [ADR-017](ADR-017-imgui-ui-prototype-with-real-telemetry.md) | Dear ImGui UI Prototype Reading Real Telemetry (`ui-prototype/`) | Accepted |
