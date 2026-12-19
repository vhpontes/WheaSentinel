# Arquitetura Técnica e Especificação — WheaSentinel
> **Obsoleto (v1.x).** Este documento descreve a versão antiga baseada no Libre Hardware Monitor e não corresponde mais ao programa atual. Veja o [README.pt-BR.md](../README.pt-BR.md), o [CHANGELOG.md](../CHANGELOG.md) e os [ADRs](pt-BR/adr/README.md).

## 1. Visão Geral da Arquitetura

O `WheaSentinel` foi projetado sob o modelo de **aplicação Win32 pura orientada a eventos**, eliminando camadas intermediárias de interpretação ou frameworks gerenciados. Todo o ciclo de coleta, processamento e renderização ocorre dentro de um único processo nativo com trava de instância única via Mutex global (`Global\WheaSentinelWheaCppMutex`).

```text
+-------------------------------------------------------------------------+
|                        WheaSentinel.exe (Win32)                      |
|                                                                         |
|  +------------------+   +-------------------+   +--------------------+  |
|  | WinHTTP Client   |   | Kernel & PDH API  |   | Windows Event Log  |  |
|  | localhost:8093   |   | GetSystemTimes    |   | EvtQuery (System)  |  |
|  | /data.json       |   | GPU Engine (*3D)  |   | WHEA 17 & Level 1  |  |
|  +--------+---------+   +---------+---------+   +---------+----------+  |
|           |                       |                       |             |
|           v                       v                       v             |
|  +-------------------------------------------------------------------+  |
|  |                 Loop de Atualização (WM_TIMER: 2000 ms)           |  |
|  |  * Cálculo estatístico contínuo (Mín / Méd / Máx)                 |  |
|  |  * Filtro de ruído PCIe (DEV_AAE0) e persistência em .log         |  |
|  +---------------------------------+---------------------------------+  |
|                                    |                                    |
|                                    v                                    |
|  +-------------------------------------------------------------------+  |
|  |           Renderização GDI Double-Buffered (PaintWindow)          |  |
|  |  * Termômetros gráficos (30 °C – 100 °C) com marcador de pico     |  |
|  |  * Sem cintilação (BitBlt a partir de HDC compatível em memória)  |  |
|  +-------------------------------------------------------------------+  |
+-------------------------------------------------------------------------+
```

---

## 2. Subsistemas de Coleta

### 2.1 Telemetria Térmica (`FetchLhmJson` & `ExtractTempBySensorId`)
* **Transporte:** Requisição síncrona leve via `winhttp.lib` (`GET http://localhost:8093/data.json`) com timeouts de `500 ms` para evitar bloqueio da interface caso o servidor web do Libre Hardware Monitor esteja fechado (`LHM Web Off`).
* **Extração Determinística:** Como a estrutura JSON do Libre Hardware Monitor serializa a propriedade `"Value"` antes de `"SensorId"` dentro de cada nó folha, o parser localiza o identificador exato do sensor e delimita o bloco JSON `{ ... }` correspondente antes de extrair o valor numérico, evitando colisões com sensores adjacentes:
  * **CPU Package (`Intel Core i7-12700`):** `/intelcpu/0/temperature/14`
  * **AMD Radeon 550 Core:** `/gpu-amd/0/temperature/0`

### 2.2 Carga de CPU, Memória e Multi-GPU
* **CPU (`GetSystemTimes`):** Calcula a diferença entre os tempos `Idle`, `Kernel` e `User` no intervalo de 2 segundos (`(diffTotal - diffIdle) * 100 / diffTotal`).
* **RAM (`GlobalMemoryStatusEx`):** Lê `ullTotalPhys` e `ullAvailPhys` em bytes e converte para gigabytes (`1024³`).
* **GPUs (`pdh.lib`):** Consulta o contador `\GPU Engine(*engtype_3D)\Utilization Percentage` via `PdhGetFormattedCounterArrayW`, agregando o uso 3D separadamente por Vendor ID PCI:
  * `ven_8086`: Intel UHD Graphics 770 (iGPU).
  * `ven_1002`: AMD Radeon 550 (dGPU).

