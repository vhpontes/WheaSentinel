# WheaSentinel

[English](../../README.md) | [Português](../../README.pt-BR.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md) | [Русский](README.ru.md)

**Telemetría de hardware autónoma, auditoría de cumplimiento PCIe AER y monitor OSD para Windows (C++17 / Win32).**

> Resumen traducido. La documentación completa y vigente está en [README.md](../../README.md) (inglés) y [README.pt-BR.md](../../README.pt-BR.md) (portugués).

## Qué hace
WheaSentinel lee la temperatura de la CPU (paquete y por núcleo, híbridos Intel P/E y CCD de AMD Ryzen), de la GPU (AMD ADL / NVIDIA NVML) y de las unidades NVMe (S.M.A.R.T.), y vigila en tiempo real el registro de eventos de Windows: **WHEA-Logger ID 17** (errores PCIe AER), `Kernel-Power` y `BugCheck`.

## Funciones principales
- Gráficos de 24 h bajo cada elemento, con ventana ampliada, umbral de alerta y marcadores WHEA / críticos / PROCHOT.
- Ventana de **Configuración** nativa (botón `Config` o menú de la bandeja) que escribe `config.ini`.
- Informe de cumplimiento HTML sellado con **SHA-256** y **paquete de evidencias (ZIP)** con `bundle.json` y `SHA256SUMS.txt`.
- Registro de eventos diario, modo OSD transparente (click-through), registro CSV continuo y reenvío a flota (Webhook JSON / Syslog UDP).
- Interfaz e instalador en 8 idiomas. El idioma se elige en el botón del pie del panel y se guarda en el Registro; la primera vez se usa el idioma de Windows.

## Instalación
1. Descargue **`WheaSentinel_Setup_v2.4.0.exe`** de [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) y ejecútelo como administrador. Instala en `C:\Program Files\WheaSentinel`, crea una tarea de inicio elevada, accesos directos y la entrada en *Aplicaciones instaladas*. Parámetros: `/es` (u otro idioma: `/pt /en /fr /de /zh /ja /ru`) y `/quiet`.
2. Desinstalar: *Aplicaciones instaladas*, el acceso directo del menú Inicio o `uninstall.exe /uninstall [/quiet]`.
3. Ejecute siempre **como administrador**: sin elevación no se leen los sensores del kernel ni los NVMe.

## Problemas frecuentes
- *Esperando al controlador...*: falta `PawnIOLib.dll`, `IntelMSR.bin` o `RyzenSMU.bin`, o el controlador PawnIO. Use el instalador.
- Sin temperatura de GPU: actualice el controlador gráfico (`atiadlxx.dll` / `nvml.dll`).
- Sin sensor NVMe: ejecute como administrador; algunos puentes USB / RAID / Intel RST no exponen la temperatura.
- Alerta **WHEA PCIe (ID 17)**: abra el informe de cumplimiento; indica el dispositivo `VEN_XXXX&DEV_YYYY`. Reasiente la tarjeta, pruebe otra ranura y actualice BIOS y controladores.

## Notas
- El informe HTML, las cabeceras CSV, el registro de eventos y los mensajes de flota permanecen en inglés a propósito (artefactos de auditoría).
- Las traducciones son un borrador automático; las correcciones son bienvenidas (Pull Request o Issue).
- Licencia Apache-2.0. Más información: [ADR-015](../adr/ADR-015-multilanguage-ui-and-installer.md), [privacidad](../PRIVACY.md), [seguridad](../../SECURITY.md).

*Desarrollado por Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
