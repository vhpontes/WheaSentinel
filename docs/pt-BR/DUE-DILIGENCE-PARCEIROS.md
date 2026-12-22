# WheaSentinel — Due Diligence para Parceiros

> English: [docs/PARTNER-DUE-DILIGENCE.md](../PARTNER-DUE-DILIGENCE.md) · Resumo: [RESUMO-PARCEIROS.md](RESUMO-PARCEIROS.md)

Respostas às perguntas que revisões de segurança, compliance e compras costumam fazer. Descreve o repositório e a release **v2.4.0** em 2026-12-19. Cada afirmação se apoia em um arquivo deste repositório, nos workflows de CI ou nas configurações do GitHub citadas ao lado; o que não existe aparece como **Não disponível**. O código e os documentos linkados são a referência. É uma autoavaliação de um único mantenedor, não uma auditoria nem uma certificação.

**Legenda:** ✅ disponível · 🟡 parcial / com ressalva · ❌ não disponível

## 1. Identificação do projeto
| Item | Resposta |
| :--- | :--- |
| Produto | Ferramenta local de diagnóstico para Windows 10/11 x64 (WHEA / PCIe, temperaturas, log de eventos, pacote de evidências) |
| Mantenedor | Único: Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) |
| Repositório | https://github.com/vhpontes/WheaSentinel (público) |
| Titularidade do repositório | ✅ Repositório individual: pertence à conta pessoal `vhpontes` no GitHub (tipo User, não organização), não é fork e é um repositório único e independente deste projeto. Não pertence a uma organização; se algum programa exigir repositório de organização, seria uma transferência, que não foi feita |
| Linguagem / build | C++17, Win32; MinGW-w64 (MSYS2 UCRT64) no GitHub Actions |
| Última release | v2.4.0 (2026-12-19) |

## 2. Licença e terceiros
| Pergunta | Resposta |
| :--- | :--- |
| Licença do projeto | ✅ Apache-2.0 ([LICENSE](../../LICENSE), [NOTICE](../../NOTICE)) |
| Inventário de terceiros | ✅ [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) |
| Código de terceiros redistribuído | `PawnIOLib.dll`, `IntelMSR.bin`, `RyzenSMU.bin` (namazso, LGPL-2.1-or-later, sem modificação, arquivos separados; texto em [licenses/LGPL-2.1.txt](../../licenses/LGPL-2.1.txt)); runtime GCC / MinGW-w64 linkado estaticamente (GCC Runtime Library Exception) |
| Não redistribuído | Driver de kernel PawnIO (GPL-2.0-or-later, instalado pelo próprio setup); AMD ADL e NVIDIA NVML (carregados do driver de GPU instalado) |
| Copyleft no executável distribuído | As partes LGPL são arquivos separados, não linkados ao `WheaSentinel.exe`. A leitura jurídica cabe ao seu advogado |
| Recursos gerados por IA | Ícone e imagens de `docs/images/` são gerados por IA (declarado em THIRD_PARTY_NOTICES.md) |
| Procedência dos módulos `.bin` | 🟡 A parte compilada (do byte 516 em diante) foi recompilada das fontes upstream e é idêntica byte a byte. O cabeçalho de assinatura de 516 bytes não pôde ser comparado com o hash da release oficial |
| Manifestos de dependência (npm, pip, …) | Não se aplica: não há gerenciador de pacotes; as únicas dependências são os arquivos acima e as bibliotecas do sistema |

## 3. Procedência e integridade dos binários
| Pergunta | Resposta |
| :--- | :--- |
| Origem dos binários | ✅ Compilados apenas pelo [`build.yml`](../../.github/workflows/build.yml) em `windows-latest` (hospedado pelo GitHub); as releases são publicadas por esse workflow quando uma tag `v*` é enviada |
| Checksums | ✅ `SHA256SUMS.txt` é um asset da release e é repetido nas notas (publicado desde a v2.0.2) |
| Assets da release (v2.4.0) | `WheaSentinel.exe`, `WheaSentinel_Setup_v2.4.0.exe`, `WheaSentinel_Portable_v2.4.0.zip`, `PawnIOLib.dll`, `IntelMSR.bin`, `RyzenSMU.bin`, `SHA256SUMS.txt` |
| Verificação de linkagem estática | ✅ O CI reprova o build se um executável importar DLLs do runtime MinGW |
| Verificação de versão | ✅ Em tag, o CI reprova se a versão faltar em `WheaSentinel.cpp`, `installer.cpp` ou `CHANGELOG.md` |
| SBOM (CycloneDX 1.5) | 🟡 Gerado pelo CI e publicado nas **releases com tag posteriores à v2.4.0**. A release v2.4.0 **não** tem asset de SBOM |
| Proveniência de build / atestações de SBOM | 🟡 Configuradas no CI para tags (`actions/attest-build-provenance`, `actions/attest-sbom`). O workflow da v2.4.0 não as continha, então **a v2.4.0 não tem atestação**; valem a partir da próxima tag |
| Assinatura de código (Authenticode) | ❌ Não disponível. Executáveis e instalador **não são assinados**; o SmartScreen do Windows pode avisar. Assinar é item futuro e tem custo |
| Builds reprodutíveis | ❌ Não disponível / não verificado |
| `PawnIOLib.dll` | Não está no repositório; o CI a pega da release publicada anterior (sem checagem de hash contra o upstream) |

