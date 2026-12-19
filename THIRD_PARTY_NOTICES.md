# Third-Party Notices / Avisos de Terceiros

WheaSentinel itself is licensed under the **Apache License 2.0** ([LICENSE](LICENSE), [NOTICE](NOTICE)). This file lists third-party components that are redistributed with it or used at run time, and the licence of each. / O WheaSentinel é licenciado sob a **Apache License 2.0**. Este arquivo lista os componentes de terceiros redistribuídos junto ou usados em execução, e a licença de cada um.

| Component | Where it appears | Author | Licence | Source |
| :--- | :--- | :--- | :--- | :--- |
| `PawnIOLib.dll` | Release assets (installer, portable ZIP); loaded with `LoadLibraryW` | namazso | LGPL-2.1-or-later | https://github.com/namazso/PawnIO (`PawnIOLib/`) |
| `IntelMSR.bin`, `RyzenSMU.bin` | Repository root, release assets; loaded by PawnIO | namazso | LGPL-2.1-or-later (**origin to be confirmed**, see below) | https://github.com/namazso/PawnIO.Modules (`IntelMSR.p`, `RyzenSMU.p`) |
| PawnIO kernel driver | **Not redistributed.** The installer downloads the official PawnIO setup from the PawnIO.Setup GitHub release when the driver is missing | namazso | GPL-2.0-or-later (with linking exceptions stated in its README) | https://github.com/namazso/PawnIO, https://pawnio.eu |
| AMD ADL (`atiadlxx.dll`), NVIDIA NVML (`nvml.dll`) | **Not redistributed.** Loaded dynamically from the installed GPU driver | AMD / NVIDIA | Vendor driver licences | n/a |
| MinGW-w64 / GCC runtime (`libgcc`, `libstdc++`), winpthreads | Statically linked into the executables | GNU / MinGW-w64 projects | GPL-3.0-or-later with the **GCC Runtime Library Exception**; MinGW-w64 runtime: ZPL / public domain; winpthreads: MIT-style | https://gcc.gnu.org, https://www.mingw-w64.org |

## How the LGPL components are used / Uso dos componentes LGPL
`PawnIOLib.dll` and the two `.bin` modules are **unmodified** upstream binaries, used as separate files (the DLL is loaded dynamically, the modules are data passed to PawnIO). They are not combined into `WheaSentinel.exe`, so users can replace them with their own builds of the same upstream sources. The LGPL-2.1 text is in [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) and is shipped in the portable ZIP. The corresponding source is available at the repositories above (see `PawnIOLib/` and the `.p` module sources); on written request to the maintainer, WheaSentinel will also point to the exact upstream commit used for a given release.

`PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` são binários originais **sem modificação**, usados como arquivos separados (a DLL é carregada dinamicamente e os módulos são dados entregues ao PawnIO). Não são incorporados ao `WheaSentinel.exe`, portanto podem ser substituídos por builds próprios das mesmas fontes. O texto da LGPL-2.1 está em [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) e vai no ZIP portátil. O código-fonte correspondente está nos repositórios acima.

## Provenance of the `.bin` modules (to be confirmed) / Procedência dos módulos `.bin` (a confirmar)
The maintainer believes `IntelMSR.bin` and `RyzenSMU.bin` were obtained from PawnIO, but has not kept a record of the exact download. What was checked (2026-12-19): both files are compiled Pawn (AMX) modules whose exported entry points (`ioctl_read_msr` / `ioctl_write_msr`; `ioctl_get_code_name`, `ioctl_read_pm_table`, `ioctl_send_smu_command`, ...) match the upstream sources `IntelMSR.p` and `RyzenSMU.p` in PawnIO.Modules. The official release assets could not be downloaded in that environment, so **no hash comparison with the official artifacts has been done**. The files are therefore described as "obtained from PawnIO, origin to be confirmed", and the LGPL-2.1 treatment above is applied on that basis. SHA-256 as shipped:

| File | SHA-256 |
| :--- | :--- |
| `IntelMSR.bin` | `30a5a302283de1e080dfee99e686eca91d7e53e911095cb91a320fb961f1ce12` |
| `RyzenSMU.bin` | `301d9ca397108e09f31bfbd5ac4c9bb4f352a5de68532c32db3ba7ddcde93450` |

O mantenedor acredita que `IntelMSR.bin` e `RyzenSMU.bin` vieram do PawnIO, mas não guardou registro do download exato. Verificado em 2026-12-19: ambos são módulos Pawn (AMX) compilados cujos pontos de entrada exportados coincidem com as fontes `IntelMSR.p` e `RyzenSMU.p` do PawnIO.Modules. Os artefatos oficiais da release não puderam ser baixados naquele ambiente, então **não houve comparação de hash com os oficiais**. Os arquivos são descritos como "obtidos do PawnIO, origem a confirmar". Para fechar a pendência, compare os hashes acima com os módulos da release oficial do PawnIO.Modules.

## The PawnIO driver / O driver PawnIO
The driver is a separate program installed by its own setup and reached only through the PawnIO user-mode library; WheaSentinel does not copy, link or ship driver code. / O driver é um programa separado, instalado pelo próprio setup e acessado apenas pela biblioteca em modo usuário; o WheaSentinel não copia, não linka e não distribui código do driver.

## Other assets / Outros recursos
The application icon (`WheaSentinel.ico`) and the screenshots / images in `docs/images/` were **generated with AI tools** and are dedicated to this project under the Apache-2.0 licence, to the extent any rights exist. In some jurisdictions purely AI-generated material may not be protected by copyright, so no exclusive rights are claimed over it beyond what the law grants. They contain no third-party stock assets known to the maintainer.

O ícone do aplicativo (`WheaSentinel.ico`) e as imagens / capturas em `docs/images/` foram **geradas com ferramentas de IA** e são dedicados a este projeto sob a licença Apache-2.0, na medida em que existam direitos. Em algumas jurisdições o material gerado puramente por IA pode não ter proteção de direito autoral, portanto não se reivindicam direitos exclusivos além do que a lei conceder.
