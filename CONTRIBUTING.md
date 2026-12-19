# Contributing / Contribuindo

## English
Thanks for helping. WheaSentinel is a single-file C++17 / Win32 app (`WheaSentinel.cpp`) plus `installer.cpp`, built with MinGW-w64 (g++ / UCRT64).

**Before you start**
- Bugs and hardware reports: use the [issue forms](https://github.com/vhpontes/WheaSentinel/issues/new/choose). For a bigger change, open an issue first so we agree on the approach.
- Security problems: **do not** open an issue; follow [SECURITY.md](SECURITY.md).
- Be kind: see the [Code of Conduct](CODE_OF_CONDUCT.md).

**Build** (same flags as CI, see `.github/workflows/build.yml`)
```
g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 -static
```
The installer additionally needs `-lole32 -luuid`. `PawnIOLib.dll` is not in the repo; it comes from the latest release.

**Rules**
1. Branch from `main`, open a pull request to `main` (CI only runs on PRs to `main`). Never force-push a shared branch.
2. Commits follow [Conventional Commits](https://www.conventionalcommits.org/) and SemVer, see [docs/VERSIONAMENTO.md](docs/VERSIONAMENTO.md).
3. Code first, test on Windows, then docs. Behaviour changes need docs in **English and Portuguese** (README, ROADMAP, ADR in `docs/adr` and `docs/pt-BR/adr`, CHANGELOG).
4. Wide-string literals with non-ASCII characters use `\uXXXX` escapes; keep each file's line endings (`installer.cpp` is CRLF, `WheaSentinel.cpp` is LF).
5. New third-party code or binaries need an entry in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and a compatible licence.
6. Say what you tested and on which hardware. Sensor code that was not tested on real hardware must say so.

**Licence of contributions:** by submitting a contribution you agree it is licensed under the [Apache License 2.0](LICENSE) (section 5 of the licence).

## Português
Obrigado por ajudar. O WheaSentinel é um app C++17 / Win32 em arquivo único (`WheaSentinel.cpp`) mais o `installer.cpp`, compilado com MinGW-w64 (g++ / UCRT64).

**Antes de começar**
- Bugs e relatos de hardware: use os [formulários de issue](https://github.com/vhpontes/WheaSentinel/issues/new/choose). Para mudanças maiores, abra uma issue antes para alinharmos a abordagem.
- Problemas de segurança: **não** abra issue; siga o [SECURITY.md](SECURITY.md).
- Seja gentil: veja o [Código de Conduta](CODE_OF_CONDUCT.md).

**Compilar:** use o mesmo comando do bloco em inglês acima (flags do CI). O instalador também precisa de `-lole32 -luuid`. O `PawnIOLib.dll` não está no repositório; vem da última release.

**Regras**
1. Crie a branch a partir da `main` e abra o pull request para a `main` (o CI só roda em PRs para a `main`). Nunca faça force-push em branch compartilhada.
2. Commits seguem [Conventional Commits](https://www.conventionalcommits.org/pt-br/) e SemVer, veja [docs/VERSIONAMENTO.md](docs/VERSIONAMENTO.md).
3. Primeiro o código, teste no Windows, depois a documentação. Mudanças de comportamento exigem docs em **inglês e português** (README, ROADMAP, ADR em `docs/adr` e `docs/pt-BR/adr`, CHANGELOG).
4. Literais de string larga com caracteres não ASCII usam escapes `\uXXXX`; preserve o fim de linha de cada arquivo (`installer.cpp` é CRLF, `WheaSentinel.cpp` é LF).
5. Código ou binário de terceiros novo exige entrada em [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) e licença compatível.
6. Diga o que testou e em qual hardware. Código de sensor não testado em hardware real deve declarar isso.

**Licença das contribuições:** ao enviar uma contribuição você concorda que ela é licenciada sob a [Apache License 2.0](LICENSE) (seção 5 da licença).
