# WheaSentinel

**Monitor Universal Autônomo de Telemetria de Hardware, Resolvedor PCIe WHEA e Bandeja do Sistema para Windows (C++17 / Win32)**

O WheaSentinel é um painel nativo Win32 leve e autônomo desenvolvido em C++17. Ele detecta automaticamente a arquitetura da CPU via `__cpuid` para ler os sensores térmicos diretamente pelo driver de kernel assinado **PawnIO**—suportando tanto **Intel Core/Xeon** (`IntelMSR.bin` — `0x1A2` e `0x19C`) quanto **AMD Ryzen/EPYC** (`RyzenSMU.bin` — SMN `0x00059800`)—descobre dinamicamente as GPUs instaladas via **DXGI**, lê a temperatura da GPU AMD Radeon via **AMD Display Library (`atiadlxx.dll`)**, identifica o nome amigável do hardware em alertas **WHEA-Logger Event ID 17** pelo Registro do Windows e mantém um ícone dinâmico verde/vermelho na **Bandeja do Sistema (System Tray)**.

## Principais Recursos (v1.4.0)
- **Telemetria Universal de CPU (Intel MSR + AMD Ryzen SMU):** Sem dependência de servidores HTTP/JSON externos.
- **Resolvedor Automático de Dispositivos PCIe (WHEA ID 17):** Extrai `VEN_XXXX&DEV_YYYY` do XML do evento WHEA e consulta o nome amigável do dispositivo em `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`.
- **Lista Dinâmica de Exclusão (`C:\tmp\whea_ignore.txt`):** Filtro embutido para ruído benigno de áudio HDMI (`VEN_1002&DEV_AAE0`) e suporte a exclusões personalizadas (um `VEN_XXXX&DEV_YYYY` por linha).
- **Ícone Dinâmico no System Tray:** Ícone circular verde/vermelho em memória, tooltip térmico em tempo real, notificações nativas (Balloon Tips) e minimização para segundo plano.
- **Descoberta Dinâmica de Multi-GPU (DXGI + PDH + ADL):** Identifica automaticamente adaptadores Intel, AMD e NVIDIA instalados.
- **Instalador Autônomo UAC (`WheaSentinel_Setup_v1.4.0.exe`):** Executável único em C++17 que instala os binários em `C:\Program Files\WheaSentinel`, instala o driver PawnIO silenciosamente se ausente e configura a tarefa agendada elevada.
- **Interface Bilíngue (`PT-BR` / `EN`):** Alternância instantânea salva em `HKCU\Software\WheaSentinel`.

## Instalação
1. Baixe o **`WheaSentinel_Setup_v1.4.0.exe`** na página de [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) e execute como Administrador.
2. Alternativamente, extraia `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` na mesma pasta e execute o `WheaSentinel.exe` com privilégios elevados.

## Compilação a partir do Código-Fonte (MinGW-w64)
```powershell
# Monitor principal
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++

# Instalador autônomo Setup.exe (requer PawnIOLib.dll na pasta durante o build)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v1.4.0.exe -luser32 -lshell32 -ladvapi32 -static-libgcc -static-libstdc++
```

---
*Desenvolvido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) em colaboração com Gemini.*
