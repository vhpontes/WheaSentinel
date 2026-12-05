# WheaSentinel (C++ / Win32)

Monitor flutuante nativo (*Always on Top*) para Windows desenvolvido em **C++17 / Win32 API**, projetado para telemetria térmica em tempo real, acompanhamento de carga de processamento/vídeo e detecção imediata de falhas de barramento PCIe (**WHEA-Logger ID 17**) e eventos críticos do sistema.

![Versão](https://img.shields.io/badge/vers%C3%A3o-1.0.1-blue)
![Plataforma](https://img.shields.io/badge/plataforma-Windows%2010%2F11%20x64-lightgrey)
![Linguagem](https://img.shields.io/badge/C%2B%2B-17%20Win32%20API-00599C)

---

## Principais Recursos

* **Pegada Mínima de Recursos:** Binário nativo único (`< 6 MB` de RAM, ~0% de CPU em repouso), sem dependências externas de runtime (`.NET`, PowerShell ou scripts auxiliares) e sem janela de console em segundo plano.
* **Termômetros Duplos em Tempo Real (Escala 30 °C – 100 °C):**
  * **CPU Package (`Intel Core i7-12700`):** Barra dinâmica com alerta visual de temperatura (`< 75 °C` verde, `75–84 °C` laranja, `≥ 85 °C` vermelho), marcador vertical vermelho de pico máximo e cálculo contínuo de **`Mín | Méd | Máx`**.
  * **GPU Dedicada (`AMD Radeon 550`):** Escala térmica independente com rastreamento contínuo de pico e média da sessão.
* **Monitoramento de Carga Multi-GPU & Sistema:**
  * Uso total de **CPU** (`GetSystemTimes`) e memória **RAM** (`GlobalMemoryStatusEx`).
  * Carga 3D independente por fabricante via contadores **PDH** (`ven_8086` para Intel UHD 770 e `ven_1002` para AMD Radeon 550).
* **Auditoria de Hardware & Event Log (Windows Event Log API):**
  * Leitura assíncrona do canal `System` via `EvtQuery` para eventos **`Microsoft-Windows-WHEA-Logger` (ID 17)** e falhas críticas (**Level 1** — `Kernel-Power`, `BugCheck`).
  * **Filtro de Ruído Conhecido:** Descarta silenciosamente eventos corrigidos originados exclusivamente do controlador de áudio HDMI/DP desabilitado (`VEN_1002&DEV_AAE0`), mantendo alertas visuais, sonoros e persistência em log para qualquer outro dispositivo PCIe.
* **Histórico Persistente & Controles Rápidos:**
  * Gravação automática em `C:\tmp\historico_erros.log` com timestamp e `RecordId`.
  * Botão **Abrir Log** (abre o histórico no Bloco de Notas) e **Zerar Alertas** (reinicia contadores de erro, ponteiros de leitura e estatísticas `Mín | Méd | Máx`).

---

## Download

O executável pronto (Windows 10/11 x64) fica em **[Releases](https://github.com/vhpontes/WheaSentinel/releases/latest)**. O binário não é versionado no repositório; para gerar o seu, veja [Compilação](#compilação).

---

## Pré-requisitos

* **Sistema Operacional:** Windows 10 / Windows 11 (x64).
* **Telemetria Térmica:** [Libre Hardware Monitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor) em execução com o **Remote Web Server** ativo na porta **`8093`** (`http://localhost:8093/data.json`).
* **Compilador (apenas para build):** MSYS2 UCRT64 (`g++` com suporte C++17) ou Visual Studio Build Tools (`cl.exe`).

---

## Compilação

### Via MSYS2 UCRT64 (`g++`)
```powershell
g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe `
    -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 `
    -static-libgcc -static-libstdc++
```

### Via Visual Studio (`cl.exe` — Developer PowerShell)
```powershell
cl /O2 /EHsc /utf-8 WheaSentinel.cpp /Fe:WheaSentinel.exe /link /SUBSYSTEM:WINDOWS
```

---

## Inicialização Automática no Windows (Sem UAC)

O executável opera integralmente em espaço de usuário comum (`RunLevel Limited`), dispensando elevação de privilégios no logon:

```powershell
$acao = New-ScheduledTaskAction -Execute "C:\Projetos\WheaSentinel\WheaSentinel.exe" -WorkingDirectory "C:\Projetos\WheaSentinel"
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited

Register-ScheduledTask -TaskName "AutoStart_Painel_Monitor" -Action $acao -Trigger $trigger -Principal $principal -Force
```

---

## Estrutura do Projeto

```text
WheaSentinel/
├── WheaSentinel.cpp      # Código-fonte completo (Win32 GUI, WinHTTP, PDH e Event Log API)
├── docs/
│   ├── ARQUITETURA.md       # Especificação técnica, mapa de sensores e fluxo de eventos
│   ├── VERSIONAMENTO.md     # Política de SemVer, Conventional Commits e fluxo de release
│   ├── BACKLOG.md           # Roadmap e funcionalidades planejadas
│   └── CHANGELOG.md         # Histórico detalhado de versões e evoluções
├── .gitignore               # Ignora arquivos de runtime, objetos e o binário (*.exe)
└── README.md                # Documentação principal
```

---

## Documentação Adicional

* [Arquitetura Técnica e Especificação (`docs/ARQUITETURA.md`)](docs/ARQUITETURA.md)
* [Política de Versionamento e Release (`docs/VERSIONAMENTO.md`)](docs/VERSIONAMENTO.md)
* [Histórico de Alterações (`docs/CHANGELOG.md`)](docs/CHANGELOG.md)
* [Backlog e Roadmap (`docs/BACKLOG.md`)](docs/BACKLOG.md)

---

## Créditos e Autoria

* **Desenvolvimento e Arquitetura:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)
* **Repositório e Perfil:** [@vhpontes](https://github.com/vhpontes) | [LinkedIn](https://www.linkedin.com/in/vhpontes/)
* **Assistência Técnica:** Desenvolvido em colaboração com Gemini.

