# WheaSentinel — Resumo para Parceiros (v2.4.0)

> English: [docs/PARTNER-OVERVIEW.md](../PARTNER-OVERVIEW.md)

O **WheaSentinel** é uma ferramenta local de diagnóstico para Windows 10/11 (x64) que observa sinais de instabilidade de hardware (erros WHEA, travamentos, problemas térmicos) e pode empacotar as evidências em um arquivo verificável. É um projeto de código aberto mantido por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA). Esta página é um resumo; o código (`WheaSentinel.cpp`, `installer.cpp`) e os documentos linkados são a referência.

## O que monitora
- **Erros de hardware e travamentos:** WHEA-Logger ID 17 (com o dispositivo PCIe resolvido pelo registro e decodificação de erros AER), Kernel-Power 41, BugCheck 1001 e eventos de Nível 1 (Crítico) do log System do Windows. Eventos ocorridos com o programa fechado são recuperados na próxima abertura.
- **Telemetria:** temperatura do pacote e por núcleo da CPU (Intel e AMD Ryzen, pelo driver assinado PawnIO), carga de CPU / RAM / GPU, temperatura da GPU (AMD ADL, NVIDIA NVML) e do NVMe. O throttling térmico / PROCHOT é detectado em Intel; na AMD não há equivalente.
- **Histórico:** gráficos de 24h por minuto, CSV de telemetria opcional e log de eventos diário com retenção configurável (padrão 30 dias).

## Pacote de evidências de compliance (v2.4.0)
Um clique (botão Compliance ou bandeja → **Export Evidence Bundle (ZIP)**) gera `WheaSentinel_Evidence_<HOST>_<data>_<hora>.zip` das últimas *N* horas (padrão 24, faixa 1–168). Contém o relatório HTML de compliance selado com SHA-256, `bundle.json` (schema `wheasentinel.evidence-bundle/1`, status `COMPLIANT` ou `ATTENTION_REQUIRED`, identidade do sistema, limiares, contagem de eventos), o recorte de telemetria, o histórico por minuto, os logs de eventos diários, o log System filtrado (`event_log.xml`), a lista de PCIe ignorados e o manifesto `SHA256SUMS.txt`. O SHA-256 do próprio ZIP é exibido, registrado no log e salvo em um arquivo `.zip.sha256`. É evidência de integridade (detecta alteração dos arquivos); não é assinatura criptográfica nem certificação.

## O que é coletado e o que é enviado
- **Tudo roda localmente.** Sem conta, nuvem, analytics, envio de falhas ou verificação automática de atualização. Os arquivos ficam em `C:\tmp` e na pasta de instalação.
- **Nada sai da máquina a menos que você ative.** O webhook JSON e o syslog UDP opcionais (`[Fleet]`) vêm **desativados** e só disparam em alertas; o destino é seu. O conteúdo traz origem, versão, nome do computador, horário, tipo de evento, severidade, ID do hardware, resumo e quatro temperaturas. O syslog UDP não é criptografado; use `https://` no webhook fora de redes confiáveis.
- O **instalador** pode baixar o setup do PawnIO da release pública `namazso/PawnIO.Setup` no GitHub se o driver não existir.
- Pacotes e logs podem conter o nome do computador, identificadores de hardware e texto de eventos do Windows: revise antes de compartilhar. Os arquivos não são criptografados.
- Detalhes: [docs/pt-BR/PRIVACIDADE.md](PRIVACIDADE.md).

## Licença e avisos de terceiros
- **Apache License 2.0** ([LICENSE](../../LICENSE), [NOTICE](../../NOTICE)).
- Terceiros ([THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md)): `PawnIOLib.dll` e os módulos `IntelMSR.bin` / `RyzenSMU.bin` (namazso, LGPL-2.1-or-later, sem modificação, arquivos separados); driver de kernel PawnIO (GPL-2.0-or-later, **não** redistribuído; instalado pelo próprio setup); AMD ADL / NVIDIA NVML (carregados do driver de GPU instalado, não redistribuídos); runtime MinGW-w64 / GCC linkado estaticamente (GCC Runtime Library Exception).
- O ícone e as imagens são geradas por IA. A parte AMX dos `.bin` foi recompilada das fontes upstream e é idêntica byte a byte; o cabeçalho de assinatura não pôde ser comparado com o hash da release oficial.

## Segurança
Reporte vulnerabilidades em particular pelo GitHub: **Security → Report a vulnerability** no repositório ([SECURITY.md](../../SECURITY.md)). Não abra issues públicas com detalhes de exploração. O programa roda elevado e usa o driver de terceiros PawnIO; problemas no PawnIO pertencem ao projeto dele. Toda release publica `SHA256SUMS.txt`.

## Limites a conhecer
Somente Windows; exige Administrador; temperaturas da CPU dependem do PawnIO (sem ele o app mostra `Sensors: Partial`); a cobertura de hardware se limita ao que o mantenedor testou (veja o README); sem garantia (Apache-2.0).

Respostas para revisão de segurança (procedência, controles do repositório, limitações): [DUE-DILIGENCE-PARCEIROS.md](DUE-DILIGENCE-PARCEIROS.md).

Projeto: https://github.com/vhpontes/WheaSentinel
