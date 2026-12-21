# WheaSentinel UI Prototype (v2.2)

Protótipo da interface nova do WheaSentinel: C++17, Dear ImGui (branch `docking`) + ImPlot, Win32 + DirectX 11.
Sensores e eventos WHEA são **reais** (`telemetry.cpp`). Temperaturas da CPU (Intel) exigem PawnIO e execução como administrador. Webhook, Syslog e gravação CSV ainda não são funcionais.

## Estrutura

| Arquivo | Responsabilidade |
|---|---|
| `src/main.cpp` | Janela Win32, ícone na bandeja (menu, balão), loop principal, ImGui init |
| `src/dx11_backend.*` | Device, swap chain e render target Direct3D 11 |
| `src/telemetry.*` | Leitura de sensores (10 min) e dos eventos WHEA do log do Windows |
| `src/i18n.hpp` | Textos PT-BR / EN-US com troca dinâmica |
| `src/osd_overlay.*` | Janela OSD flutuante, translúcida, sempre no topo (Win32 em camadas + GDI) |
| `src/ui_main.*` | Tema, fontes (Segoe UI / Consolas) e toda a interface |

## Compilar e gerar o instalador (Windows 10/11 x64)

Requisitos: CMake ≥ 3.21, Visual Studio 2019/2022 (MSVC) ou MinGW-w64, Git (para o `FetchContent`) e [NSIS](https://nsis.sourceforge.io) no `PATH` para o `cpack`.

```bat
cmake -B build
cmake --build build --config Release
cpack --config build/CPackConfig.cmake
```

Versões fixadas por padrão: Dear ImGui `v1.90.9-docking` e ImPlot `v0.16` (os branches mais novos mudaram a API). O executável fica em `build\Release\WheaSentinel.exe` (MSVC) e o instalador em `WheaSentinel-2.2.0-win64-setup.exe` (pasta `build`). Com gerador de config única (Ninja/MinGW), use `cpack --config build/CPackConfig.cmake` do mesmo jeito; o executável fica em `build\WheaSentinel.exe`.

Para builds reproduzíveis, fixe versões: `cmake -B build -DIMGUI_GIT_TAG=<sha> -DIMPLOT_GIT_TAG=<sha>`.

## Painel de status

Faixa de estado (Saudável / Atenção / Crítico), quatro cartões, matriz por núcleo (temperatura e throttling; exige PawnIO e administrador) e layout compacto para janela estreita. Só há leitura real: não há potência, clock, tensão nem WHEA por núcleo. Sensores e gráficos cobrem os últimos 10 minutos; os contadores WHEA cobrem 24 h do log do Windows.

## Interações

- Iniciar/Pausar, troca PT/EN, filtro global (sensores, núcleos, eventos, IDs).
- Clique em um sensor ou sparkline: gráfico ampliado dos últimos 10 minutos, com zoom, pan e crosshair.
- Tabela WHEA ordenável, com seleção e painel de decodificação (hash SHA-256 do XML do evento).
- Exportar a auditoria (lista, ou lista + decodificação, em CSV; "Exportar Evidências" grava a segunda) e o evento selecionado (TXT) para `C:\tmp`.
- Modo OSD (também pela bandeja); fechar a janela envia o app para a bandeja, e sair é pelo menu dela.
- `WheaSentinel.exe --simulado` abre com dados fictícios, marcados como DADOS SIMULADOS.

## Status

Compilado e executado no Windows 11 (MinGW-w64 UCRT64 + Ninja) em um Dell OptiPlex 5000 (i7-12700, Radeon 550, UHD 770, NVMe ADATA). O instalador (`cpack`) ainda não foi gerado no Windows.

- CPU: temperatura e carga comparadas com o WheaSentinel 2.2.0 instalado. Só Intel.
- GPU: carga comparada com os contadores do Windows e temperatura com o app instalado (AMD). NVIDIA (NVML) não testada.
- NVMe: temperatura lida, sem comparação. O HD da máquina de teste não responde à consulta.
- RAM: comparada com o contador do Windows.
- WHEA: só eventos ID 17 existiam no log de teste; IDs 18/19/20/46/47 não testados com dados reais.
- Mudar o "Intervalo de amostragem" deixa o eixo do tempo dos gráficos errado.
