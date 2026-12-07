# WheaSentinel

**Monitor Universal Autônomo de Telemetria de Hardware, Auditor de Compliance PCIe AER, Modal de Configurações e OSD para Windows (C++17 / Win32)**

[![Release](https://img.shields.io/github/v/release/vhpontes/WheaSentinel?color=4fc3f7&label=Vers%C3%A3o)](https://github.com/vhpontes/WheaSentinel/releases/latest)
[![Plataforma](https://img.shields.io/badge/Plataforma-Windows%2010%2F11%20(x64)-0078d7)](#requisitos-e-instalação)
[![Compliance](https://img.shields.io/badge/Auditoria-SHA--256%20%2B%20SMBIOS-66bb6a)](#principais-recursos-v202)

Read this documentation in **[English (README.md)](README.md)** | **[Guia de Continuidade para Agentes de IA (AI_HANDOFF.md)](AI_HANDOFF.md)**.

---

## Visão Geral
O **WheaSentinel** é um monitor nativo Win32 leve e autônomo desenvolvido em C++17 para telemetria térmica, diagnóstico de barramento PCIe e auditoria de conformidade de hardware em tempo real. Ele consulta sensores de CPU (pacote e por núcleo híbrido/CCD), GPU e SSDs NVMe diretamente via interfaces de kernel e APIs nativas do Windows, auditando simultaneamente o Log de Eventos para falhas **WHEA-Logger Event ID 17** (erros PCIe AER) e eventos críticos (`Kernel-Power` / `BugCheck`).

## Principais Recursos (v2.1.0)
- **Gráficos de 24h e Marcas de Throttling:** Um gráfico de 0h a 24h abaixo de cada item monitorado (carga da CPU / RAM, CPU, carga das GPUs, GPU e cada NVMe) com média e pico por minuto, linha do limiar de alerta, marcas de WHEA / crítico / PROCHOT e um CSV de histórico diário que sobrevive a reinícios. Veja [Gráficos de 24 horas](#gráficos-de-24-horas-v210).
- **Modal Nativo de Configurações e `config.ini`:** Visualize e altere limiares térmicos, intervalo de leitura, exibição/OSD, alertas, gravação CSV e encaminhamento para frotas diretamente em um modal nativo com tema escuro (botão `Config` ou **Configurações (Modal)** no menu do System Tray), com validação dos campos, **Salvar & Aplicar** imediato e sincronização com `config.ini`.
- **Telemetria Térmica por Núcleo e *Hotspot* (Intel MSR + AMD Ryzen SMU):** Detecta o fabricante via `__cpuid`, mapeia os núcleos físicos via `GetLogicalProcessorInformationEx`, classifica núcleos híbridos Intel via `CPUID` leaf `0x1A` (`P-Core` / `E-Core`), lê o MSR `0x19C` por núcleo e sensores CCD AMD Ryzen (`RyzenSMU.bin`) via **PawnIO**, destacando o **núcleo mais quente (*Hotspot*)** em tempo real.
- **Cobertura Térmica de GPUs (AMD ADL + NVIDIA NVML):** Enumera adaptadores via **DXGI**, mede carga 3D via **PDH** e consulta temperaturas nativas de placas **AMD Radeon** (`atiadlxx.dll`) e **NVIDIA GeForce/RTX** (`nvml.dll`).
- **Temperatura S.M.A.R.T. Multi-Drive NVMe:** Consulta unidades físicas (`\\.\PhysicalDrive0..7`) via `GENERIC_READ` + `IOCTL_STORAGE_QUERY_PROPERTY` (`StorageDeviceTemperatureProperty`) sem drivers extras.
- **Resolvedor PCIe e Diagnóstico AER (WHEA ID 17):** Resolve nomes de dispositivos `VEN_XXXX&DEV_YYYY` em `HKLM\SYSTEM\CurrentControlSet\Enum\PCI`, decodifica máscaras de erro AER, verifica a largura do link e filtra `VEN_1002&DEV_AAE0` e `C:\tmp\whea_ignore.txt`.
- **Relatórios HTML de Compliance com Selo SHA-256 (`Audit`):** Exporta relatórios completos (`C:\tmp\WheaSentinel_Compliance_YYYYMMDD_HHMMSS.html`) com dados SMBIOS, versão do Windows, UEFI Secure Boot, política térmica, distribuição por núcleo, histórico AER e selo **SHA-256** via Windows CNG (`bcrypt.dll`).
- **Modo OSD *Click-Through*, Gravador CSV e Alertas para Frotas:** Alterna o modo OSD transparente sem bordas (`WS_EX_LAYERED | WS_EX_TRANSPARENT`), grava telemetria contínua em CSV (`C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv`) e envia alertas assíncronos via Webhook JSON (`winhttp.dll`) e UDP Syslog (`ws2_32.dll`).
- **Interface e Instalador Bilíngues (`PT-BR` / `EN`):** Alternância instantânea de idioma na UI salva no Registro e instalador (`WheaSentinel_Setup_v2.1.0.exe`) com detecção automática de idioma e escapes Unicode seguros.

## Modal de Configurações
Abra pelo botão **`Config`** no painel (**`Cfg`** em inglês) ou pelo item **Configurações (Modal)** no menu do System Tray (o item da bandeja funciona também no modo OSD *click-through*). O painel principal fica desabilitado enquanto o modal está aberto.

| Grupo | Campos | Faixa permitida |
| :--- | :--- | :--- |
| `[Thresholds]` | Intervalo de leitura, alerta de CPU / GPU / NVMe | 500–10000 ms; 50–115 °C; 50–115 °C; 45–95 °C |
| `[Display]` | Iniciar minimizado, Sempre visível, OSD *click-through*, opacidade do OSD, gráficos de 24h | opacidade 80–255 |
| `[Alerts]` | Bipe em eventos WHEA / críticos, balões na bandeja | — |
| `[Telemetry]` | Gravação contínua em CSV, intervalo do CSV | 1–3600 s |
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
- **Arquivo de histórico:** cada minuto concluído é gravado em `C:\tmp\WheaSentinel_History_AAAAMMDD.csv` (CSV simples com colunas `_Avg` / `_Max` e uma máscara `Events`: `1` WHEA, `2` crítico, `4` throttling). O arquivo é relido ao abrir o programa, então fechar ou reiniciar mantém o gráfico do dia. À meia-noite começa um dia novo.
- **Ligar / desligar:** `[Display] ShowDayCharts` ou a caixa **Gráficos de 24h abaixo de cada item** no modal de configurações. No modo OSD os gráficos ficam sempre escondidos; o painel cresce para acomodá-los.
- **Detecção de throttling (Intel):** lê os bits *atuais* de status térmico e PROCHOT (0 e 2) do `IA32_THERM_STATUS` (por núcleo) e do `IA32_PACKAGE_THERM_STATUS`. Enquanto estiverem ativos, o título do termômetro da CPU mostra `| PROCHOT`. O AMD Ryzen não tem registrador público equivalente, então lá não aparece marca de throttling.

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
```

## Requisitos e Instalação
1. **Recomendado (Instalador Bilíngue Autônomo):** Baixe o **`WheaSentinel_Setup_v2.1.0.exe`** na página de [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) e execute como Administrador. Ele instala em `C:\Program Files\WheaSentinel`, registra a tarefa elevada de logon `WheaSentinel_AutoStart`, cria atalhos no **Menu Iniciar** (pasta `WheaSentinel` com o programa e o desinstalador) e na **Área de Trabalho**, e registra o WheaSentinel em **Programas e Recursos** / **Aplicativos instalados**. Parâmetros: `/pt`, `/en`, `/quiet`.
   - **Desinstalação:** use **Aplicativos instalados**, o atalho **Desinstalar WheaSentinel** no Menu Iniciar ou execute `"C:\Program Files\WheaSentinel\uninstall.exe" /uninstall` (acrescente `/quiet` para remover em silêncio). O driver PawnIO e os relatórios/logs em `C:\tmp` são mantidos.
2. **Execução Portátil:** Extraia `WheaSentinel.exe`, `PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` na mesma pasta e execute o `WheaSentinel.exe` como Administrador.

## Compilação a partir do Código-Fonte (MinGW-w64)
```powershell
windres WheaSentinel.rc -O coff -o WheaSentinel.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static-libgcc -static-libstdc++
```
```powershell
# Instalador (exige WheaSentinel.exe, PawnIOLib.dll, IntelMSR.bin e RyzenSMU.bin na pasta)
windres installer.rc -O coff -o installer.res
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode installer.cpp installer.res -o WheaSentinel_Setup_v2.1.0.exe -luser32 -lshell32 -ladvapi32 -lole32 -luuid -static-libgcc -static-libstdc++
```

## Documentação e Arquitetura
- **[Guia de Continuidade para Agentes de IA](AI_HANDOFF.md)**
- **[Roadmap (Português)](ROADMAP.pt-BR.md)** | **[Roadmap (English)](ROADMAP.md)**
- **[Histórico de Versões (CHANGELOG)](CHANGELOG.md)**
- **[Registros de Decisão Arquitetural (ADRs - PT-BR)](docs/pt-BR/adr/README.md)** | **[Architecture Decision Records (ADRs - EN)](docs/adr/README.md)**

---
*Desenvolvido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) em colaboração com Gemini.*