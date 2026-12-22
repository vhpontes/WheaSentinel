# WheaSentinel

[English](../../README.md) | [Português](../../README.pt-BR.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md) | [Русский](README.ru.md)

**Télémétrie matérielle autonome, audit de conformité PCIe AER et moniteur OSD pour Windows (C++17 / Win32).**

> Résumé traduit. La documentation complète et à jour se trouve dans [README.md](../../README.md) (anglais) et [README.pt-BR.md](../../README.pt-BR.md) (portugais).

## Ce que fait le programme
WheaSentinel lit la température du CPU (package et par cœur, cœurs hybrides Intel P/E et CCD AMD Ryzen), du GPU (AMD ADL / NVIDIA NVML) et des SSD NVMe (S.M.A.R.T.), et surveille en temps réel le journal d'événements Windows : **WHEA-Logger ID 17** (erreurs PCIe AER), `Kernel-Power` et `BugCheck`.

## Fonctions principales
- Graphiques sur 24 h sous chaque élément, fenêtre agrandie, seuil d'alerte et marqueurs WHEA / critique / PROCHOT.
- Fenêtre de **Paramètres** native (bouton `Config` ou menu de la zone de notification) qui écrit `config.ini`.
- Rapport de conformité HTML scellé en **SHA-256** et **dossier de preuves (ZIP)** avec `bundle.json` et `SHA256SUMS.txt`.
- Journal d'événements quotidien, mode OSD transparent (clic traversant), journal CSV continu et transfert vers une flotte (Webhook JSON / Syslog UDP).
- Interface et installateur en 8 langues. La langue se choisit avec le bouton en bas du panneau et est mémorisée dans le Registre ; au premier lancement, la langue de Windows est utilisée.

## Installation
1. Téléchargez **`WheaSentinel_Setup_v2.4.0.exe`** depuis [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) et lancez-le en administrateur. Il installe dans `C:\Program Files\WheaSentinel`, crée une tâche de démarrage élevée, des raccourcis et l'entrée dans *Applications installées*. Options : `/fr` (ou une autre langue : `/pt /en /es /de /zh /ja /ru`) et `/quiet`.
2. Désinstaller : *Applications installées*, le raccourci du menu Démarrer ou `uninstall.exe /uninstall [/quiet]`.
3. Lancez toujours **en administrateur** : sans élévation, les capteurs noyau et les NVMe ne sont pas lisibles.

## Problèmes courants
- *En attente du pilote...* : `PawnIOLib.dll`, `IntelMSR.bin` ou `RyzenSMU.bin` manquant, ou pilote PawnIO absent. Utilisez l'installateur.
- Pas de température GPU : mettez à jour le pilote graphique (`atiadlxx.dll` / `nvml.dll`).
- Pas de capteur NVMe : exécutez en administrateur ; certains ponts USB / RAID / Intel RST n'exposent pas la température.
- Alerte **WHEA PCIe (ID 17)** : ouvrez le rapport de conformité ; il indique le périphérique `VEN_XXXX&DEV_YYYY`. Réinsérez la carte, testez un autre slot, mettez à jour BIOS et pilotes.

## Remarques
- Le rapport HTML, les en-têtes CSV, le journal d'événements et les messages de flotte restent volontairement en anglais (artefacts d'audit).
- Les traductions sont un brouillon automatique ; les corrections sont les bienvenues (Pull Request ou Issue).
- Licence Apache-2.0. Voir aussi : [ADR-015](../adr/ADR-015-multilanguage-ui-and-installer.md), [confidentialité](../PRIVACY.md), [sécurité](../../SECURITY.md).

*Développé par Victor Hugo Manata Pontes — M-Labs (Powered by MANATA).*
