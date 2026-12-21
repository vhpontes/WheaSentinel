# WheaSentinel

[English](../../README.md) | [Português](../../README.pt-BR.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md) | [Русский](README.ru.md)

**Windows 向けの自律型ハードウェアテレメトリ、PCIe AER コンプライアンス監査、OSD モニター (C++17 / Win32)。**

> 翻訳した要約です。最新の完全なドキュメントは [README.md](../../README.md) (英語) と [README.pt-BR.md](../../README.pt-BR.md) (ポルトガル語) を参照してください。

## 概要
WheaSentinel は CPU (パッケージとコア別。Intel ハイブリッドの P/E コアと AMD Ryzen の CCD に対応)、GPU (AMD ADL / NVIDIA NVML)、NVMe SSD (S.M.A.R.T.) の温度を読み取り、Windows イベントログの **WHEA-Logger ID 17** (PCIe AER エラー)、`Kernel-Power`、`BugCheck` をリアルタイムで監視します。

## 主な機能
- 各項目の下に 24 時間グラフ。拡大ウィンドウ、警告しきい値、WHEA / 重大 / PROCHOT マーカー付き。
- `config.ini` に書き込むネイティブの**設定**ウィンドウ (パネルの「設定」ボタンまたはトレイメニュー)。
- **SHA-256** で封印した HTML コンプライアンスレポートと、`bundle.json` と `SHA256SUMS.txt` を含む**証拠パッケージ (ZIP)**。
- 日次イベントログ、透過 OSD モード (クリックスルー)、連続 CSV ログ、フリート転送 (JSON Webhook / UDP Syslog)。
- UI とインストーラーは 8 言語に対応。言語はパネル下部のボタンで選択しレジストリに保存されます。初回は Windows の言語が使われます。

## インストール
1. [Releases](https://github.com/vhpontes/WheaSentinel/releases/latest) から **`WheaSentinel_Setup_v2.4.0.exe`** をダウンロードし、管理者として実行します。`C:\Program Files\WheaSentinel` にインストールし、昇格した自動起動タスク、ショートカット、「インストールされているアプリ」のエントリを作成します。オプション: `/ja` (他の言語: `/pt /en /es /fr /de /zh /ru`) と `/quiet`。
2. アンインストール: 「インストールされているアプリ」、スタートメニューのショートカット、または `uninstall.exe /uninstall [/quiet]`。
3. 必ず**管理者として**実行してください。昇格しないとカーネルセンサーと NVMe を読み取れません。

## よくある問題
- *ドライバーを待機中...*: `PawnIOLib.dll`、`IntelMSR.bin`、`RyzenSMU.bin` のいずれかがない、または PawnIO ドライバーが未導入です。インストーラーを使ってください。
- GPU 温度が出ない: グラフィックスドライバーを更新してください (`atiadlxx.dll` / `nvml.dll`)。
- NVMe センサーがない: 管理者として実行してください。USB ブリッジ / RAID / Intel RST によっては温度が取得できません。
- **WHEA PCIe (ID 17)** 警告: コンプライアンスレポートを開くとデバイス `VEN_XXXX&DEV_YYYY` が分かります。カードの再装着、別スロットでの確認、BIOS とドライバーの更新を行ってください。

## 備考
- HTML レポート、CSV ヘッダー、イベントログ、フリートのメッセージは監査用の成果物のため、意図的に英語のままです。
- 翻訳は機械による下訳です。修正は Pull Request または Issue で歓迎します。
- ライセンスは Apache-2.0。関連: [ADR-015](../adr/ADR-015-multilanguage-ui-and-installer.md)、[プライバシー](../PRIVACY.md)、[セキュリティ](../../SECURITY.md)。

*開発: Victor Hugo Manata Pontes — M-Labs (Powered by MANATA)。*
