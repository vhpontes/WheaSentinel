# Versioning & Release Policy — WheaSentinel

## 1. Versioning Standard (`SemVer`)

`WheaSentinel` follows **Semantic Versioning 2.0.0** (`MAJOR.MINOR.PATCH`):

* **`MAJOR` (`X.0.0`):** Architectural overhauls, breaking changes to configuration formats, or minimum OS requirement changes.
* **`MINOR` (`1.X.0`):** Backward-compatible new features (e.g., external `config.ini` support, System Tray icon, CSV export).
* **`PATCH` (`1.0.X`):** Bug fixes, JSON parser adjustments, GDI rendering refinements, and documentation updates.

---

## 2. Commit Convention (`Conventional Commits`)

Every commit in the repository should follow the standardized prefix format:

* `feat:` New feature visible to the user (e.g., `feat: add system tray icon support`).
* `fix:` Bug fix or telemetry parsing fix (e.g., `fix: isolate JSON block per SensorId`).
* `docs:` Documentation updates (`README.md`, `ARQUITETURA.md`, `BACKLOG.md`, `CHANGELOG.md`).
* `refactor:` Internal C++ code restructuring without changing external behavior.
* `perf:` Performance, memory footprint, or GDI rendering optimizations.
* `chore:` Build flags, `.gitignore`, or repository maintenance updates.

---

## 3. Release Workflow

1. Update the version badge in `README.md` and record all changes under the new version header in `CHANGELOG.md`.
2. Recompile the release binary in **MSYS2 UCRT64** with `-O2` optimization and static runtime linking:
   ```powershell
   g++ -O2 -std=c++17 -mwindows -municode WheaSentinel.cpp -o WheaSentinel.exe `
       -luser32 -lgdi32 -lwinhttp -lpdh -lwevtapi -lshell32 -lcomctl32 `
       -static-libgcc -static-libstdc++
   ```
3. Commit the source code, updated binary, and documentation, then create an annotated Git tag:
   ```powershell
   git add -A
   git commit -m "chore(release): prepare v1.1.0"
   git tag -a v1.1.0 -m "Release v1.1.0"
   git push origin main --tags
   ```