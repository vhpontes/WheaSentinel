# Backlog e Roadmap — WheaSentinel
> **Obsoleto (v1.x).** Este documento descreve a versão antiga baseada no Libre Hardware Monitor e não corresponde mais ao programa atual. Veja o [README.pt-BR.md](../README.pt-BR.md), o [CHANGELOG.md](../CHANGELOG.md) e os [ADRs](pt-BR/adr/README.md).

Este documento centraliza as ideias de evolução, melhorias técnicas e ajustes planejados para as próximas versões do **WheaSentinel**.

---

## Em Análise / Próxima Release (`v1.1.0`)

### 1. Arquivo de Configuração Externo (`config.ini`)
* **Objetivo:** Permitir personalizar parâmetros sem precisar editar o código-fonte `.cpp` e recompilar o binário.
* **Parâmetros previstos:**
  * Porta e host do servidor web do Libre Hardware Monitor (padrão: `localhost:8093`).
  * `SensorId` da CPU e da GPU dedicada (facilitando adaptação caso o índice do sensor mude após atualização de driver/BIOS).
  * Limiares de alerta térmico (`TempAviso = 75`, `TempCritica = 85`).
  * Lista de dispositivos PCIe ignorados no filtro WHEA (padrão: `VEN_1002&DEV_AAE0`).
  * Caminho customizável para o arquivo `historico_erros.log`.

### 2. Descoberta Automática de Sensores no JSON (Fallback Inteligente)
* **Objetivo:** Caso o `SensorId` fixo (`/intelcpu/0/temperature/14` ou `/gpu-amd/0/temperature/0`) não seja encontrado no `data.json`, buscar automaticamente pelo nó que contenha `"Text": "CPU Package"` e pelo primeiro sensor térmico sob `/gpu-amd/`.
* **Benefício:** Resiliência total contra reordenação de sensores entre versões do Libre Hardware Monitor.

### 3. Ícone na Bandeja do Sistema (*System Tray* / `Shell_NotifyIcon`)
* **Objetivo:** Permitir minimizar ou ocultar a janela flutuante para a área de notificação ao lado do relógio do Windows com duplo clique para restaurar e menu de contexto rápido (*Abrir Log*, *Zerar Alertas*, *Sair*).

---

## Melhorias Futuras (`v1.2.0+`)

### 4. Exportação de Relatório de Sessão (CSV / Resumo Térmico)
* **Objetivo:** Adicionar opção para salvar um resumo estatístico da sessão (`Mín`, `Méd`, `Máx` de CPU/GPU e contagem de eventos) em formato CSV para análise de estabilidade após cargas intensas.

### 5. Barra de Uso de Memória RAM e Carga de GPU
* **Objetivo:** Exibir micro-barras de progresso também para o percentual de uso de RAM e carga 3D das GPUs Intel UHD 770 e Radeon 550.

### 6. Alerta Térmico Configurável (Notificação Toast / Beep Opcional)
* **Objetivo:** Disparar alerta sonoro ou notificação nativa do Windows caso a CPU ou GPU ultrapasse o limiar crítico configurado por mais de `10 segundos` consecutivos.

### 7. Posição Persistente da Janela
* **Objetivo:** Salvar as coordenadas `(Left, Top)` ao arrastar a janela na tela e restaurar a mesma posição na próxima inicialização do Windows.

---

## Concluídos (`Done`)

* [x] Porte completo de PowerShell/WPF para C++17 / Win32 API (`WheaSentinel.exe`).
* [x] Parser determinístico por bloco JSON `{ ... }` para leitura simultânea de CPU Package e Radeon 550.
* [x] Termômetros gráficos duplos (30 °C – 100 °C) com marcador vermelho de pico e estatísticas `Mín | Méd | Máx`.
* [x] Filtro silencioso de eventos WHEA para `VEN_1002&DEV_AAE0` e gravação automática em `C:\tmp\historico_erros.log`.
* [x] Configuração de autostart no logon do Windows sem elevação UAC (`RunLevel Limited`).

