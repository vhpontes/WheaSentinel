# WheaSentinel — Roadmap de Produto e Engenharia

## Marcos Concluídos
- [x] **v1.0.0 — Núcleo Win32 e Sentinela WHEA:** Interface GDI com double-buffering, monitoramento de carga 3D multi-GPU via PDH e auditoria em tempo real do Log de Eventos (WHEA-Logger Event ID 17 e falhas críticas).
- [x] **v1.1.0 — Experiência Bilíngue e Estatísticas Térmicas:** Alternância instantânea PT-BR / EN salva no Registro e rastreamento de Mínima, Média e Máxima com marcador de pico.
- [x] **v1.2.0 — Telemetria Autônoma de Kernel e GPU:** Eliminação de servidores HTTP externos com leitura direta de MSRs Intel via PawnIO (IntelMSR.bin) e GPU AMD via tiadlxx.dll.
- [x] **v1.3.0 — Suporte Universal Intel e AMD Ryzen:** Detecção automática via __cpuid, telemetria térmica AMD SMU (RyzenSMU.bin) e descoberta dinâmica de GPUs via DXGI.
- [x] **v1.4.0 — Resolvedor PCIe e Bandeja do Sistema:** Tradução automática do hardware PCIe no Registro do Windows nos alertas WHEA, filtro whea_ignore.txt, ícone dinâmico no System Tray e instalador .exe autônomo.
- [x] **v1.5.0 — GPU NVIDIA e Relatório Diagnóstico:** Suporte térmico NVIDIA via 
vml.dll, exportação de relatório HTML e exclusão de dispositivos PCIe em 1 clique.
- [x] **v1.6.0 e v1.7.0 — Diagnóstico PCIe AER, Multi-NVMe e Compliance SHA-256:** Decodificação de máscaras de erro PCIe AER, inspeção de largura do link, leitura multi-drive NVMe com GENERIC_READ e relatório de Compliance com identidade SMBIOS e selo criptográfico SHA-256.
- [x] **v1.8.0 — Gravador Contínuo CSV, OSD Transparente e Configuração Completa:** Gravação contínua de telemetria em CSV, modo de sobreposição OSD transparente (*click-through*) e 14 parâmetros personalizáveis via config.ini com recarga em tempo real.

## Explorações Futuras
- [ ] **v1.9.0 — Telemetria Térmica por Núcleo (P-Cores / E-Cores / CCDs):** Detalhamento opcional do núcleo mais quente e frequência de boost.
- [ ] **v2.0.0 — Encaminhamento Syslog / Webhook para Frotas:** Envio opcional de alertas críticos WHEA para monitoramento centralizado de estações.

---
*Mantido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
