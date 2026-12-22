# Registros de Decisão Arquitetural (ADRs)

Este diretório documenta as principais decisões de arquitetura do **WheaSentinel**.

| ADR | Título | Status |
| :--- | :--- | :--- |
| [ADR-001](ADR-001-telemetria-autonoma-kernel-gpu.md) | Telemetria Autônoma de Kernel e GPU sem Servidores HTTP Externos | Aceito |
| [ADR-002](ADR-002-deteccao-universal-cpu-gpu.md) | Detecção Universal de Arquitetura de CPU (`__cpuid`) e Descoberta Dinâmica de GPUs | Aceito |
| [ADR-003](ADR-003-resolucao-pcie-registro-e-system-tray.md) | Resolução Automática de Hardware PCIe via Registro e UX de Bandeja do Sistema | Aceito |
| [ADR-004](ADR-004-telemetria-nvme-ioctl-e-instalador-nativo.md) | Telemetria NVMe Nativa via Storage IOCTL e Instalador Autoextraível em C++17 | Aceito |
| [ADR-005](ADR-005-diagnostico-pcie-aer-e-compliance-sha256.md) | Decodificação PCIe AER e Relatórios de Compliance Assinados com SHA-256 | Aceito |
| [ADR-006](ADR-006-osd-clickthrough-csv-e-configuracao-ini.md) | Modo OSD Transparente (Click-Through), Gravador CSV e Configuração INI Dinâmica | Aceito |
| [ADR-007](ADR-007-telemetria-por-nucleo-e-instalador-bilingue.md) | Telemetria Térmica por Núcleo Híbrido e Instalador Bilíngue Seguro | Aceito |
| [ADR-008](ADR-008-encaminhamento-fleet-webhook-e-syslog.md) | Encaminhamento Assíncrono de Alertas para Frotas via Webhook JSON e UDP Syslog | Aceito |
| [ADR-009](ADR-009-modal-nativo-de-configuracoes.md) | Modal Nativo Win32 de Configurações com Persistência "Gravar e Recarregar" | Aceito |
| [ADR-010](ADR-010-atalhos-e-desinstalador-do-instalador.md) | Atalhos Nativos, Registro em Programas e Recursos e Desinstalador por Autocópia | Aceito |
| [ADR-011](ADR-011-graficos-de-24h-e-historico-por-minuto.md) | Gráficos de 24h com Histórico por Minuto e Marcas de Throttling | Aceito |
| [ADR-012](ADR-012-janela-ampliada-de-graficos.md) | Janela Ampliada de Gráficos com Leitura por Minuto, Zoom e Dias Anteriores | Aceito |
| [ADR-013](ADR-013-log-de-eventos-diario-e-aba-no-compliance.md) | Arquivos de Log de Eventos Diários com Retenção e Aba "Event Log" no Relatório de Compliance | Aceito |
| [ADR-014](ADR-014-pacote-de-evidencias-de-compliance.md) | Pacote de Evidências de Compliance como ZIP Armazenado e Autoverificável | Aceito |
| [ADR-015](ADR-015-interface-e-instalador-multilingues.md) | Interface e Instalador Multilíngues (PT-BR, EN, ES, FR, DE, ZH, JA, RU) | Aceito |
| [ADR-016](ADR-016-deteccao-de-throttling-da-gpu-nvidia-via-nvml.md) | Detecção de Throttling Térmico da GPU NVIDIA via NVML | Proposto |
| [ADR-017](ADR-017-prototipo-de-interface-imgui-com-telemetria-real.md) | Protótipo de Interface Dear ImGui com Telemetria Real (`ui-prototype/`) | Aceito |
