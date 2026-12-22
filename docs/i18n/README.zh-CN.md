# WheaSentinel

[English](../../README.md) | [Português](../../README.pt-BR.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md) | [Русский](README.ru.md)

**适用于 Windows 的自主硬件遥测、PCIe AER 合规审计与 OSD 监视器（C++17 / Win32）。**

> 本页为翻译摘要。完整且最新的文档见 [README.md](../../README.md)（英文）和 [README.pt-BR.md](../../README.pt-BR.md)（葡萄牙语）。

## 功能简介
WheaSentinel 读取 CPU（整体与每核心温度，支持 Intel 混合架构 P/E 核与 AMD Ryzen CCD）、GPU（AMD ADL / NVIDIA NVML）以及 NVMe 固态硬盘（S.M.A.R.T.）的温度，并实时监控 Windows 事件日志中的 **WHEA-Logger ID 17**（PCIe AER 错误）、`Kernel-Power` 和 `BugCheck`。

## 主要特性
- 每个监控项下方显示 24 小时图表，支持放大窗口、告警阈值线以及 WHEA / 严重事件 / PROCHOT 标记。
- 原生**设置**窗口（面板上的“设置”按钮或托盘菜单），写入 `config.ini`。
- 带 **SHA-256** 封印的 HTML 合规报告，以及包含 `bundle.json` 和 `SHA256SUMS.txt` 的**证据包（ZIP）**。
- 每日事件日志、透明 OSD 模式（点击穿透）、连续 CSV 记录，以及设备群转发（JSON Webhook / UDP Syslog）。
- 界面和安装程序支持 8 种语言。语言通过面板底部的按钮选择并保存到注册表；首次运行时使用 Windows 的语言。

## 安装
1. 从 [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) 下载 **`WheaSentinel_Setup_v2.4.0.exe`**，以管理员身份运行。它会安装到 `C:\Program Files\WheaSentinel`，创建提升权限的开机任务、快捷方式以及“已安装的应用”条目。参数：`/zh`（或其他语言：`/pt /en /es /fr /de /ja /ru`）和 `/quiet`。
2. 卸载：通过“已安装的应用”、开始菜单快捷方式，或 `uninstall.exe /uninstall [/quiet]`。
3. 请始终**以管理员身份**运行：没有提升权限就无法读取内核传感器和 NVMe。

## 常见问题
- *正在等待驱动程序...*：缺少 `PawnIOLib.dll`、`IntelMSR.bin` 或 `RyzenSMU.bin`，或未安装 PawnIO 驱动。请使用安装程序。
- 没有 GPU 温度：更新显卡驱动（`atiadlxx.dll` / `nvml.dll`）。
- 没有 NVMe 传感器：以管理员身份运行；部分 USB 桥接 / RAID / Intel RST 不提供温度。
- **WHEA PCIe (ID 17)** 警报：打开合规报告，其中会给出设备 `VEN_XXXX&DEV_YYYY`。重新插拔显卡、试用其他插槽，并更新 BIOS 和驱动。

## 说明
- HTML 报告、CSV 表头、事件日志和设备群消息有意保持英文（审计产物）。
- 翻译为机器草稿，欢迎提交修正（Pull Request 或 Issue）。
- 许可证 Apache-2.0。另见：[ADR-015](../adr/ADR-015-multilanguage-ui-and-installer.md)、[隐私](../PRIVACY.md)、[安全](../../SECURITY.md)。

*由 Victor Hugo Manata Pontes 开发 — M-Labs (Powered by MANATA)。*
