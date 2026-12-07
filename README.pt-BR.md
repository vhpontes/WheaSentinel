# WheaSentinel

**Monitor Universal AutÃ´nomo de Telemetria de Hardware, Resolvedor PCIe WHEA e Bandeja do Sistema para Windows (C++17 / Win32)**

O WheaSentinel Ã© um painel nativo Win32 leve e autÃ´nomo desenvolvido em C++17. Ele detecta automaticamente a arquitetura da CPU via `__cpuid` para ler os sensores tÃ©rmicos diretamente pelo driver de kernel assinado **PawnIO**â€”suportando tanto **Intel Core/Xeon** (`IntelMSR.bin` â€” `0x1A2` e `0x19C`) quanto **AMD Ryzen/EPYC** (`RyzenSMU.bin` â€” SMN `0x00059800`)â€”descobre dinamicamente as GPUs instaladas via **DXGI**, lÃª a temperatura da GPU AMD Radeon via **AMD Display Library (`atiadlxx.dll`)**, identifica o nome amigÃ¡vel do hardware em alertas **WHEA-Logger Event ID 17** pelo Registro do Windows e mantÃ©m um Ã­cone dinÃ¢mico verde/vermelho na **Bandeja do Sistema (System Tray)**.

## Principais Recursos (v1.5.0)
- **Telemetria Universal de CPU (Intel MSR + AMD Ryzen SMU):** Sem dependÃªncia de servidores HTTP/JSON externos.
- **Resolvedor AutomÃ¡tico de Dispositivos PCIe (WHEA ID 17):** Extrai `VEN_XXXX&DEV_YYYY` do XML do evento WHEA e consulta o nome amigÃ¡vel do dispositivo em `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`.
- **Lista DinÃ¢mica de ExclusÃ£o (`C:\tmp\whea_ignore.txt`):** Filtro embutido para ruÃ­do benigno de Ã¡udio HDMI (`VEN_1002&DEV_AAE0`) e suporte a exclusÃµes personalizadas (um `VEN_XXXX&DEV_YYYY` por linha).
- **Ãcone DinÃ¢mico no System Tray:** Ãcone circular verde/vermelho em memÃ³ria, tooltip tÃ©rmico em tempo real, notificaÃ§Ãµes nativas (Balloon Tips) e minimizaÃ§Ã£o para segundo plano.
- **Descoberta DinÃ¢mica de Multi-GPU (DXGI + PDH + ADL):** Identifica automaticamente adaptadores Intel, AMD e NVIDIA instalados.
- **Instalador AutÃ´nomo UAC (`WheaSentinel_Setup_v1.5.0.exe`):** ExecutÃ¡vel Ãºnico em C++17 que instala os binÃ¡rios em `C:\Program Files\WheaSentinel`, instala o driver PawnIO silenciosamente se ausente e configura a tarefa agendada elevada.
- **Interface BilÃ­ngue (`PT-BR` / `EN`):** AlternÃ¢ncia instantÃ¢nea salva em `HKCU\Software\WheaSentinel`.

## InstalaÃ§Ã£o
1. Baixe o **`WheaSentinel_Setup_v1.5.0.exe`** na pÃ¡gina de [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) e execute como Administrador.
2. Alternativamente, extraia `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` na mesma pasta e execute o `WheaSentinel.exe` com privilÃ©gios elevados.

## CompilaÃ§Ã£o a partir do CÃ³digo-Fonte (MinGW-w64)
```powershell
# Monitor principal
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++

# Instalador autÃ´nomo Setup.exe (requer PawnIOLib.dll na pasta durante o build)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v1.5.0.exe -luser32 -lshell32 -ladvapi32 -static-libgcc -static-libstdc++
```

---
*Desenvolvido por Victor Hugo Manata Pontes â€” M-Labs (Powered by MANATA) em colaboraÃ§Ã£o com Gemini.*

