# ADR-004: Telemetria NVMe Nativa via Storage IOCTL e Instalador Autoextraível em C++17

- **Status:** Aceito (Implementado nas versões v1.4.0 e v1.5.0)
- **Contexto:** O superaquecimento de SSDs NVMe é uma causa recorrente de falhas PCIe WHEA ID 17, e distribuir vários binários soltos (.exe, .dll, .bin) dificulta a instalação em outras máquinas.
- **Decisão:**
  1. Consultar unidades físicas (\\.\PhysicalDrive0..5) via DeviceIoControl padrão do Windows com IOCTL_STORAGE_QUERY_PROPERTY (StorageDeviceTemperatureProperty), sem exigir drivers extras de armazenamento.
  2. Empacotar WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin e RyzenSMU.bin como recursos Win32 RCDATA dentro de um instalador único C++17 com manifesto UAC elevado (WheaSentinel_Setup_v1.5.0.exe), que instala o PawnIO automaticamente se ausente e registra a tarefa agendada de logon.
- **Consequências:** Visibilidade térmica completa do armazenamento NVMe e instalação em um único clique em qualquer PC Windows 10/11.
