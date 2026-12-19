# Third-Party Notices / Avisos de Terceiros

WheaSentinel itself is licensed under the **Apache License 2.0** ([LICENSE](LICENSE), [NOTICE](NOTICE)). This file lists third-party components that are redistributed with it or used at run time, and the licence of each. / O WheaSentinel é licenciado sob a **Apache License 2.0**. Este arquivo lista os componentes de terceiros redistribuídos junto ou usados em execução, e a licença de cada um.

| Component | Where it appears | Author | Licence | Source |
| :--- | :--- | :--- | :--- | :--- |
| `PawnIOLib.dll` | Release assets (installer, portable ZIP); loaded with `LoadLibraryW` | namazso | LGPL-2.1-or-later | https://github.com/namazso/PawnIO (`PawnIOLib/`) |
| `IntelMSR.bin`, `RyzenSMU.bin` | Repository root, release assets; loaded by PawnIO | namazso | LGPL-2.1-or-later | https://github.com/namazso/PawnIO.Modules (`IntelMSR.p`, `RyzenSMU.p`) |
| PawnIO kernel driver | **Not redistributed.** The installer downloads the official PawnIO setup from the PawnIO.Setup GitHub release when the driver is missing | namazso | GPL-2.0-or-later (with linking exceptions stated in its README) | https://github.com/namazso/PawnIO, https://pawnio.eu |
| AMD ADL (`atiadlxx.dll`), NVIDIA NVML (`nvml.dll`) | **Not redistributed.** Loaded dynamically from the installed GPU driver | AMD / NVIDIA | Vendor driver licences | n/a |
| MinGW-w64 / GCC runtime (`libgcc`, `libstdc++`), winpthreads | Statically linked into the executables | GNU / MinGW-w64 projects | GPL-3.0-or-later with the **GCC Runtime Library Exception**; MinGW-w64 runtime: ZPL / public domain; winpthreads: MIT-style | https://gcc.gnu.org, https://www.mingw-w64.org |

## How the LGPL components are used / Uso dos componentes LGPL
`PawnIOLib.dll` and the two `.bin` modules are **unmodified** upstream binaries, used as separate files (the DLL is loaded dynamically, the modules are data passed to PawnIO). They are not combined into `WheaSentinel.exe`, so users can replace them with their own builds of the same upstream sources. The LGPL-2.1 text is in [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) and is shipped in the portable ZIP. The corresponding source is available at the repositories above (see `PawnIOLib/` and the `.p` module sources); on written request to the maintainer, WheaSentinel will also point to the exact upstream commit used for a given release.

`PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` são binários originais **sem modificação**, usados como arquivos separados (a DLL é carregada dinamicamente e os módulos são dados entregues ao PawnIO). Não são incorporados ao `WheaSentinel.exe`, portanto podem ser substituídos por builds próprios das mesmas fontes. O texto da LGPL-2.1 está em [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) e vai no ZIP portátil. O código-fonte correspondente está nos repositórios acima.

## The PawnIO driver / O driver PawnIO
The driver is a separate program installed by its own setup and reached only through the PawnIO user-mode library; WheaSentinel does not copy, link or ship driver code. / O driver é um programa separado, instalado pelo próprio setup e acessado apenas pela biblioteca em modo usuário; o WheaSentinel não copia, não linka e não distribui código do driver.

## Other assets / Outros recursos
The application icon (`WheaSentinel.ico`) and the screenshots in `docs/images/` are part of this project and covered by its Apache-2.0 licence.
