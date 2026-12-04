# MonitorHardware (C++ / Win32)

Monitor flutuante nativo (*Always on Top*) para Windows desenvolvido em **C++17 / Win32 API**, projetado para telemetria térmica em tempo real, acampanhamento de carga de processamento/video e detecção imediata de falhas de barramento PCIe (**WHEA-Logger ID 17**) e eventos críticos do sistema.

---

## Principais Recursos

* **Pegada Mínima de Recursos:** Binário nativo único (`< 6 MB` de RAM, 0% de CPU em repouso), sem dependências externas de runtime.
* **Termômetros Duplos (Escala 30 °C – 100 °C):**
  * **CPU Package (Intel Core i7-12700):** Barra dinamica com alerta visual de temperatura, marcador de pico e estatísticas `CMín | Méd | Máx`.
  * **GPU (AMD Radeon 550):** Escala térmica independente com rastreamento contínuo de pico e média.
* **Monitoramento de Carga Multi-GPU & Sistema:** CPU (`GetSystemTimes`), RAM (`GlobalMemoryStatusEx`) e uso 3D por fabricante via PDH (`ven_8086` para Intel UHD 770 e `ven_1002` para Radeon 550).
* **Auditoria de Hardware & Event Log:** Leitura nativa via `EvtQuery` no canal `System` para eventos WHEA ID 17 e falhas críticas (Level 1), com filtro silencioso para `VEN_1002&DEV_AAE0` e gravação em `C:\tmp\historico_erros.log`.

---

## Compilação (MSYS2 UCRT64)

```powershell
g++ -O2 -std=c++17 -mwindows -municode MonitorHardware.cpp -o MonitorHardware.exe -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 -static-libgcc -static-libstdc++
```

---

## Créditos e Autoria

* **Desenvolvimento e Arquitetura:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)
* **Repositório e Perfil:** [@vhpontes](https://github.com/vhpontes) | [LinkedIn](https://www.linkedin.com/in/vhpontes/)
* **Assistência Técnica:** Desenvolvido em colaboração com Gemini.
