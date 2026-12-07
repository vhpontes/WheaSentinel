# ADR-006: Modo OSD Transparente (Click-Through), Gravador CSV e Configuração INI Dinâmica

- **Status:** Aceito (Implementado na v1.8.0)
- **Contexto:** Usuários executando testes de estresse ou aplicações em tela cheia precisam de uma sobreposição visual discreta que não intercepte cliques do mouse, além de gravação opcional de séries temporais em CSV e limiares ajustáveis sem recompilar o programa.
- **Decisão:**
  1. Implementar alternância dinâmica de estilos de janela (WS_EX_LAYERED | WS_EX_TRANSPARENT com SetLayeredWindowAttributes) para o modo OSD transparente sem bordas.
  2. Adicionar gravador contínuo de telemetria em CSV (C:\tmp\WheaSentinel_Telemetry_YYYYMMDD.csv) controlado por EnableCsvLog e CsvIntervalSec.
  3. Centralizar 14 preferências nas seções [Thresholds], [Display], [Alerts] e [Telemetry] do arquivo config.ini com recarga em tempo real pelo System Tray.
- **Consequências:** Personalização completa do comportamento visual, sonoro e de auditoria sem impacto de desempenho quando os recursos opcionais estão desativados.
