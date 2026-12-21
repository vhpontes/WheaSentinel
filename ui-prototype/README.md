# WheaSentinel UI Prototype (v2.2)

Protótipo **apenas visual** do WheaSentinel: C++17, Dear ImGui (branch `docking`) + ImPlot, Win32 + DirectX 11.
Toda a telemetria e os eventos WHEA são **simulados** (`telemetry_mock.cpp`); nenhuma leitura real de sensores, WMI, NVML, ADL, Event Log ou rede.

## Estrutura

| Arquivo | Responsabilidade |
|---|---|
| `src/main.cpp` | Janela Win32, ícone na bandeja (menu, balão), loop principal, ImGui init |
| `src/dx11_backend.*` | Device, swap chain e render target Direct3D 11 |
| `src/telemetry_mock.*` | Estado, configurações e dados simulados (sensores 24h, eventos WHEA) |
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

Versões fixadas por padrão: Dear ImGui `v1.90.9-docking` e ImPlot `v0.16` (os branches mais novos mudaram a API). O executável fica em `build\Release\WheaSentinel.exe` (MSVC) e o instalador em `WheaSentinel-2.2.0-win64-setup.exe` (pasta `build`). Com gerador de config única (Ninja/MinGW), use `cpack --config build/CPackConfig.cmake` do mesmo jeito; o executável fica em `build\WheaSentinel.exe`.

Para builds reproduzíveis, fixe versões: `cmake -B build -DIMGUI_GIT_TAG=<sha> -DIMPLOT_GIT_TAG=<sha>`.

## Painel de status (inspirado em painel NOC) - apenas UI, dados mock

- **Faixa de status global** no topo: Saudável / Atenção / Crítico (ícone + texto + cor) com contadores de erros WHEA corrigidos (ID 17/19) e fatais (ID 18) nas últimas 24h. O botão "Simular" força cada estado para demonstração.
- **Cartões KPI com sparkline**: erros corrigidos 24h (barras por hora), temperatura máxima, potência CPU+GPU e tempo desde o último erro (linha do tempo de 24h com uma marca por evento).
- **Matriz de status por núcleo**: linhas Temp / Clock / Tensão / WHEA / Throttle, colunas C0-C7. Cada célula tem ícone cuja forma muda com o estado (círculo+visto = OK, triângulo = Atenção, quadrado+X = Falha, círculo vazado = N/D), além da cor; passe o mouse (ou toque) para ver o valor.
- **Event Log** com selo de severidade, horário relativo ("há 12 min", data/hora no tooltip) e **ação sugerida** por item (também no painel de decodificação).
- **Rodapé** com "Atualizado HH:MM:SS · próxima em N s".
- **Layout compacto** automático abaixo de 1100 px de largura (janela mínima 360x520): coluna única rolável, KPIs 2x2, matriz só com ícones, eventos em cartões, sensores recolhidos.
- Rótulos curtos nas duas línguas do protótipo (PT/EN) para caber em idiomas mais longos; todos os textos novos estão em `i18n.hpp`.

## Interações simuladas

- Iniciar/Pausar, troca de idioma (menu com 8 idiomas), filtro global (sensores, núcleos, eventos, IDs).
- Clique em um sensor ou sparkline: modal de 24h com zoom (scroll), pan, crosshair e picos marcados.
- Tabela WHEA ordenável com seleção e painel de decodificação (hash SHA-256 simulado).
- Exportar Evidências (simulação com progresso), Configurações (alertas e limiares), Modo OSD (também pela bandeja).
- Fechar a janela envia o app para a bandeja (configurável); sair pelo menu da bandeja.

## Status

Compila e gera o instalador via cross-compile MinGW-w64 + NSIS (validado no contêiner de build). **Ainda não foi executado no Windows**: a pasta `dist/` traz o `.exe` e o instalador gerados lá para você testar.

## Idiomas (8)
- Idiomas: PT-BR, EN, ES, FR, DE, ZH (chinês simplificado), JA, RU. Primeira execução segue o idioma do Windows; o seletor fica no cabeçalho.
- Para adicionar um texto, inclua uma linha em `WS_I18N_LIST` (`i18n.hpp`) com as 8 colunas; coluna faltando não compila.
- Fontes: cada idioma tem seu próprio conjunto de fontes ImGui, com só os glifos das suas strings (atlas pequeno). Latim e cirílico usam Segoe UI / Consolas; ZH mescla Microsoft YaHei (`msyh.ttc`) e JA mescla Yu Gothic (`YuGothR.ttc`, ou Meiryo). Sem essas fontes o texto CJK aparece como `?`.
- OSD (janela GDI): usa Microsoft YaHei UI em ZH e Yu Gothic UI em JA, recriando as fontes ao trocar de idioma.
- Verificado: compila com MinGW; teste nativo confirmou que todo caractere das 150 strings existe nas fontes de cada idioma (com fontes substitutas do Linux). Ainda não rodou no Windows: confira glifos CJK, o combo de idioma e o OSD.
- Traduções são rascunho de máquina; revisão por falantes nativos recomendada.
