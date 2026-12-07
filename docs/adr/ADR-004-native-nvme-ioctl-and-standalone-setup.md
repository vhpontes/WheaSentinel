# ADR-004: Driverless NVMe Storage IOCTL Telemetry and Self-Extracting C++17 Setup

- **Status:** Accepted (Implemented in v1.4.0 & v1.5.0)
- **Context:** NVMe thermal throttling is a frequent trigger of PCIe WHEA ID 17 errors, and distributing multiple loose binary files (.exe, .dll, .bin) creates friction for end users.
- **Decision:**
  1. Query physical storage drives (\\.\PhysicalDrive0..5) using standard Windows DeviceIoControl with IOCTL_STORAGE_QUERY_PROPERTY (StorageDeviceTemperatureProperty), requiring zero third-party storage drivers.
  2. Package WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin, and RyzenSMU.bin as Win32 RCDATA resources inside a UAC-elevated C++17 installer (WheaSentinel_Setup_v1.5.0.exe) that automatically installs PawnIO if missing and registers a HIGHEST privilege logon task.
- **Consequences:** Complete storage thermal visibility and single-click deployment on clean Windows 10/11 installations.
