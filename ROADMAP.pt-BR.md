# WheaSentinel — Roadmap de Produto e Engenharia

## Marcos Concluídos
- [x] **v1.0.0 — Núcleo Win32 e Sentinela WHEA:** Interface GDI com double-buffering, monitoramento de carga 3D multi-GPU via PDH e auditoria em tempo real do Log de Eventos (WHEA-Logger Event ID 17 e falhas críticas).
- [x] **v1.1.0 — Experiência Bilíngue e Estatísticas Térmicas:** Alternância instantânea PT-BR / EN salva no Registro e rastreamento de Mínima, Média e Máxima com marcador de pico.
- [x] **v1.2.0 — Telemetria Autônoma de Kernel e GPU:** Eliminação de servidores HTTP externos com leitura direta de MSRs Intel via PawnIO (IntelMSR.bin) e GPU AMD via tiadlxx.dll.
- [x] **v1.3.0 — Suporte Universal Intel e AMD Ryzen:** Detecção automática via __cpuid, telemetria térmica AMD SMU (RyzenSMU.bin) e descoberta dinâmica de GPUs via DXGI.
- [x] **v1.4.0 — Resolvedor PCIe e Bandeja do Sistema:** Tradução automática do hardware PCIe no Registro do Windows nos alertas WHEA, filtro whea_ignore.txt, ícone dinâmico no System Tray e instalador .exe autônomo.
- [x] **v1.5.0 — Telemetria Completa do Ecossistema e Relatório HTML:** Suporte térmico NVIDIA via 
vml.dll, temperatura nativa S.M.A.R.T. de SSDs NVMe via Storage IOCTL, exportação de relatório HTML e exclusão de dispositivos PCIe em 1 clique.

## Próximas Evoluções Planejadas
- [ ] **v1.6.0 — Diagnóstico de Registradores PCIe AER e Largura/Velocidade do Link:** Decodificar máscaras de erro AER (*Advanced Error Reporting*) e detectar quedas de largura/geração do barramento (ex.: PCIe x16 caindo para x4/x1) durante eventos WHEA ID 17.
- [ ] **v1.7.0 — Multi-SSD NVMe e Limiares Configuráveis:** Exibição individual por unidade NVMe e painel/arquivo de configuração (config.ini) para personalizar limiares de alarme térmico e intervalo de atualização.
- [ ] **v1.8.0 — Gravador de Telemetria CSV e Modo OSD:** Exportação contínua em CSV para testes de estresse prolongados e modo de sobreposição transparente (*click-through*).

---
*Mantido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
