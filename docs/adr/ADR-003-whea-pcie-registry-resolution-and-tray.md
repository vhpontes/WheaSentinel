# ADR-003: Automated PCIe Hardware Resolution via Registry and System Tray UX

- **Status:** Accepted (Implemented in v1.4.0 & v1.5.0)
- **Context:** Raw WHEA-Logger Event ID 17 logs only expose cryptic hardware IDs (PCI\VEN_XXXX&DEV_YYYY), making it difficult for users to identify whether an alert originates from a GPU, NVMe SSD, or benign HDMI audio controller (VEN_1002&DEV_AAE0). Furthermore, keeping an always-on-top window visible at all times can obstruct full-screen workflows.
- **Decision:**
  1. Parse VEN_XXXX&DEV_YYYY from the rendered WHEA XML and query HKLM\SYSTEM\CurrentControlSet\Enum\PCI (FriendlyName / DeviceDesc) to display human-readable device names.
  2. Support persistent device filtering via C:\tmp\whea_ignore.txt with a 1-click ignore action in the tray menu.
  3. Implement Shell_NotifyIconW with programmatic 16x16 green/red status icons, live thermal tooltips, native balloon notifications, and minimize-to-tray behavior.
- **Consequences:** Immediate root-cause identification on PCIe bus errors and unobtrusive continuous monitoring.
