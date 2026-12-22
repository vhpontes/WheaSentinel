# WheaSentinel

**Monitor Universal Autônomo de Telemetria de Hardware, Auditor de Compliance PCIe AER, Modal de Configurações e OSD para Windows (C++17 / Win32)**

[![Release](https://img.shields.io/github/v/release/vhpontes/WheaSentinel?color=4fc3f7&label=Vers%C3%A3o)](https://github.com/vhpontes/WheaSentinel/releases/latest)
[![Plataforma](https://img.shields.io/badge/Plataforma-Windows%2010%2F11%20(x64)-0078d7)](#requisitos-e-instalação)
[![Licença](https://img.shields.io/badge/Licen%C3%A7a-Apache%202.0-blue)](LICENSE)
[![Compliance](https://img.shields.io/badge/Auditoria-SHA--256%20%2B%20SMBIOS-66bb6a)](#principais-recursos-v240)

Read this documentation in **[English (README.md)](README.md)** | Resumos traduzidos: **[Español](docs/i18n/README.es.md)** · **[Français](docs/i18n/README.fr.md)** · **[Deutsch](docs/i18n/README.de.md)** · **[简体中文](docs/i18n/README.zh-CN.md)** · **[日本語](docs/i18n/README.ja.md)** · **[Русский](docs/i18n/README.ru.md)** | **[Guia de Continuidade para Agentes de IA (AI_HANDOFF.md)](AI_HANDOFF.md)**.

---

## Visão Geral
O **WheaSentinel** é um monitor nativo Win32 leve e autônomo desenvolvido em C++17 para telemetria térmica, diagnóstico de barramento PCIe e auditoria de conformidade de hardware em tempo real. Ele consulta sensores de CPU (pacote e por núcleo híbrido/CCD), GPU e SSDs NVMe diretamente via interfaces de kernel e APIs nativas do Windows, auditando simultaneamente o Log de Eventos para falhas **WHEA-Logger Event ID 17** (erros PCIe AER) e eventos críticos (`Kernel-Power` / `BugCheck`).

![WheaSentinel v2.1.0 com gráficos de 24h e o modal de configurações](docs/images/wheasentinel-v2.1.0-pt-BR.png)

## Principais Recursos (v2.4.0)
- **Log de Eventos Diário e aba "Event Log" no Compliance (v2.3.0):** Um arquivo de log por dia, somente acréscimo (`C:\tmp\WheaSentinel_Events_AAAAMMDD.log`), com eventos WHEA, Nível 1, térmicos, de throttling, do usuário e de configuração, retenção configurável e uma segunda aba no relatório de Compliance para navegar pelos dias e filtrar por faixa de horário, nível, tipo e texto. Veja [Log de Eventos Diário](#log-de-eventos-diário-v230).
- **Gráficos de 24h, Visão Ampliada e Marcas de Throttling:** Um gráfico de 0h a 24h abaixo de cada item monitorado (carga da CPU / RAM, CPU, carga das GPUs, GPU e cada NVMe) com média e pico por minuto, linha do limiar de alerta, marcas de WHEA / crítico / PROCHOT um CSV de histórico diário que sobrevive a reinícios e uma janela ampliada (clique) com leitura por minuto, zoom e dias anteriores. Veja [Gráficos de 24 horas](#gráficos-de-24-horas-v210).
- **Modal Nativo de Configurações e `config.ini`:** Visualize e altere limiares térmicos, intervalo de leitura, exibição/OSD, alertas, gravação CSV e encaminhamento para frotas diretamente em um modal nativo com tema escuro (botão `Config` ou **Configurações (Modal)** no menu do System Tray), com validação dos campos, **Salvar & Aplicar** imediato e sincronização com `config.ini`.
- **Telemetria Térmica por Núcleo e *Hotspot* (Intel MSR + AMD Ryzen SMU):** Detecta o fabricante via `__cpuid`, mapeia os núcleos físicos via `GetLogicalProcessorInformationEx`, classifica núcleos híbridos Intel via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), lê o MSR `0x19C` por núcleo e sensores CCD AMD Ryzen (`RyzenSMU.bin`) via **PawnIO**, destacando o **núcleo mais quente (*Hotspot*)** em tempo real.
- **Cobertura Térmica de GPUs (AMD ADL + NVIDIA NVML):** Enumera adaptadores via **DXGI**, mede carga 3D via **PDH** e consulta temperaturas nativas de placas **AMD Radeon** (`atiadlxx.dll`) e **NVIDIA GeForce/RTX** (`nvml.dll`).
- **Temperatura S.M.A.R.T. Multi-Drive NVMe:** Consulta unidades físicas (`\\.\PhysicalDrive0..7`) via `GENERIC_READ` + `IOCTL_STORAGE_QUERY_PROPERTY` (`StorageDeviceTemperatureProperty`) sem drivers extras.
- **Resolvedor PCIe e Diagnóstico AER (WHEA ID 17):** Resolve nomes de dispositivos `VEN_XXXX&DEV_YYYY` em `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodifica máscaras de erro AER, verifica a largura do link e filtra `VEN_1002&DEV_AAE0` e `C:\tmp\whea_ignore.txt`.
- **Relatórios HTML de Compliance com Selo SHA-256 (`Audit`):** Exporta relatórios completos (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) com dados SMBIOS, versão do Windows, UEFI Secure Boot, política térmica, distribuição por núcleo, histórico AER e selo **SHA-256** via Windows CNG (`bcrypt.dll`).
- **Pacote de Evidências de Compliance (ZIP / JSON, v2.4.0):** Com um clique (botão **Compliance** → **Exportar Pacote de Evidências (ZIP)**, ou pelo System Tray) junta o relatório HTML selado, um resumo `bundle.json`, o recorte do CSV de telemetria, o histórico por minuto e os logs de eventos diários das últimas *N* horas, o log System do Windows filtrado e um manifesto `SHA256SUMS.txt` em `C:\tmp\WheaSentinel_Evidence_<HOST>_AAAAMMDD_HHMMSS.zip`. Veja [Pacote de Evidências de Compliance](#pacote-de-evidências-de-compliance-v240).
- **Modo OSD *Click-Through*, Gravador CSV e Alertas para Frotas:** Alterna o modo OSD transparente sem bordas (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), grava telemetria contínua em CSV (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`) e envia alertas assíncronos via Webhook JSON (`winhttp.dll`) e UDP Syslog (`ws2_32.dll`).
- **Interface e Instalador Multilíngues (`PT-BR`, `EN`, `ES`, `FR`, `DE`, `ZH`, `JA`, `RU`):** Menu de idioma no painel salvo no Registro, primeira execução segue o idioma do Windows, e instalador (`WheaSentinel_Setup_v2.4.0.exe`) com detecção automática de idioma e escapes Unicode seguros. Veja o [ADR-015](docs/pt-BR/adr/ADR-015-interface-e-instalador-multilingues.md).

## Modal de Configurações
Abra pelo botão **`Config`** no painel (**`Cfg`** em inglês) ou pelo item **Configurações (Modal)** no menu do System Tray (o item da bandeja funciona também no modo OSD *click-through*). O painel principal fica desabilitado enquanto o modal está aberto.

| Grupo | Campos | Faixa permitida |
| :--- | :--- | :--- |
| `[Thresholds]` | Intervalo de leitura, alerta de CPU / GPU / NVMe | 500–10000 ms; 50–115 °C; 50–115 °C; 45–95 °C |
| `[Display]` | Iniciar minimizado, Sempre visível, OSD *click-through*, opacidade do OSD, gráficos de 24h | opacidade 80–255 |
| `[Alerts]` | Bipe em eventos WHEA / críticos, balões na bandeja | — |
| `[Telemetry]` | Gravação contínua em CSV, intervalo do CSV, retenção do log diário (`[Logs] RetentionDays`), janela do pacote de evidências (`[Compliance] BundleHours`) | 1–3600 s; 0–3650 dias (0 = manter sempre); 1–168 h |
| `[Fleet]` | Webhook ligado/desligado + URL, Syslog ligado/desligado + host + porta | a URL deve começar com `http://` ou `https://`; porta 1–65535 |

- **Salvar & Aplicar** (ou `Enter`) valida o formulário, grava todas as chaves no `config.ini` ativo, recarrega o arquivo e aplica tudo em tempo real: timer de leitura, sempre visível / modo OSD, gravador CSV e encaminhamento para frotas. Números fora da faixa são ajustados aos limites acima.
- **Cancelar** (ou `Esc`) descarta as alterações; **Abrir config.ini** abre o arquivo bruto no Bloco de Notas. O rodapé mostra qual arquivo está em uso (`config.ini` ao lado do executável ou, na ausência dele, `C:\tmp\whea_config.ini`).
- `StartMinimized` vale a partir da próxima execução. `WindowX` / `WindowY` não são editados no modal; a posição atual do painel é preservada.

## Gráficos de 24 horas (v2.1.0)
Cada item monitorado tem, logo abaixo, um gráfico do dia atual **de 0h a 24h**, para o técnico ver o dia inteiro de uma vez em vez de só a leitura do momento.

| Gráfico | Área | Linha |
| :--- | :--- | :--- |
| CPU / RAM | Carga da CPU % (média do minuto) | RAM usada % |
| Temperatura da CPU | Pacote / *hotspot* °C (média) | Pico do minuto |
| Carga das GPUs | Carga da GPU 0 % | Carga da GPU 1 % (se houver) |
| Temperatura da GPU | GPU dedicada °C (média) | Pico do minuto |
| NVMe *n* (um por unidade) | Unidade °C (média) | Pico do minuto |

- **Resolução:** um ponto por minuto (1.440 por dia) com a média e o pico, para não perder picos curtos.
- **Marcas:** linha vermelha tracejada no limiar de alerta do `config.ini`; colunas verticais onde houve **WHEA ID 17** (vermelho), **evento crítico** (roxo) ou **throttling térmico / PROCHOT da CPU** (laranja, Intel); uma linha azul marca o *agora*. O canto superior direito mostra o pico do dia (vermelho se passou do limiar).
- **Arquivo de histórico:** cada minuto concluído é gravado em `C:\tmp\WheaSentinel_History_AAAAMMDD.csv` (CSV simples com colunas `_Avg` / `_Max` e uma máscara `Events`: `1` WHEA, `2` crítico, `4` throttling da CPU, `8` throttling da GPU). O arquivo é relido ao abrir o programa, então fechar ou reiniciar mantém o gráfico do dia. À meia-noite começa um dia novo.
- **Visão ampliada (v2.2.0):** clique em qualquer gráfico (o cursor vira uma mão) para abri-lo numa janela grande e redimensionável, com eixos de valor e de hora e a média e o pico do dia. Passe o mouse para ler o minuto exato (hora, média, pico, segunda série, eventos); use a **roda do mouse** para dar zoom no tempo de 24h até 30 minutos, **arraste** para mover, **duplo clique** para voltar ao dia inteiro e **Esc** para fechar. **◀ / ▶ / Hoje** (ou as setas do teclado) mostram os dias anteriores a partir dos CSVs de histórico.
- **Ligar / desligar:** `[Display] ShowDayCharts` ou a caixa **Gráficos de 24h abaixo de cada item** no modal de configurações. No modo OSD os gráficos ficam sempre escondidos; o painel cresce para acomodá-los.
- **Detecção de throttling (Intel):** lê os bits *atuais* de status térmico e PROCHOT (0 e 2) do `IA32_THERM_STATUS` (por núcleo) e do `IA32_PACKAGE_THERM_STATUS`. Enquanto estiverem ativos, o título do termômetro da CPU mostra `| PROCHOT`. O AMD Ryzen não tem registrador público equivalente, então lá não aparece marca de throttling da CPU.
- **Detecção de throttling da GPU (NVIDIA, não lançado):** lê os motivos de throttling de clock *atuais* pela NVML. Slowdown por hardware, slowdown térmico por software e slowdown térmico por hardware desenham uma marca laranja (bit `8` da coluna `Events` do histórico, texto *Throttling térmico da GPU* ao passar o mouse) e geram entradas `THROTTLE` no log. Freio de potência e limites de potência são ignorados. GPUs AMD não são cobertas.

## Log de Eventos Diário (v2.3.0)
Até a v2.2.x, o `C:\tmp\historico_erros.log` só recebia uma linha quando um WHEA ID 17 ou evento de Nível 1 acontecia *com o programa aberto*. Eventos gerados com ele fechado (tipicamente o `Kernel-Power 41` depois de um travamento) eram descartados na abertura seguinte, e o relatório de Compliance listava só a sessão atual, por isso o histórico parecia zerar a cada abertura.

A partir da v2.3.0 o WheaSentinel grava **um arquivo por dia**, nunca truncado:

```
C:\tmp\WheaSentinel_Events_AAAAMMDD.log
2026-12-14 09:12:03 | INFO  | APP      | WheaSentinel v2.3.0 started | CPU: ... | GPUs: 2 | config: ...
2026-12-14 10:41:27 | ERROR | WHEA     | WHEA ID 17 RecordId 5123 | NVIDIA GeForce RTX 4090 (VEN_10DE&DEV_2684) | ...
2026-12-14 11:02:55 | WARN  | THERMAL  | Threshold exceeded: CPU | CPU 91 C (hotspot 96 C, limit 85) | ...
```

| Tipo | Nível | Quando é gravado |
| :--- | :--- | :--- |
| `APP` | INFO | Início (versão, CPU, GPUs, caminho do config), fechamento, desligamento / saída do Windows, limpeza por retenção |
| `WHEA` | ERROR / INFO | WHEA-Logger ID 17 (INFO para dispositivos ignorados); eventos ocorridos com o programa fechado entram na abertura seguinte com o **horário original** |
| `SYSTEM` | CRIT | Eventos de Nível 1 do Windows (provedor + Event ID, ex.: `Kernel-Power` 41), também recuperados na abertura |
| `THERMAL` | WARN / INFO | Um limiar é ultrapassado e quando as temperaturas voltam abaixo dele (duração e picos) |
| `THROTTLE` | WARN / INFO | Início e fim de PROCHOT / throttling térmico Intel (duração) |
| `USER`, `CONFIG`, `FLEET`, `REPORT` | INFO | Zerar, ignorar dispositivo, Configurações salvas / recarregadas, CSV / OSD ligados, teste de frota, exportação do Compliance (com o SHA-256) |

- **Retenção:** `[Logs] RetentionDays` (padrão `30`, `0` = manter sempre, também no modal de configurações) apaga os dias inteiros mais antigos que o limite na abertura, à meia-noite e ao salvar as Configurações.
- **Botão Log / "Abrir Log de Eventos" na bandeja:** abre o arquivo do dia no Bloco de Notas.
- **Relatório de Compliance:** a nova aba **Event Log** embute os últimos `[Logs] ReportDays` dias (padrão `14`, 1–90). Ela traz navegação entre dias (◀ / ▶, lista ou setas do teclado), faixa de horário **From / To** com atalhos de 6 horas, linha do tempo por hora (clique numa hora para filtrá-la), filtros CRIT / ERROR / WARN / INFO, filtro por tipo, busca de texto com destaque, contadores do dia (primeiro / último WHEA, alertas térmicos, episódios de throttling), linhas WHEA destacadas em vermelho e **Export filtered CSV**. Tudo fica dentro do mesmo arquivo HTML e é coberto pelo selo SHA-256.
- O antigo `historico_erros.log` deixa de ser gravado e é mantido como está.

## Pacote de Evidências de Compliance (v2.4.0)
Clique em **Compliance** no painel e escolha **Exportar Pacote de Evidências (ZIP)** (o mesmo menu continua oferecendo o relatório HTML), ou use o item do System Tray. A janela de tempo é `[Compliance] BundleHours` (padrão 24 h, 1–168), editável no modal de Configurações. Ao terminar, uma caixa mostra o caminho, as contagens e o SHA-256 do ZIP, e o Explorer abre com o arquivo selecionado.

| Arquivo no ZIP | Conteúdo |
| :--- | :--- |
| `compliance_report.html` | O mesmo relatório HTML com selo SHA-256 de **Exportar Relatório Compliance (HTML)**, com a aba **Event Log** |
| `bundle.json` | Esquema `wheasentinel.evidence-bundle/1`: host, janela, status `COMPLIANT` / `ATTENTION_REQUIRED`, identidade do sistema, limiares, contagem e lista de eventos, e o tamanho e SHA-256 de cada outro arquivo |
| `telemetry_slice.csv` | Linhas do `WheaSentinel_Telemetry_AAAAMMDD.csv` dentro da janela (só o cabeçalho se a gravação CSV estava desligada) |
| `history/WheaSentinel_History_AAAAMMDD.csv` | Histórico por minuto de cada dia que cruza a janela |
| `event_logs/WheaSentinel_Events_AAAAMMDD.log` | O log de eventos diário do WheaSentinel de cada dia que cruza a janela |
| `event_log.xml` | Eventos do log System do Windows na janela: todo evento **WHEA-Logger**, **Kernel-Power 41**, **BugCheck 1001** e qualquer evento **Nível 1 (Crítico)**, como renderizados pelo `EvtRender` (até 5000) |
| `whea_ignore.txt` | A lista de dispositivos PCIe ignorados, quando existir |
| `SHA256SUMS.txt` | SHA-256 de cada arquivo acima (formato `sha256sum -c` / `Get-FileHash`) |

O status no `bundle.json` só é `COMPLIANT` quando a janela não tem WHEA ID 17 não ignorado, Kernel-Power 41, BugCheck 1001 nem evento de Nível 1. Um arquivo `.zip.sha256` é gravado ao lado do ZIP e a exportação fica registrada no log de eventos diário. O ZIP é gravado sem compressão, então abre no Explorer do Windows e em qualquer descompactador. Para conferir no PowerShell:
```powershell
Get-FileHash .\WheaSentinel_Evidence_*.zip -Algorithm SHA256   # compare com o arquivo .zip.sha256
```

## Configuração (`config.ini`)
```ini
[Thresholds]
PollIntervalMs=2000
CpuTempAlertC=85
GpuTempAlertC=85
NvmeTempAlertC=70

[Display]
StartMinimized=0
AlwaysOnTop=1
WindowX=20
WindowY=20
OsdMode=0
OsdOpacity=215
ShowDayCharts=1

[Alerts]
EnableBeep=1
EnableTrayBalloons=1

[Telemetry]
EnableCsvLog=0
CsvIntervalSec=5

[Fleet]
EnableWebhook=0
WebhookUrl=
EnableSyslog=0
SyslogHost=127.0.0.1
SyslogPort=514

[Logs]
RetentionDays=30
ReportDays=14

[Compliance]
BundleHours=24
```

## Requisitos e Instalação
1. **Recomendado (Instalador Multilíngue Autônomo):** Baixe o **`WheaSentinel_Setup_v2.4.0.exe`** na página de [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) e execute como Administrador. Ele instala em `C:\Program Files\WheaSentinel`, registra a tarefa elevada de logon `WheaSentinel_AutoStart`, cria atalhos no **Menu Iniciar** (pasta `WheaSentinel` com o programa e o desinstalador) e na **Área de Trabalho**, e registra o WheaSentinel em **Programas e Recursos** / **Aplicativos instalados**. Parâmetros: `/pt`, `/en`, `/es`, `/fr`, `/de`, `/zh`, `/ja`, `/ru`, `/quiet`.
   - **Desinstalação:** use **Aplicativos instalados**, o atalho **Desinstalar WheaSentinel** no Menu Iniciar ou execute `"C:\Program Files\WheaSentinel\uninstall.exe" /uninstall` (acrescente `/quiet` para remover em silêncio). O driver PawnIO e os relatórios/logs em `C:\tmp` são mantidos.
2. **Execução Portátil:** Baixe o **`WheaSentinel_Portable_v2.4.0.zip`** (ou extraia `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin`) numa pasta e execute o `WheaSentinel.exe` como Administrador. O driver PawnIO precisa estar instalado para as temperaturas da CPU.

## Compilação a partir do Código-Fonte (MinGW-w64)
```powershell
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static
```
```powershell
# Instalador (exige WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin e RyzenSMU.bin na pasta)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v2.4.0.exe -luser32 -lshell32 -ladvapi32 -lole32 -luuid -static
```

## Para Técnicos: Solução de Problemas
Execute o WheaSentinel **como Administrador**. Sem elevação, os sensores de kernel (MSR / SMU da CPU) e as unidades NVMe não podem ser lidos.

| O que aparece | Causa provável | O que fazer |
| :--- | :--- | :--- |
| `Sensores: Parcial` no topo | Temperatura da CPU (PawnIO) ou da GPU indisponível | Veja as duas linhas abaixo. |
| `CPU Intel MSR` / `AMD SMU` mostra *Aguardando driver...* | `PawnIOLib.dll`, `IntelMSR.bin` ou `RyzenSMU.bin` não estão ao lado do `WheaSentinel.exe`, o driver PawnIO não está instalado ou o programa não está elevado | Use o instalador (ele instala o PawnIO) ou mantenha os quatro arquivos juntos na pasta portátil e execute como Administrador. |
| Sem temperatura da GPU | AMD: `atiadlxx.dll`; NVIDIA: `nvml.dll`. Ambas vêm com o driver de vídeo | Atualize ou reinstale o driver da GPU. GPUs integradas mostram só a carga. |
| `Armazenamento NVMe: Sem sensor S.M.A.R.T.` | Sem elevação; a unidade está atrás de ponte USB, RAID ou controladora Intel RST/VMD que não repassa `StorageDeviceTemperatureProperty` | Execute como Administrador; em sistemas RST/VMD teste o driver `stornvme` da Microsoft. Versões anteriores à v2.1.0 nunca liam a temperatura do NVMe (id de propriedade errado). |
| O título do termômetro da CPU mostra `\| PROCHOT` / colunas laranja no gráfico da CPU | A CPU está em *throttling* térmico agora (Intel) | Verifique refrigeração, pasta térmica, curva das ventoinhas e limites de potência. |
| Colunas vermelhas nos gráficos / alerta `WHEA PCIe (ID 17)` | Um erro PCIe AER foi registrado | Abra o **Log** ou exporte o relatório de **Compliance** (aba **Event Log** para dias anteriores): ele informa o dispositivo (`VEN_XXXX&DEV_YYYY`), os bits AER e a largura do link. Reencaixe a placa / riser, teste outro slot, atualize drivers do chipset e a BIOS. |
| Colunas roxas / alerta `Sistema (Críticos)` | `Kernel-Power 41` ou `BugCheck` (desligamento inesperado / tela azul) | Compare o horário com os gráficos de temperatura e WHEA do mesmo minuto. |
| Um dispositivo inunda alertas WHEA e é sabidamente inofensivo | — | Menu da bandeja **Ignorar Dispositivo (VEN_XXXX&DEV_YYYY)**; a lista fica em `C:\tmp\whea_ignore.txt`. |

### Arquivos gravados pelo WheaSentinel
| Arquivo | Conteúdo |
| :--- | :--- |
| `config.ini` ao lado do `.exe`, senão `C:\tmp\whea_config.ini` | Todas as configurações |
| `C:\tmp\WheaSentinel_History_AAAAMMDD.csv` | Média / pico por minuto de cada série e a máscara de eventos (`1` WHEA, `2` crítico, `4` throttling da CPU, `8` throttling da GPU) usada nos gráficos de 24h |
| `C:\tmp\WheaSentinel_Telemetry_AAAAMMDD.csv` | Telemetria contínua quando o **CSV** está ligado |
| `C:\tmp\WheaSentinel_Compliance_AAAAMMDD_HHMMSS.html` | Relatório de Compliance com selo SHA-256 |
| `C:\tmp\WheaSentinel_Evidence_<HOST>_AAAAMMDD_HHMMSS.zip` (+ `.zip.sha256`) | Pacote de evidências de compliance (v2.4.0), veja [Pacote de Evidências de Compliance](#pacote-de-evidências-de-compliance-v240) |
| `C:\tmp\WheaSentinel_Events_AAAAMMDD.log` | Log de eventos diário (v2.3.0), veja [Log de Eventos Diário](#log-de-eventos-diário-v230) |
| `C:\tmp\ultimo_recordid_whea.txt`, `ultimo_recordid_crit.txt` | Último registro WHEA / Nível 1 visto, usado para recuperar eventos ocorridos com o programa fechado |
| `C:\tmp\historico_erros.log` | Log antigo (até a v2.2.x, não é mais gravado) |
| `C:\tmp\whea_ignore.txt` | Dispositivos PCIe ignorados |

### Conferindo um download
Cada release lista o SHA-256 de cada arquivo no `SHA256SUMS.txt` e nas notas do release. No PowerShell:
```powershell
Get-FileHash .\WheaSentinel_Setup_v2.4.0.exe -Algorithm SHA256
```

## Hardware Testado
| CPU | GPU | Armazenamento | Windows | Situação |
| :--- | :--- | :--- | :--- | :--- |
| Intel Core híbrido (núcleos P / E, UHD 770) | AMD Radeon 550 (ADL) | ADATA IM2P33F3A NVMe | Windows 11 x64 | ✅ v2.1.0: CPU por núcleo, GPU, NVMe, gráficos de 24h |

Testou em outra máquina? Abra um **[Relato de hardware](https://github.com/vhpontes/WheaSentinel/issues/new?template=hardware_report.yml)** para a tabela crescer. Bugs vão em **[Relato de bug](https://github.com/vhpontes/WheaSentinel/issues/new?template=bug_report.yml)**.

## Documentação e Arquitetura
- **[Guia de Continuidade para Agentes de IA](AI_HANDOFF.md)**
- **[Prévia da nova interface (ImGui, sensores e eventos WHEA reais)](ui-prototype/README.md)**
- **[Roadmap (Português)](ROADMAP.pt-BR.md)** | **[Roadmap (English)](ROADMAP.md)**
- **[Histórico de Versões (CHANGELOG)](CHANGELOG.md)**
- **[Licença (Apache-2.0)](LICENSE)** | **[Avisos de terceiros](THIRD_PARTY_NOTICES.md)**
- **[Privacidade, tratamento de dados e requisitos](docs/pt-BR/PRIVACIDADE.md)** | **[Política de segurança](SECURITY.md)**
- **[Registros de Decisão Arquitetural (ADRs - PT-BR)](docs/pt-BR/adr/README.md)** | **[Architecture Decision Records (ADRs - EN)](docs/adr/README.md)**

---
*Desenvolvido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) em colaboração com Gemini.*