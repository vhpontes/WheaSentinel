# ADR-006: Click-Through OSD Overlay, Continuous CSV Logging, and Hot-Reloadable INI Config

- **Status:** Accepted (Implemented in v1.8.0)
- **Context:** Users running full-screen benchmarks or gaming workloads need an unobtrusive on-screen telemetry overlay that does not intercept mouse clicks, alongside optional CSV time-series logging and customizable alert thresholds without recompiling.
- **Decision:**
  1. Implement dynamic window style switching (WS_EX_LAYERED | WS_EX_TRANSPARENT with SetLayeredWindowAttributes) for a borderless click-through OSD mode.
  2. Add an opt-in CSV telemetry writer (C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv) governed by EnableCsvLog and CsvIntervalSec.
  3. Centralize 14 runtime preferences across [Thresholds], [Display], [Alerts], and [Telemetry] in config.ini with live hot-reload from the System Tray.
- **Consequences:** Full user customization of visual, acoustic, and logging behavior with zero runtime overhead when optional features are disabled.
