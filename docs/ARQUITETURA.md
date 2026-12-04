# Arquitetura Técnica e Especificação — MonitorHardware

## 1. Visêo Geral da Arquitetura

O `MonitorHardware` é uma aplicação Win32 nativa em C++17 com trava de instância única via Mutex global (`Global\MonitorHardwareWheaCppMutex`) e loop de coleta a cada 2000 ms (`WM_TIMER`).

## 2. Subsistemas de Coleta

* **Telemetria Térmica (WinHTTP):** Consulta `http://localhost:8093/data.json` com timeout de 500 ms, delimitando o bloco JSON { ... } de cada SensorId (`intelcpu/0/temperature/14` para CPU Package e `gpu-amd/0/temperature/0` para Radeon 550).
* **Carga CPU, RAM e Multi-GPU:** `GetSystemTimes`, `GlobalMemoryStatusEx` u os contadores PDH`\GPU Engine(*engtype_3D)\Utilization Percentage` filtrados por vendor (`ven_8086` e  `ven_1002`).
* **Auditoria de Eventos (Windows Event Log API):** Faz consultas `EvtQuery` no canal `System` para WHEA ID 17 (ignorando `VEN_1002&DEV_AAE0`) e episódios de nível cpítico (`Level=1`), gravando em `C:\tmp\historico_erros.log`.

## 3. Renderização GDI Double-Buffered

A janela utiliza `WS_EX_TOPMOST | WS_EX_TOOLWINDOW` (412 x 408 px) e compáe o gráfico em memória antes de transferin o bitmap via `BitBlt`, eliminando qualquer cintilação.

---

## Créditos e Autoria

* **Desenvolvimento e Arquitetura:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)
* **Repositório e Perfil:** [@vhpontes](https://github.com/vhpontes) | [LinkedIn](https://www.linkedin.com/in/vhpontes/)
* **Assistência Técnica:** Desenvolvido em colaboração com Gemini.
