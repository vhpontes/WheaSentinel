# WheaSentinel

**Monitor Universal Autônomo de Telemetria de Hardware e Eventos PCIe WHEA para Windows (C++17 / Win32)**

O WheaSentinel é um painel nativo Win32 leve e autônomo desenvolvido em C++17. Ele detecta automaticamente a arquitetura da CPU via `__cpuid` para ler os sensores térmicos diretamente pelo driver de kernel assinado **PawnIO**—suportando tanto **Intel Core/Xeon** (`IntelMSR.bin` — `0x1A2` e `0x19C`) quanto **AMD Ryzen/EPYC** (`RyzenSMU.bin` — SMN `0x00059800`)—descobre dinamicamente as GPUs instaladas via **DXGI**, lê a temperatura da GPU AMD Radeon via **AMD Display Library (`atiadlxx.dll`)** e audita o Log de Eventos do Windows em tempo real para falhas **WHEA-Logger Event ID 17** e eventos críticos.

## Principais Recursos (v1.3.0)
- **Telemetria Universal de CPU (Intel MSR + AMD Ryzen SMU):** Sem dependência de servidores HTTP/JSON externos.
- **Descoberta Dinâmica de Multi-GPU (DXGI + PDH + ADL):** Identifica automaticamente adaptadores Intel, AMD e NVIDIA instalados.
- **Termômetros Duplos em Tempo Real:** Barras térmicas com cálculo contínuo de Mínima, Média e Máxima e marcador visual de pico.
- **Sentinela WHEA PCIe:** Filtra ruídos benignos conhecidos (`VEN_1002&DEV_AAE0`) e alerta imediatamente em caso de erros reais no barramento PCIe.
- **Interface Bilíngue (`PT-BR` / `EN`):** Alternância instantânea salva em `HKCU\Software\WheaSentinel`.

## Compilação
```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++
```

---
*Desenvolvido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) em colaboração com Gemini.*