Verificar um download: compare `Get-FileHash <arquivo> -Algorithm SHA256` com o `SHA256SUMS.txt` ([README](../../README.pt-BR.md)). Para uma release com atestações: `gh attestation verify <arquivo> --repo vhpontes/WheaSentinel`.

## 4. Controles do repositório e da release
| Controle | Situação |
| :--- | :--- |
| Ruleset `protect_main` (ativo, sem bypass) | ✅ Bloqueia exclusão e push não fast-forward no `main`; exige pull request; exige o check `build-windows` |
| Aprovações obrigatórias | ❌ 0 (o único mantenedor pode mesclar o próprio PR). Existe CODEOWNERS ([.github/CODEOWNERS](../../.github/CODEOWNERS)), mas a revisão do code owner não é obrigatória |
| Checks atualizados com o `main` | ❌ Não exigido (`strict` desligado) |
| CI | ✅ `build-windows` em todo PR para `main` e em pushes para `main` e tags |
| CodeQL (C/C++) | ✅ [`codeql.yml`](../../.github/workflows/codeql.yml): em PRs, pushes no `main` e semanalmente. 🟡 Compila com cross compiler MinGW no Linux; não é check obrigatório |
| Dependabot | ✅ Atualizações de segurança ativas; atualizações de versão configuradas só para GitHub Actions ([dependabot.yml](../../.github/dependabot.yml)) |
| Secret scanning e push protection | ✅ Ativos |
| Reporte privado de vulnerabilidades | ✅ Ativo |
| Testes automatizados / unitários | ❌ Não disponível. O CI compila e checa os binários; o comportamento é testado manualmente no Windows |
| Commits assinados | ❌ Não exigido |
| Autenticação em dois fatores do mantenedor | Não verificável pelo repositório |

## 5. Coleta e saída de dados
Consistente com [PRIVACIDADE.md](PRIVACIDADE.md), que é a referência detalhada.
- ✅ Roda localmente: sem conta, serviço em nuvem, analytics, envio de falhas ou verificação automática de atualização.
- ✅ A saída de rede vem desligada. O webhook JSON e o syslog UDP opcionais (`[Fleet]`, `EnableWebhook=0`, `EnableSyslog=0`) enviam um payload de alerta (origem, versão, nome do computador, data/hora, tipo de evento, severidade, ID do hardware, resumo, quatro temperaturas) somente ao destino que você configurar. O syslog UDP não é criptografado nem autenticado.
- 🟡 O instalador pode baixar o setup do PawnIO da release pública `namazso/PawnIO.Setup` (via `api.github.com`) se o driver não estiver instalado.
- Os arquivos ficam localmente em `C:\tmp` e na pasta de instalação, sem criptografia. Podem conter o nome do computador, identificadores de hardware e texto de eventos do Windows.
- ❌ Sem acordo de processamento de dados, compromisso de retenção ou certificação regulatória (SOC 2, ISO 27001 etc.). A retenção dos logs é configurável (padrão 30 dias).
- Privilégios: roda como Administrador e registra a tarefa agendada `WheaSentinel_AutoStart` (instalador); usa o driver de kernel assinado de terceiros PawnIO para os sensores da CPU.

## 6. Reporte de vulnerabilidades e suporte
| Item | Resposta |
| :--- | :--- |
| Canal | ✅ Reporte privado de vulnerabilidades do GitHub ([SECURITY.md](../../SECURITY.md)) |
| Prazo de resposta / SLA | ❌ Não disponível. Suporte no melhor esforço por um mantenedor ([SUPPORT.md](../../SUPPORT.md)) |
| Security advisories / histórico de CVE | Nenhum publicado |
| Versões suportadas | Só a última release recebe correções |
| Versionamento | SemVer + Conventional Commits ([VERSIONAMENTO.md](../VERSIONAMENTO.md)); mudanças no [CHANGELOG.md](../../CHANGELOG.md); decisões em `docs/pt-BR/adr/` |
| Roadmap | [ROADMAP.pt-BR.md](../../ROADMAP.pt-BR.md) |

## 7. Limitações conhecidas
- Executáveis não assinados (seção 3); sem SBOM nem atestação na v2.4.0.
- A v2.4.0 (pacote de evidências, log diário de eventos) é compilada e publicada pelo CI, mas o teste de ponta a ponta em um PC Windows limpo **ainda está pendente** (itens abertos no [ROADMAP](../../ROADMAP.pt-BR.md)).
- Cobertura de hardware: a única configuração na tabela de testados do README é CPU Intel híbrida com GPU AMD Radeon e NVMe no Windows 11. Outros hardwares (sensores de CPU AMD Ryzen, NVIDIA NVML, outros discos) não constam da tabela, logo não são listados como validados.
- O throttling da CPU AMD Ryzen não é detectado (só Intel PROCHOT).
- Somente Windows 10/11 x64; exige Administrador; temperaturas da CPU dependem do PawnIO (senão `Sensors: Partial`).
- O SHA-256 do pacote de evidências detecta adulteração; não é assinatura criptográfica nem certificação.
- Projeto de um único mantenedor; sem garantia (Apache-2.0).