### 2.3 Auditoria de Eventos de Hardware (`CheckSystemEvents`)
Utiliza a API nativa `wevtapi.lib` (`EvtQuery` com `EvtQueryReverseDirection`) diretamente no canal `System`:
* **WHEA-Logger (Event ID 17):** Monitora erros corrigidos de barramento PCI Express. Cada evento é comparado com o ponteiro persistido em `C:\tmp\ultimo_recordid_whea.txt`.
  * **Exceção configurada:** Eventos contendo `VEN_1002&DEV_AAE0` (controlador de áudio HDMI/DisplayPort da Radeon 550) avançam o ponteiro silenciosamente sem acionar alarme.
  * **Demais dispositivos:** Incrementam o contador visual, alteram o cartão para vermelho (`#4A1818`), emitem alerta sonoro (`Beep(1000, 300)`) e gravam entrada em `C:\tmp\historico_erros.log`.
* **Eventos Críticos (`Level = 1`):** Captura falhas graves do kernel (`Kernel-Power` ID 41, `BugCheck`), disparando alerta visual, bipe (`Beep(750, 450)`) e registro imediato no arquivo de log.

---

## 3. Interface Gráfica e Renderização

* **Estilo da Janela:** `WS_EX_TOPMOST | WS_EX_TOOLWINDOW` com dimensões fixas (`412 × 408 px`), garantindo visibilidade permanente sobre IDEs, terminais e navegadores sem ocupar espaço na barra de tarefas principal.
* **Double Buffering (`PaintWindow`):** Todo o desenho é composto em um `HBITMAP` em memória (`CreateCompatibleDC`) e transferido em uma única operação `BitBlt`, eliminando qualquer cintilação durante as atualizações a cada 2 segundos.
* **Escala dos Termômetros:** Mapeamento linear entre `30 °C` (`0%` da largura da barra) e `100 °C` (`100%` da largura da barra), com marcador vertical vermelho de `3 px` indicando o pico máximo (`maxVal`) registrado desde a inicialização ou desde o último clique em **Zerar Alertas**.
  * **Código de Cores:** Verde (`#66BB6A`) para `< 75 °C`, Laranja (`#FFB74D`) entre `75 °C` e `84 °C`, e Vermelho (`#FF5252`) para `≥ 85 °C`.

---

## 4. Persistência de Arquivos em Runtime

| Caminho do Arquivo | Finalidade | Formato / Comportamento |
| :--- | :--- | :--- |
| `C:\tmp\historico_erros.log` | Histórico permanente de alertas reais (WHEA ID 17 e Críticos). | Texto UTF-8 com timestamp ISO (`YYYY-MM-DD HH:MM:SS`) e `RecordId`. |
| `C:\tmp\ultimo_recordid_whea.txt` | Ponteiro do último evento WHEA processado. | Inteiro sem sinal (`ULONGLONG`) atualizado a cada leitura. |

---

## 5. Manutenção e Solução de Problemas

| Sintoma no Painel | Causa Provável | Procedimento de Correção |
| :--- | :--- | :--- |
| **`LHM Web Off`** no topo direito | Libre Hardware Monitor fechado ou servidor web desativado. | Abra o Libre Hardware Monitor e ative **Options -> Remote Web Server -> Run** na porta `8093`. |
| **Termômetro CPU ou GPU exibe `--`** | Índice do sensor alterado após atualização de driver ou BIOS. | Acesse `http://localhost:8093/data.json`, confirme o `SensorId` correspondente e ajuste em `TickMonitor()`. |
| **Botão `Abrir Log` abre arquivo vazio** | Nenhuma falha crítica ou erro WHEA novo ocorreu desde o início. | Comportamento esperado; o log é populado automaticamente na primeira ocorrência real. |

---

**Autor:** Victor Hugo Manata Pontes — [M-Labs (Powered by MANATA)](https://mlabs.tec.br)  
**GitHub:** [@vhpontes](https://github.com/vhpontes)

