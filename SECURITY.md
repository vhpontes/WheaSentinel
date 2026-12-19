# Security Policy / Política de Segurança

## English
**Supported version:** the latest release on the [Releases page](https://github.com/vhpontes/WheaSentinel/releases/latest). Older versions get no fixes.

**Reporting a vulnerability:** please do not open a public issue with exploit details. Use GitHub's private reporting (**Security → Report a vulnerability** on this repository) if it is available; otherwise open an issue that only says you have a security report, and the maintainer will arrange a private channel.

**Scope notes**
- WheaSentinel runs elevated and uses the third-party signed **PawnIO** kernel driver for CPU sensors. Issues in PawnIO itself belong to its [own project](https://github.com/namazso/PawnIO.Setup).
- The program makes no network connection by default. Optional webhook / UDP syslog forwarding is described in [docs/PRIVACY.md](docs/PRIVACY.md).
- Verify downloads against `SHA256SUMS.txt` published with every release.

## Português
**Versão suportada:** a última release na [página de Releases](https://github.com/vhpontes/WheaSentinel/releases/latest). Versões antigas não recebem correções.

**Como reportar uma vulnerabilidade:** não abra uma issue pública com detalhes de exploração. Use o reporte privado do GitHub (**Security → Report a vulnerability** neste repositório) se estiver disponível; caso contrário, abra uma issue informando apenas que há um reporte de segurança, e o mantenedor combinará um canal privado.

**Observações de escopo**
- O WheaSentinel roda elevado e usa o driver de kernel assinado de terceiros **PawnIO** para os sensores da CPU. Problemas no próprio PawnIO pertencem ao [projeto dele](https://github.com/namazso/PawnIO.Setup).
- Por padrão o programa não faz nenhuma conexão de rede. O encaminhamento opcional por webhook / syslog UDP está descrito em [docs/pt-BR/PRIVACIDADE.md](docs/pt-BR/PRIVACIDADE.md).
- Confira os downloads com o `SHA256SUMS.txt` publicado em cada release.
