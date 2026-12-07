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

Builds and releases are automated by `.github/workflows/build.yml`. Every push and pull request compiles `WheaSentinel.exe` and the installer and keeps them as an Actions artifact.

1. **Update the code** and the version strings in `WheaSentinel.cpp`, `installer.cpp` and `installer.manifest`, then build and test on Windows (elevated):
   ```powershell
   Stop-Process -Name "WheaSentinel" -Force -ErrorAction SilentlyContinue
   windres WheaSentinel.rc -O coff -o WheaSentinel.res
   g++ -O2 -std=c++17 -finput-charset=UTF-8 -mwindows -municode WheaSentinel.cpp WheaSentinel.res -o WheaSentinel.exe `
       -luser32 -lgdi32 -ldxgi -lpdh -lwevtapi -lshell32 -lcomctl32 -ladvapi32 -lbcrypt -lwinhttp -lws2_32 `
       -static-libgcc -static-libstdc++
   ```
2. **Record the change** at the top of `CHANGELOG.md` under `## [vX.Y.Z] - YYYY-MM-DD` and update README, ROADMAP and ADRs in EN and PT-BR.
3. **Commit (code first, docs after), open a PR and merge into `main`.**
4. **Create and push the tag:**
   ```powershell
   git pull origin main
   git tag -a vX.Y.Z -m "vX.Y.Z"
   git push origin vX.Y.Z
   ```
5. **GitHub Actions publishes the release:** it checks that `X.Y.Z` appears in `WheaSentinel.cpp`, `installer.cpp` and as `[vX.Y.Z]` in `CHANGELOG.md` (and stops before publishing otherwise), builds, produces `WheaSentinel_Setup_vX.Y.Z.exe`, `WheaSentinel_Portable_vX.Y.Z.zip` and `SHA256SUMS.txt`, and uses the version's CHANGELOG section as release notes. `PawnIOLib.dll` is taken from the latest published release.
