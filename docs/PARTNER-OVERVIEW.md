# WheaSentinel — Partner Overview (v2.4.0)

> Português: [docs/pt-BR/RESUMO-PARCEIROS.md](pt-BR/RESUMO-PARCEIROS.md)

**WheaSentinel** is a local Windows 10/11 (x64) diagnostic tool that watches for hardware instability (WHEA errors, crashes, thermal problems) and can package the evidence into a verifiable file. It is a single-maintainer open-source project by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA). This page is a summary; the source (`WheaSentinel.cpp`, `installer.cpp`) and the linked documents are the reference.

## What it monitors
- **Hardware errors and crashes:** WHEA-Logger Event ID 17 (with the PCIe device resolved from the registry and AER error decoding), Kernel-Power 41, BugCheck 1001 and Level 1 (Critical) events from the Windows System log. Events raised while the app was closed are recovered at the next start.
- **Telemetry:** CPU package and per-core temperatures (Intel and AMD Ryzen, through the signed PawnIO driver), CPU / RAM / GPU load, GPU temperature (AMD ADL, NVIDIA NVML) and NVMe temperature. Intel thermal throttling / PROCHOT is detected; AMD has no equivalent.
- **History:** per-minute 24h charts, an optional telemetry CSV and a daily event log with configurable retention (default 30 days).

## Compliance evidence bundle (v2.4.0)
One click (Compliance button or System Tray → **Export Evidence Bundle (ZIP)**) writes `WheaSentinel_Evidence_<HOST>_<date>_<time>.zip` for the last *N* hours (default 24, range 1–168). It contains the SHA-256-sealed HTML compliance report, `bundle.json` (schema `wheasentinel.evidence-bundle/1`, status `COMPLIANT` or `ATTENTION_REQUIRED`, system identity, thresholds, event counts), the telemetry slice, per-minute history, daily event logs, the filtered System event log (`event_log.xml`), the PCIe ignore list and a `SHA256SUMS.txt` manifest. The ZIP's own SHA-256 is shown, logged and saved to a `.zip.sha256` sidecar. This is integrity evidence (tamper detection of the files); it is not a cryptographic signature and not a certification.

## What is collected and what is sent
- **Everything runs locally.** No account, cloud service, analytics, crash upload or automatic update check. Files are written to `C:\tmp` and the install folder.
- **Nothing leaves the machine unless you enable it.** The optional JSON webhook and UDP syslog (`[Fleet]`) are **off by default** and fire only on alerts; the destination is yours. The payload has source, version, computer name, timestamp, event type, severity, hardware ID, summary and four temperatures. UDP syslog is not encrypted; use `https://` for webhooks outside a trusted network.
- The **installer** may download the PawnIO setup from the public `namazso/PawnIO.Setup` GitHub release if the driver is missing.
- Bundles and logs can contain the computer name, hardware identifiers and Windows event text: review them before sharing. Files are not encrypted.
- Details: [docs/PRIVACY.md](PRIVACY.md).

## Licence and third-party notices
- **Apache License 2.0** ([LICENSE](../LICENSE), [NOTICE](../NOTICE)).
- Third parties ([THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)): `PawnIOLib.dll` and the `IntelMSR.bin` / `RyzenSMU.bin` modules (namazso, LGPL-2.1-or-later, unmodified, shipped as separate files); the PawnIO kernel driver (GPL-2.0-or-later, **not** redistributed; installed by its own setup); AMD ADL / NVIDIA NVML (loaded from the installed GPU driver, not redistributed); statically linked MinGW-w64 / GCC runtime (GCC Runtime Library Exception).
- The icon and images are AI-generated. The AMX parts of the `.bin` modules were rebuilt from upstream sources and match byte for byte; the signature headers could not be compared with the official release hash.

## Security
Report vulnerabilities privately through GitHub: **Security → Report a vulnerability** on the repository ([SECURITY.md](../SECURITY.md)). Do not open public issues with exploit details. The app runs elevated and uses the third-party PawnIO driver; issues in PawnIO belong to its own project. Every release publishes `SHA256SUMS.txt`.

## Limits worth knowing
Windows only; requires Administrator; CPU temperatures need PawnIO (without it the app reports `Sensors: Partial`); hardware coverage is limited to what the maintainer has tested (see the README); no warranty (Apache-2.0).

Security-review answers (provenance, repository controls, limitations): [PARTNER-DUE-DILIGENCE.md](PARTNER-DUE-DILIGENCE.md).

Project: https://github.com/vhpontes/WheaSentinel
