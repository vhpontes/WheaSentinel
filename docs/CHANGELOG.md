# Changelog
> **Obsoleto (v1.x).** Este documento descreve a versão antiga baseada no Libre Hardware Monitor e não corresponde mais ao programa atual. Veja o [README.pt-BR.md](../README.pt-BR.md), o [CHANGELOG.md](../CHANGELOG.md) e os [ADRs](pt-BR/adr/README.md).

## [1.1.0] - 2026-12-07
### Adicionado
- Suporte bilíngue nativo (Inglês / Português) embutido no binário C++17 com botão de alternância instantânea (PT / EN) no rodapé.
- Persistência automática da preferência de idioma no Registro do Windows (HKEY_CURRENT_USER\Software\WheaSentinel, valor Language).
- Linkagem com -ladvapi32 e proteção #ifndef UNICODE para compilação limpa sem warnings.

Todas as mudanças notáveis neste projeto são documentadas neste arquivo, seguindo o padrão [Keep a Changelog](https://keepachangelog.com/pt-BR/1.0.0/) e [Semantic Versioning](https://semver.org/lang/pt-BR/).

---

## [1.0.1] - 2026-12-04

### Corrigido
* **Parser Determinístico do JSON (`ExtractTempBySensorId`):** Corrigida a leitura de sensores térmicos no endpoint `http://localhost:8093/data.json` do Libre Hardware Monitor. Como a chave `"Value"` antecede `"SensorId"` dentro de cada objeto folha JSON, o parser agora delimita exatamente o bloco `{ ... }` correspondente ao sensor alvo, corrigindo a ausência de leitura da **AMD Radeon 550** (`/gpu-amd/0/temperature/0`) e evitando leitura cruzada com `Distance to TjMax` na CPU.

### Alterado
* **Migração para Diretório Versionado:** Binário e código-fonte consolidados em `C:\Projetos\WheaSentinel\`, mantendo apenas os arquivos dinâmicos de runtime (`historico_erros.log` e `ultimo_recordid_whea.txt`) em `C:\tmp\`.
* **Tarefa Agendada sem UAC:** `AutoStart_Painel_Monitor` configurada com `RunLevel Limited` executando diretamente o binário nativo.

---

## [1.0.0] - 2026-12-04

### Adicionado
* **Reescrita Completa em C++17 / Win32 API (`WheaSentinel.cpp`):** Portabilidade integral do protótipo PowerShell/WPF para aplicação nativa compilada via MSYS2 UCRT64 (`g++ -mwindows -municode`), reduzindo o consumo de RAM de ~55 MB para `< 6 MB` e eliminando o lançador VBScript (`iniciar_oculto.vbs`).
* **Trava de Instância Única:** Implementação de `CreateMutexW` (`Global\WheaSentinelWheaCppMutex`) para impedir múltiplas instâncias simultâneas.
* **Termômetros Gráficos Duplos (Escala 30 °C – 100 °C):**
  * Barras de temperatura independentes para **CPU Package** e **AMD Radeon 550** renderizadas com GDI *double-buffered* (`BitBlt`).
  * Indicador vertical vermelho de pico máximo e estatísticas contínuas **`Mín | Méd | Máx`**.
* **Monitoramento Nativo de Hardware & Logs:**
  * Uso de CPU via `GetSystemTimes`, RAM via `GlobalMemoryStatusEx` e carga 3D Multi-GPU (`ven_8086` e `ven_1002`) via `pdh.lib`.
  * Leitura assíncrona do canal `System` via `wevtapi.lib` (`EvtQuery`) para **WHEA-Logger (ID 17)** e falhas críticas (`Level = 1`).
* **Persistência e Interface:** Gravação automática em `C:\tmp\historico_erros.log` e botões **Abrir Log** e **Zerar Alertas**.

---

## [0.3.0] - 2026-12-04 (Protótipo PowerShell / WPF)

### Adicionado
* **Termômetros Visuais WPF:** Barras de temperatura (30 °C a 100 °C) com marcador vermelho de pico e estatísticas `Mín | Méd | Máx` para CPU e Radeon 550.
* **Botão `Abrir Log`:** Abertura rápida de `C:\tmp\historico_erros.log` no Bloco de Notas diretamente pela janela do monitor.

---

## [0.2.0] - 2026-12-04 (Protótipo PowerShell / WPF)

### Adicionado
* **Persistência em Arquivo de Log:** Gravação automática de novos eventos WHEA ID 17 e falhas críticas do sistema em `C:\tmp\historico_erros.log` com timestamp e `RecordId`.
* **Filtro de Dispositivo PCIe:** Supressão silenciosa de eventos corrigidos oriundos exclusivamente de `VEN_1002&DEV_AAE0` (áudio HDMI/DP da Radeon 550).

---

## [0.1.0] - 2026-12-04 (Protótipo Inicial)

### Adicionado
* Primeira versão funcional em PowerShell + XAML WPF (*Always on Top*) monitorando CPU, RAM, Intel UHD 770, Radeon 550, eventos WHEA-Logger e falhas críticas via `Get-WinEvent`.


