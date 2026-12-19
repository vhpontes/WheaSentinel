# WheaSentinel — Roadmap de Produto e Engenharia

## Marcos Concluídos
- [x] **v1.0.0 — Núcleo Win32 e Sentinela WHEA:** Interface GDI com double-buffering, monitoramento de carga 3D multi-GPU via PDH e auditoria em tempo real do Log de Eventos (`WHEA-Logger Event ID 17` e falhas críticas).
- [x] **v1.1.0 — Experiência Bilíngue e Estatísticas Térmicas:** Alternância instantânea `PT-BR` / `EN` salva no Registro e rastreamento de Mínima, Média e Máxima com marcador de pico.
- [x] **v1.2.0 — Telemetria Autônoma de Kernel e GPU:** Eliminação de servidores HTTP externos com leitura direta de MSRs Intel via PawnIO (`IntelMSR.bin`) e GPU AMD via `atiadlxx.dll`.
- [x] **v1.3.0 — Suporte Universal Intel e AMD Ryzen:** Detecção automática via `__cpuid`, telemetria térmica AMD SMU (`RyzenSMU.bin`) e descoberta dinâmica de GPUs via DXGI.
- [x] **v1.4.0 — Resolvedor PCIe e Bandeja do Sistema:** Tradução automática do hardware PCIe no Registro do Windows nos alertas WHEA, filtro `whea_ignore.txt`, ícone dinâmico no System Tray e instalador `.exe` autônomo.
- [x] **v1.5.0 — GPU NVIDIA e Relatório Diagnóstico:** Suporte térmico NVIDIA via `nvml.dll`, exportação de relatório HTML e exclusão de dispositivos PCIe em 1 clique.
- [x] **v1.6.0 e v1.7.0 — Diagnóstico PCIe AER, Multi-NVMe e Compliance SHA-256:** Decodificação de máscaras de erro PCIe AER, inspeção de largura do link, leitura multi-drive NVMe com `GENERIC_READ` e relatório de Compliance com identidade SMBIOS e selo criptográfico SHA-256.
- [x] **v1.8.0 — Gravador Contínuo CSV, OSD Transparente e Configuração Completa:** Gravação contínua de telemetria em CSV, modo de sobreposição OSD transparente (*click-through*) e parâmetros personalizáveis via `config.ini` com recarga em tempo real.
- [x] **v1.9.0 — Telemetria por Núcleo e Topologia Híbrida:** Mapeamento de núcleos físicos, classificação de P-Cores/E-Cores (`CPUID 0x1A`), rastreamento de *Hotspot* por núcleo/CCD e instalador bilíngue com escapes Unicode seguros.
- [x] **v2.0.0 e v2.0.1 — Telemetria de Frotas e Modal Nativo de Configurações:** Encaminhamento assíncrono via Webhook JSON (`winhttp.dll`) e UDP Syslog (`ws2_32.dll`) e modal gráfico nativo de configurações com **Salvar & Aplicar** imediato.
- [x] **v2.0.2 — Modal de Configurações Entregue:** Entrega do modal nativo Win32 de configurações (`SettingsWndProc`) que faltava no código da v2.0.1, com validação, navegação por teclado, **Salvar & Aplicar** em tempo real, instalador completo (atalhos no Menu Iniciar e na Área de Trabalho, registro em Programas e Recursos, `/uninstall`) e correções na documentação bilíngue.

## Explorações Futuras
- [x] **v2.1.0 — Gráficos de 24h e Marcas de Throttling Térmico:** Gráfico de 0h a 24h abaixo de cada item monitorado (média e pico por minuto, limiar de alerta, marcas de WHEA / crítico / PROCHOT) com histórico diário em CSV que sobrevive a reinícios.
- [x] **v2.2.0 — Janela Ampliada de Gráficos:** Visão ampliada (clique) de qualquer gráfico de 24h com leitura por minuto ao passar o mouse, zoom pela roda, arrastar para mover e navegação pelos dias anteriores.
- [x] **v2.2.1 — Build de Release Autocontido:** Link estático do runtime MinGW (corrige o erro de `libwinpthread-1.dll` ao abrir) e verificação no CI que rejeita binários que importem DLLs do runtime MinGW.
- [x] **v2.3.0 — Log de Eventos Diário e Aba de Logs no Compliance:** Um arquivo de log de eventos por dia com retenção, recuperação de eventos WHEA / Nível 1 ocorridos com o programa fechado e uma aba **Event Log** no relatório de Compliance com navegação entre dias, filtros de faixa de horário, nível, tipo e texto, linha do tempo por hora e exportação CSV.
- [x] **v2.4.0 — Exportação do Pacote de Evidências de Compliance:** ZIP em um clique com o relatório HTML selado, um resumo `bundle.json`, o recorte do CSV de telemetria, o histórico por minuto e os logs de eventos diários das últimas *N* horas, o log System filtrado (WHEA, Kernel-Power 41, BugCheck, críticos) e um manifesto `SHA256SUMS.txt`.

---
*Mantido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*