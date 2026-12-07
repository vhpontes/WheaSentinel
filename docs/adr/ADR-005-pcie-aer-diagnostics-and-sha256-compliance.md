# ADR-005: PCIe AER Decoding and SHA-256 Signed Hardware Compliance Reports

- **Status:** Accepted (Implemented in v1.6.0 & v1.7.0)
- **Context:** Hardware stability audits and RMA workflows require verifiable proof of platform identity (motherboard, BIOS, OS build, UEFI Secure Boot), thermal policy adherence, and decoded PCIe Advanced Error Reporting (AER) fault causes rather than raw hex event dumps.
- **Decision:**
  1. Parse ErrorStatus / CorrectableErrorStatus hex masks from WHEA ID 17 XML events into human-readable PCIe AER fault descriptions (Receiver Error, Bad TLP, Bad DLLP, Replay Timer Timeout) and query PnP link width properties.
  2. Fix NVMe S.M.A.R.T. queries by opening \\.\PhysicalDriveN with GENERIC_READ so stornvme.sys forwards StorageDeviceTemperatureProperty IOCTLs.
  3. Collect SMBIOS firmware strings and UEFI Secure Boot status from Registry, render a Compliance Audit HTML report, and compute a native **SHA-256** digest via Windows CNG (crypt.dll) as an evidence integrity seal.
- **Consequences:** Generates tamper-evident audit artifacts suitable for hardware qualification, RMA claims, and compliance verification.
