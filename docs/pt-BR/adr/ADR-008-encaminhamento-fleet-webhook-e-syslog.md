# ADR-008: Encaminhamento Assíncrono de Alertas para Frotas via Webhook JSON e UDP Syslog

- **Status:** Aceito (Implementado na v2.0.0)
- **Contexto:** Estações de trabalho corporativas e nós de computação precisam notificar servidores centrais quando ocorrem falhas WHEA PCIe ID 17, eventos críticos do sistema ou picos térmicos, sem bloquear a thread principal da interface Win32.
- **Decisão:**
  1. Implementar envio nativo HTTP/HTTPS JSON POST via winhttp.dll e encaminhamento de datagramas UDP Syslog (RFC 3164/5424) via Winsock2 (ws2_32.dll).
  2. Executar toda E/S de rede em threads assíncronas descartáveis (CreateThread), mantendo a leitura de sensores e renderização determinísticas.
  3. Expor a seção [Fleet] (EnableWebhook, WebhookUrl, EnableSyslog, SyslogHost, SyslogPort) no config.ini e uma opção de teste de conectividade no System Tray.
- **Consequências:** Integração nativa com SIEMs, Discord/Teams/Slack e servidores Syslog sem dependências externas nem impacto de desempenho.
