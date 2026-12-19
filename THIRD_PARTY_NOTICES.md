# Third-Party Notices / Avisos de Terceiros

WheaSentinel itself is licensed under the **Apache License 2.0** ([LICENSE](LICENSE), [NOTICE](NOTICE)). This file lists third-party components that are redistributed with it or used at run time, and the licence of each. / O WheaSentinel é licenciado sob a **Apache License 2.0**. Este arquivo lista os componentes de terceiros redistribuídos junto ou usados em execução, e a licença de cada um.

| Component | Where it appears | Author | Licence | Source |
| :--- | :--- | :--- | :--- | :--- |
| `PawnIOLib.dll` | Release assets (installer, portable ZIP); loaded with `LoadLibraryW` | namazso | LGPL-2.1-or-later | https://github.com/namazso/PawnIO (`PawnIOLib/`) |
| `IntelMSR.bin`, `RyzenSMU.bin` | Repository root, release assets; loaded by PawnIO | namazso | LGPL-2.1-or-later (provenance verified, see below) | https://github.com/namazso/PawnIO.Modules (`IntelMSR.p`, `RyzenSMU.p`) |
| PawnIO kernel driver | **Not redistributed.** The installer downloads the official PawnIO setup from the PawnIO.Setup GitHub release when the driver is missing | namazso | GPL-2.0-or-later (with linking exceptions stated in its README) | https://github.com/namazso/PawnIO, https://pawnio.eu |
| AMD ADL (`atiadlxx.dll`), NVIDIA NVML (`nvml.dll`) | **Not redistributed.** Loaded dynamically from the installed GPU driver | AMD / NVIDIA | Vendor driver licences | n/a |
| MinGW-w64 / GCC runtime (`libgcc`, `libstdc++`), winpthreads | Statically linked into the executables | GNU / MinGW-w64 projects | GPL-3.0-or-later with the **GCC Runtime Library Exception**; MinGW-w64 runtime: ZPL / public domain; winpthreads: MIT-style | https://gcc.gnu.org, https://www.mingw-w64.org |

## How the LGPL components are used / Uso dos componentes LGPL
`PawnIOLib.dll` and the two `.bin` modules are **unmodified** upstream binaries, used as separate files (the DLL is loaded dynamically, the modules are data passed to PawnIO). They are not combined into `WheaSentinel.exe`, so users can replace them with their own builds of the same upstream sources. The LGPL-2.1 text is in [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) and is shipped in the portable ZIP. The corresponding source is available at the repositories above (see `PawnIOLib/` and the `.p` module sources); on written request to the maintainer, WheaSentinel will also point to the exact upstream commit used for a given release.

`PawnIOLib.dll`, `IntelMSR.bin` e `RyzenSMU.bin` são binários originais **sem modificação**, usados como arquivos separados (a DLL é carregada dinamicamente e os módulos são dados entregues ao PawnIO). Não são incorporados ao `WheaSentinel.exe`, portanto podem ser substituídos por builds próprios das mesmas fontes. O texto da LGPL-2.1 está em [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) e vai no ZIP portátil. O código-fonte correspondente está nos repositórios acima.

## Provenance of the `.bin` modules (verified) / Procedência dos módulos `.bin` (verificada)
Checked on 2026-12-19. Each `.bin` is a **516-byte signature header** (the signature PawnIO requires before it loads a module) followed by the compiled Pawn (AMX) module. The AMX part was rebuilt from the upstream sources `IntelMSR.p` and `RyzenSMU.p` of [namazso/PawnIO.Modules](https://github.com/namazso/PawnIO.Modules) at commit `b232c3aa73273dd5c5674a31719f309569a6ff15` (2026-12-02; the last commit that changed either file), using the Pawn compiler 4.1.7152 and the flags of the upstream CI (`pawncc <module>.p -iinclude -C64 '-;+' '-(+' -p`). The rebuilt modules are **byte-for-byte identical** to the AMX part of the shipped files (bytes 516 onward). The 516-byte signature header cannot be reproduced (it is made with the author's private key); it is not checked here, but PawnIO only loads correctly signed modules and the files load on a real machine, so they are the official signed builds. The official release assets could not be downloaded in that environment, so the complete files were not compared with the release hash.

| File | SHA-256 (as shipped) | SHA-256 of the AMX part (rebuilt from source) |
| :--- | :--- | :--- |
| `IntelMSR.bin` | `30a5a302283de1e080dfee99e686eca91d7e53e911095cb91a320fb961f1ce12` | `54a3b56091cf5e5ad1d2dda6c4276d48cf3524b3ac5c062767d70bfbd027e81d` |
| `RyzenSMU.bin` | `301d9ca397108e09f31bfbd5ac4c9bb4f352a5de68532c32db3ba7ddcde93450` | `da48969c029c9b4f5af2b395d1538bc3da743e36d13fa033985bd50757c4fcbf` |

Verificado em 2026-12-19. Cada `.bin` é um **cabeçalho de assinatura de 516 bytes** (a assinatura que o PawnIO exige para carregar um módulo) seguido do módulo Pawn (AMX) compilado. A parte AMX foi recompilada a partir das fontes `IntelMSR.p` e `RyzenSMU.p` do [namazso/PawnIO.Modules](https://github.com/namazso/PawnIO.Modules) no commit `b232c3aa73273dd5c5674a31719f309569a6ff15` (2026-12-02; último commit que alterou qualquer um dos dois), com o compilador Pawn 4.1.7152 e as flags do CI do upstream. Os módulos recompilados são **idênticos byte a byte** à parte AMX dos arquivos distribuídos (do byte 516 em diante). O cabeçalho de assinatura não é reproduzível (usa a chave privada do autor) e não foi validado aqui, mas o PawnIO só carrega módulos corretamente assinados e os arquivos carregam em máquina real, logo são os builds oficiais assinados. Os arquivos completos não foram comparados com o hash da release oficial, pois a release não pôde ser baixada naquele ambiente.

## The PawnIO driver / O driver PawnIO
The driver is a separate program installed by its own setup and reached only through the PawnIO user-mode library; WheaSentinel does not copy, link or ship driver code. / O driver é um programa separado, instalado pelo próprio setup e acessado apenas pela biblioteca em modo usuário; o WheaSentinel não copia, não linka e não distribui código do driver.

## Other assets / Outros recursos
The application icon (`WheaSentinel.ico`) and the screenshots / images in `docs/images/` were **generated with AI tools** and are dedicated to this project under the Apache-2.0 licence, to the extent any rights exist. In some jurisdictions purely AI-generated material may not be protected by copyright, so no exclusive rights are claimed over it beyond what the law grants. They contain no third-party stock assets known to the maintainer.

O ícone do aplicativo (`WheaSentinel.ico`) e as imagens / capturas em `docs/images/` foram **geradas com ferramentas de IA** e são dedicados a este projeto sob a licença Apache-2.0, na medida em que existam direitos. Em algumas jurisdições o material gerado puramente por IA pode não ter proteção de direito autoral, portanto não se reivindicam direitos exclusivos além do que a lei conceder.
