# WheaSentinel UI Prototype (v2.4.0)

Protótipo da interface nova do WheaSentinel: C++17, Dear ImGui (branch `docking`) + ImPlot, Win32 + DirectX 11.
Sensores e eventos WHEA são **reais** (`telemetry.cpp`). Temperaturas da CPU (Intel) exigem PawnIO e execução como administrador. Syslog ainda não é funcional.

## Estrutura

| Arquivo | Responsabilidade |
|---|---|
| `src/main.cpp` | Janela Win32, ícone na bandeja (menu, balão), loop principal, ImGui init |
| `src/dx11_backend.*` | Device, swap chain e render target Direct3D 11 |
| `src/telemetry.*`, `src/extras.cpp` | Leitura de sensores (24 h) e dos eventos WHEA do log do Windows |
| `src/i18n.hpp` | Textos em 8 idiomas (PT-BR, EN, ES, FR, DE, ZH, JA, RU) com troca dinâmica |
| `src/osd_overlay.*` | Janela OSD flutuante, translúcida, sempre no topo (Win32 em camadas + GDI) |
| `src/ui_main.*` | Tema, fontes (Segoe UI / Consolas) e toda a interface |

## Compilar e gerar o instalador (Windows 10/11 x64)

Requisitos: CMake ≥ 3.21, Visual Studio 2019/2022 (MSVC) ou MinGW-w64, Git (para o `FetchContent`) e [NSIS](https://nsis.sourceforge.io) no `PATH` para o `cpack`.

```bat
cmake -B build
cmake --build build --config Release
cpack --config build/CPackConfig.cmake
```

Versões fixadas por padrão: Dear ImGui `v1.90.9-docking` e ImPlot `v0.16` (os branches mais novos mudaram a API). O executável fica em `build\Release\WheaSentinel.exe` (MSVC) e o instalador em `WheaSentinel-2.4.0-win64-setup.exe` (pasta `build`). Com gerador de config única (Ninja/MinGW), use `cpack --config build/CPackConfig.cmake` do mesmo jeito; o executável fica em `build\WheaSentinel.exe`.

Para builds reproduzíveis, fixe versões: `cmake -B build -DIMGUI_GIT_TAG=<sha> -DIMPLOT_GIT_TAG=<sha>`.

## Painel de status

Faixa de estado (Saudável / Atenção / Crítico), quatro cartões, matriz por núcleo (temperatura, clock, VID e throttling; exige PawnIO e administrador) e layout compacto para janela estreita. Não há WHEA por núcleo.

Como no app clássico, o ID 17 de `VEN_1002&DEV_AAE0` e dos dispositivos em `C:\tmp\whea_ignore.txt` aparece na lista como informativo, mas não entra em contadores, estado nem alertas.

- Histórico de 24 h em intervalos de 30 s, gravado em `C:\tmp\WheaSentinel_UI_history.txt`; o tempo com o app fechado fica como lacuna.
- Potência do pacote pelo RAPL; clock e VID pelo MSR `0x198` (o VID é a tensão pedida, não medida no Vcore). Potência de GPU só em NVIDIA (NVML).
- Gravação CSV a cada 5 s em `C:\tmp`, webhook JSON (POST) para eventos WHEA novos e relatório HTML.
- Configurações em `whea_ui.ini`, ao lado do executável.

## Interações

- Iniciar/Pausar, troca de idioma (menu com 8 idiomas), filtro global (sensores, núcleos, eventos, IDs).
- Clique em um sensor ou sparkline: gráfico ampliado das últimas 24 h, com zoom, pan e crosshair.
- Tabela WHEA ordenável, com seleção e painel de decodificação (hash SHA-256 do XML do evento).
- Exportar a auditoria (lista, ou lista + decodificação, em CSV; "Exportar Evidências" grava o relatório HTML) e o evento selecionado (TXT) para `C:\tmp`.
- Modo OSD (também pela bandeja); fechar a janela envia o app para a bandeja, e sair é pelo menu dela.
- `WheaSentinel.exe --simulado` abre com dados fictícios, marcados como DADOS SIMULADOS.

## Status

Compilado e executado no Windows 11 (MinGW-w64 UCRT64 + Ninja) em um Dell OptiPlex 5000 (i7-12700, Radeon 550, UHD 770, NVMe ADATA). O instalador (`cpack`) ainda não foi gerado no Windows.

- CPU: temperatura e carga comparadas com o WheaSentinel 2.2.0 instalado. Só Intel.
- GPU: carga comparada com os contadores do Windows e temperatura com o app instalado (AMD). NVIDIA (NVML) não testada.
- NVMe: temperatura lida, sem comparação. O HD da máquina de teste não responde à consulta.
- RAM: comparada com o contador do Windows.
- WHEA: só eventos ID 17 existiam no log de teste; IDs 18/19/20/46/47 não testados com dados reais.

## Idiomas (8)
- Idiomas: PT-BR, EN, ES, FR, DE, ZH (chinês simplificado), JA, RU. Primeira execução segue o idioma do Windows; o seletor fica no cabeçalho.
- Para adicionar um texto, inclua uma linha em `WS_I18N_LIST` (`i18n.hpp`) com as 8 colunas; coluna faltando não compila.
- Fontes: cada idioma tem seu próprio conjunto de fontes ImGui, com só os glifos das suas strings (atlas pequeno). Latim e cirílico usam Segoe UI / Consolas; ZH mescla Microsoft YaHei (`msyh.ttc`) e JA mescla Yu Gothic (`YuGothR.ttc`, ou Meiryo). Sem essas fontes o texto CJK aparece como `?`.
- OSD (janela GDI): usa Microsoft YaHei UI em ZH e Yu Gothic UI em JA, recriando as fontes ao trocar de idioma.
- Traduções são rascunho de máquina; revisão por falantes nativos recomendada. Glifos CJK, combo de idioma e OSD ainda não foram conferidos no Windows em todos os idiomas.
