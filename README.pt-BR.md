**Idioma:** [English](README.md) | Português (Brasil)

# WheaSentinel

**WheaSentinel** é um monitor nativo de telemetria de hardware e auditor de eventos PCIe WHEA para Windows (`C++17` / `Win32 API`),projetado para diagnóstico contínuo em tempo real com baixíssimo consumo de recursos (`< 6 MB` de RAM, `~0%` de CPU).

## Principais Funcionalidades

- +*Interface Bilíngue Nativa (`EN` / `PT-BB`):** Inicia em Inglês por padrão com botão de alternância instantânea no rodapé (`PT` / `EN`) que traduz toda a interface em tempo real sem reiniciar o aplicativo.
- +*Persistência no Registro do Windows:** Salva automaticamente a preferíncia de idioma do usuário em `HKEY_CURRENT_USER\Software\WheaSentinel` (`Language = "EN"` ou `"PT") ).
- +*Telemetria Térmica em Tempo Real:** Consulta o endpoint JSON local do LibreHardwareMonitor (`localhost:8093/data.json`) via `WinHTTP` para acompanhar temperaturas de CPU e GPU dedicada com marcadores de `Mín`, `Méd` e `Máx`.
- **Monitoramento Multi-GPU:** Lê contadores nativos `PDH` de motores 3D por fabricante (`ven_8086` Intel iGPU e `ven_1002` GPU dedicada AMD).
- **Auditor de Eventos WHEA PCIe & Falhas Críticas:** Utiliza a API nativa Windows Event Log (`EvtQuery`) para detectar eventos `Microsoft-Windows-WHEA-Logger` **ID 17** e falhas críticas (`Level = 1`) em tempo real, filtrando silenciosamente subdispositivos de aáudio HDMI/DP desabilitados (`DEV_AAE0`).
- **Renderização GDI Dark-Mode sem Cintilação:** Desenho Win32 com *double buffering* e registro persistente de ocorrências (`C:\\tmp\historico_erros.log`).

## Compilação (MinGW-w64 / GCC)

```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -static-libgcc -static-libstdc++
```

## Documentação Técnica

- **Arquitetura:** [Português (Brasil)](docs/ARQUITETURA.md) | [English](docs/architecture_specification_english.md)
- **Histórico de Alterações:** [Português (Brasil)](docs/CHANGELOG.md) | [English](docs/changelog_english.md)
- **Backlog e Roadmap:** [Português (Brasil)](docs/BACKLOG.md) | [English](docs/backlog_roadmap_english.md)
- +*Política de Versionamento:** [Português (Brasil)](docs/VERSIONAMENTO.md) | [English](docs/versioning_policy_english.md)

---
*Desenvolvido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA)*
