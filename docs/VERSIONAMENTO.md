# Política de Versionamento e Fluxo de Release

O projeto **WheaSentinel** adota o **Versionamento Semântico ([SemVer 2.0.0](https://semver.org/lang/pt-BR/))** combinado com o padrão **[Conventional Commits](https://www.conventionalcommits.org/pt-br/)**.

---

## 1. Formato da Versão (`MAJOR.MINOR.PATCH`)

Dado um número de versão **`X.Y.Z`**:

* **`MAJOR` (`X`):** Mudanças estruturais incompatíveis ou reescritas de arquitetura (ex.: migração de PowerShell/WPF `0.x` para C++17 Win32 nativo `1.0.0`).
* **`MINOR` (`Y`):** Adição de novas funcionalidades mantendo compatibilidade com a configuração atual (ex.: suporte a `config.ini`, ícone no *System Tray*, novas métricas).
* **`PATCH` (`Z`):** Correções de bugs, ajustes de parsing, melhorias de desempenho ou atualizações de documentação sem alteração de funcionalidade (ex.: `1.0.1` — correção da extração JSON para a Radeon 550).

---

## 2. Convenção de Commits

Todas as alterações enviadas ao repositório devem seguir o prefixo semântico:

| Prefixo | Finalidade | Exemplo |
| :--- | :--- | :--- |
| `feat:` | Nova funcionalidade no código C++ | `feat: adiciona suporte a arquivo config.ini` |
| `fix:` | Correção de bug ou leitura de sensor | `fix: delimita bloco JSON por SensorId na Radeon 550` |
| `perf:` | Otimização de CPU, RAM ou renderização GDI | `perf: reduz alocações no parser WinHTTP` |
| `docs:` | Atualização de README, Arquitetura, Backlog ou Changelog | `docs: adiciona BACKLOG.md e guia de versionamento` |
| `build:` | Alterações nas flags do compilador `g++` ou scripts de build | `build: adiciona flag -municode para linkagem UCRT64` |

---

## 3. Checklist para Publicação de Nova Versão

O build e a publicação são automáticos (`.github/workflows/build.yml`). Cada push e cada PR compilam o `WheaSentinel.exe` e o instalador e guardam os arquivos como artefato do Actions.

1. **Atualizar o código** e as strings de versão em `WheaSentinel.cpp`, `installer.cpp` e `installer.manifest`, compilar e testar no Windows (como Administrador):
   ```powershell
   Stop-Process -Name "WheaSentinel" -Force -ErrorAction SilentlyContinue
   windres WheaSentinel.rc -O coff -o WheaSentinel.res
   g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe `
       -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 `
       -static-libgcc -static-libstdc++
   ```
2. **Registrar a alteração** no topo do `CHANGELOG.md` com o cabeçalho `## [vX.Y.Z] - AAAA-MM-DD` e atualizar README, ROADMAP e ADRs em EN e PT-BR.
3. **Commit (código primeiro, documentação depois), PR e merge no `main`.**
4. **Criar e enviar a tag:**
   ```powershell
   git pull origin main
   git tag -a vX.Y.Z -m "vX.Y.Z"
   git push origin vX.Y.Z
   ```
5. **O GitHub Actions publica o Release sozinho:** confere se `X.Y.Z` aparece no `WheaSentinel.cpp`, no `installer.cpp` e como `[vX.Y.Z]` no `CHANGELOG.md` (senão para antes de publicar), compila, gera `WheaSentinel_Setup_vX.Y.Z.exe`, `WheaSentinel_Portable_vX.Y.Z.zip` e `SHA256SUMS.txt`, e usa a seção da versão no CHANGELOG como notas do release. O `PawnIOLib.dll` é baixado do último release publicado.
