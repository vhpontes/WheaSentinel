# Privacidade, Tratamento de Dados e Requisitos

> English: [docs/PRIVACY.md](../PRIVACY.md)

Esta página é para quem precisa avaliar o WheaSentinel antes de instalar (TI, segurança, compras, parceiros). Descreve o que o programa exige, o que lê, o que grava e o que, se algo, sai da máquina. Corresponde ao código da v2.4.0; o código em `WheaSentinel.cpp` e `installer.cpp` é a referência.

## 1. Resumo
- **Funciona totalmente local.** Não há conta, serviço em nuvem, analytics, envio de falhas nem verificação automática de atualização.
- **Nada é enviado pela rede a menos que você ative.** As duas saídas opcionais (webhook JSON e syslog UDP em `[Fleet]`) vêm **desativadas** (`EnableWebhook=0`, `EnableSyslog=0`).
- O único outro acesso à rede está no **instalador**: se o driver PawnIO não existir, ele baixa o setup do PawnIO da release pública do GitHub `namazso/PawnIO.Setup` (via `api.github.com`).
- Relatórios e logs são arquivos simples em `C:\tmp`; o programa não envia nem compartilha nada.

## 2. Requisitos
| Item | Requisito |
| :--- | :--- |
| Sistema | Windows 10 / 11, x64 |
| Privilégios | Administrador (o executável e o instalador pedem elevação; o instalador registra a tarefa agendada `WheaSentinel_AutoStart` com privilégios máximos) |
| Temperaturas da CPU | Driver de kernel assinado **PawnIO** (instalado pelo setup se faltar) e `PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` ao lado do executável. Sem ele o app funciona e mostra `Sensors: Partial` |
| Temperaturas da GPU | `atiadlxx.dll` (AMD) ou `nvml.dll` (NVIDIA), ambos vêm com o driver da GPU |
| Disco | `C:\Program Files\WheaSentinel` (instalador) e `C:\tmp` (relatórios, logs, CSV) |
| Bibliotecas de runtime | Nenhuma a instalar: os executáveis são estáticos (o CI rejeita builds que importem DLLs do runtime MinGW) |

Instalação, uso portátil e desinstalação estão no [README](../../README.pt-BR.md#requisitos-e-instalação). A desinstalação mantém o driver PawnIO e os arquivos de `C:\tmp`.

## 3. O que lê na máquina
- Temperaturas e carga de CPU, GPU e NVMe (PawnIO MSR / SMU, DXGI, PDH, ADL, NVML, `IOCTL_STORAGE_QUERY_PROPERTY`).
- Log de eventos System do Windows: **WHEA-Logger ID 17**, Kernel-Power 41, BugCheck 1001 e eventos de Nível 1 (Crítico).
- Identidade de dispositivos PCIe pelo registro (`VEN_XXXX&DEV_YYYY`, nome, largura do link) e identidade do sistema: nome do computador, fabricante / modelo da placa-mãe e versão da BIOS (`HKLM\HARDWARE\DESCRIPTION\System\BIOS`), nomes de CPU e GPU.

Não lê documentos, dados de navegação, credenciais, conteúdo da tela, teclas digitadas nem o tráfego de rede de outros programas.

## 4. O que grava (tudo local)
| Arquivo | Conteúdo |
| :--- | :--- |
| `<pasta de instalação>\config.ini` (alternativa `C:\tmp\whea_config.ini`) | Configurações (limiares, exibição, alertas, logs, fleet, compliance) |
| `HKCU\Software\WheaSentinel` | Preferência de idioma da interface |
| `C:\tmp\WheaSentinel_Telemetry_AAAAMMDD.csv` | CSV de telemetria opcional (`EnableCsvLog`, padrão desligado) |
| `C:\tmp\WheaSentinel_History_AAAAMMDD.csv` | Histórico por minuto dos gráficos de 24h |
| `C:\tmp\WheaSentinel_Events_AAAAMMDD.log` | Log de eventos diário; apagado após `[Logs] RetentionDays` (padrão 30) |
| `C:\tmp\WheaSentinel_Compliance_*.html` | Relatório de compliance selado com SHA-256, criado só quando você exporta |
| `C:\tmp\WheaSentinel_Evidence_<HOST>_*.zip` (+ `.zip.sha256`) | Pacote de evidências, criado só quando você exporta: relatório, `bundle.json`, recorte de telemetria, histórico, logs de eventos, `event_log.xml` (eventos do Windows via `EvtRender`), lista de ignorados, `SHA256SUMS.txt` |

Mensagens de evento e o pacote podem conter o **nome do computador**, identificadores de hardware e o texto de eventos do Windows. Revise o pacote antes de enviá-lo a terceiros. Os arquivos não são criptografados; proteja `C:\tmp` com permissões NTFS normais.

## 5. O que pode sair da máquina (opcional, desligado por padrão)
Ativado em **Configurações → Fleet** (ou `[Fleet]` no `config.ini`) e enviado somente quando um alerta dispara (WHEA, evento crítico, limiar):

- **Webhook JSON** (`POST`, WinHTTP): `source`, `version`, `host` (nome do computador), `timestamp`, `event_type`, `severity`, `hardware_id`, `summary`, `telemetry` (`cpu_pkg_c`, `cpu_hotspot_c`, `gpu_c`, `nvme_max_c`) e um texto `content`. A URL pode ser `http://` ou `https://`; use `https://` fora de redes confiáveis.
- **Syslog UDP** para `SyslogHost:SyslogPort`: uma linha com os mesmos campos. O syslog UDP **não é criptografado nem autenticado**.

O destino é inteiramente seu; o WheaSentinel não contata nenhum outro servidor para isso.

## 6. Componentes de terceiros
- **PawnIO** (driver e biblioteca assinados, de namazso): usado para acesso MSR / SMU da CPU. Instalado pelo setup a partir da release oficial no GitHub; o `PawnIOLib.dll` vem da última release do WheaSentinel via CI.
- Bibliotecas dos fabricantes de GPU já presentes no sistema (AMD ADL, NVIDIA NVML) são carregadas dinamicamente, não redistribuídas.

## 7. Licença e segurança
- O WheaSentinel é licenciado sob a **Apache License 2.0** ([LICENSE](../../LICENSE), [NOTICE](../../NOTICE)). Concede direitos de autor e de patente, exige manter os avisos e não dá garantia. Componentes de terceiros mantêm suas licenças: veja [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) (PawnIOLib e os módulos `.bin`, módulos assinados do PawnIO cujo código compilado foi verificado contra as fontes do upstream, são LGPL-2.1 ou posterior; o driver PawnIO é GPL-2.0 ou posterior e não é redistribuído). O ícone e as imagens foram geradas por IA.
- Reporte de vulnerabilidades: veja [SECURITY.md](../../SECURITY.md).
- Toda release publica `SHA256SUMS.txt`; veja "Conferindo um download" no [README](../../README.pt-BR.md#conferindo-um-download).
