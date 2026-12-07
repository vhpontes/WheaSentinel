# ADR-003: Resolução Automática de Hardware PCIe via Registro e UX de Bandeja do Sistema

- **Status:** Aceito (Implementado nas versões v1.4.0 e v1.5.0)
- **Contexto:** Eventos WHEA-Logger Event ID 17 exibem apenas identificadores hexadecimais (PCI\VEN_XXXX&DEV_YYYY), dificultando saber se a falha ocorreu na GPU, no SSD NVMe ou em controladores benignos de áudio HDMI (VEN_1002&DEV_AAE0). Além disso, manter a janela sempre visível no topo pode atrapalhar atividades em tela cheia.
- **Decisão:**
  1. Extrair VEN_XXXX&DEV_YYYY do XML do evento WHEA e consultar HKLM\SYSTEM\CurrentControlSet\Enum\PCI (FriendlyName / DeviceDesc) para exibir o nome amigável do dispositivo.
  2. Suportar lista dinâmica de exclusão em C:\tmp\whea_ignore.txt com opção de ignorar em 1 clique no menu de contexto da bandeja.
  3. Implementar Shell_NotifyIconW com ícones circulares verde/vermelho de 16x16 px gerados em memória, tooltips térmicos em tempo real, notificações nativas e minimização para o System Tray.
- **Consequências:** Identificação imediata do componente afetado no barramento PCIe e monitoramento discreto em segundo plano.
