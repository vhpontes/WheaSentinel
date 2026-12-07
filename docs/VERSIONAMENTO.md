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

Sempre que uma melhoria do `BACKLOG.md` for implementada:

1. **Atualizar o código-fonte** (`WheaSentinel.cpp`) e recompilar o binário:
   ```powershell
   Stop-Process -Name "WheaSentinel" -Force -ErrorAction SilentlyContinue
   g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe `
       -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 `
       -static-libgcc -static-libstdc++
   Start-Process ".\WheaSentinel.exe"
   ```
2. **Registrar a alteração** no topo do `CHANGELOG.md` com a nova versão e data, e marcar o item correspondente como concluído no `BACKLOG.md`.
3. **Atualizar a badge de versão** no `README.md`.
4. **Criar o commit e a tag Git:**
   ```powershell
   git add .
   git commit -m "chore(release): v1.1.0"
   git tag -a v1.1.0 -m "Versão 1.1.0"
   git push origin main --tags
   ```
5. **Publicar o binário no GitHub Releases** (o `.exe` não é versionado no Git):
   ```powershell
   gh release create v1.1.0 .\WheaSentinel.exe --title "v1.1.0" --notes-file docs/CHANGELOG.md
   ```

