# ADR-008: Asynchronous Fleet Alert Forwarding via JSON Webhook and UDP Syslog

- **Status:** Accepted (Implemented in v2.0.0)
- **Context:** Enterprise workstations, render nodes, and lab fleets require centralized alerting when WHEA PCIe ID 17 hardware faults, OS critical failures, or thermal threshold breaches occur, without blocking the Win32 UI thread.
- **Decision:**
  1. Implement native HTTP/HTTPS JSON POST dispatch via winhttp.dll (WinHttpCrackUrl + WinHttpSendRequest) and UDP Syslog RFC 3164/5424 datagram forwarding via Winsock2 (ws2_32.dll).
  2. Execute all network I/O inside detached background worker threads (CreateThread) so sensor polling and UI rendering remain deterministic.
  3. Expose [Fleet] settings (EnableWebhook, WebhookUrl, EnableSyslog, SyslogHost, SyslogPort) in config.ini plus a one-click connectivity test in the System Tray.
- **Consequences:** Zero-dependency enterprise SIEM/Webhook integration with zero performance overhead when disabled.
