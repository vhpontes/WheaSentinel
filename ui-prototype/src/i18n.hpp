// i18n.hpp - Localização em 8 idiomas (PT-BR, EN, ES, FR, DE, ZH, JA, RU) com troca dinâmica em tempo de execução.
// Todas as strings são UTF-8. Para adicionar um texto, inclua uma linha em WS_I18N_LIST com as 8 colunas
// (a ordem das colunas segue enum Lang). Falta de coluna = erro de compilação.
#pragma once
#include <cstddef>

namespace ws {

enum class Lang { PT = 0, EN, ES, FR, DE, ZH, JA, RU, Count_ };
constexpr int kLangCount = static_cast<int>(Lang::Count_);

// Código curto (botão) e rótulo do seletor. O rótulo é ASCII/Latin para sair em qualquer fonte da UI.
inline const char* langCode(Lang l) {
  static const char* const c[kLangCount] = {"PT", "EN", "ES", "FR", "DE", "ZH", "JA", "RU"};
  return c[static_cast<int>(l)];
}
inline const char* langLabel(Lang l) {
  static const char* const c[kLangCount] = {"PT - Português", "EN - English", "ES - Español", "FR - Français",
                                            "DE - Deutsch",   "ZH - Chinese", "JA - Japanese", "RU - Russian"};
  return c[static_cast<int>(l)];
}

//        chave            PT-BR, EN, ES, FR, DE, ZH, JA, RU
#define WS_I18N_LIST(X) \
  X(Monitoring, "Monitorando", "Monitoring", "Monitorizando", "Surveillance active", "Überwachung läuft", "监控中", "監視中", "Мониторинг") \
  X(Paused, "Pausado", "Paused", "En pausa", "En pause", "Pausiert", "已暂停", "一時停止中", "Пауза") \
  X(Start, "Iniciar", "Start", "Iniciar", "Démarrer", "Starten", "开始", "開始", "Старт") \
  X(Pause, "Pausar", "Pause", "Pausar", "Pause", "Pausieren", "暂停", "一時停止", "Пауза") \
  X(Export, "Exportar Evidências", "Export Evidence", "Exportar evidencias", "Exporter les preuves", "Beweise exportieren", "导出证据", "証拠を出力", "Экспорт доказательств") \
  X(Osd, "Modo OSD", "OSD Mode", "Modo OSD", "Mode OSD", "OSD-Modus", "OSD 模式", "OSD モード", "Режим OSD") \
  X(Settings, "Configurações", "Settings", "Configuración", "Paramètres", "Einstellungen", "设置", "設定", "Настройки") \
  X(SearchHint, "Filtrar sensores, núcleos, eventos, IDs...", "Filter sensors, cores, events, IDs...", "Filtrar sensores, núcleos, eventos, IDs...", "Filtrer capteurs, cœurs, événements, ID...", "Sensoren, Kerne, Ereignisse, IDs filtern...", "筛选传感器、核心、事件、ID...", "センサー、コア、イベント、ID を絞り込み...", "Фильтр датчиков, ядер, событий, ID...") \
  X(KpiCpu, "SAÚDE GERAL & CPU", "OVERALL HEALTH & CPU", "SALUD GENERAL Y CPU", "SANTÉ GLOBALE ET CPU", "GESAMTZUSTAND & CPU", "整体健康与 CPU", "全体の状態と CPU", "ОБЩЕЕ СОСТОЯНИЕ И CPU") \
  X(KpiGpuStor, "GPUs & ARMAZENAMENTO", "GPUs & STORAGE", "GPU Y ALMACENAMIENTO", "GPU ET STOCKAGE", "GPUs & SPEICHER", "GPU 与存储", "GPU とストレージ", "GPU И НАКОПИТЕЛИ") \
  X(KpiRam, "MEMÓRIA RAM", "RAM", "MEMORIA RAM", "MÉMOIRE RAM", "ARBEITSSPEICHER", "内存", "メモリ", "ОЗУ") \
  X(KpiWhea, "WHEA (24h) & THROTTLING (sessão)", "WHEA (24h) & THROTTLING (session)", "WHEA (24h) Y THROTTLING (sesión)", "WHEA (24h) ET THROTTLING (session)", "WHEA (24h) & THROTTLING (Sitzung)", "WHEA (24小时) 与降频 (本次运行)", "WHEA (24時間) とスロットリング (起動後)", "WHEA (24 ч) И ТРОТТЛИНГ (сеанс)") \
  X(PkgAvgMax, "Pacote média / máx 24h", "Package avg / max 24h", "Paquete prom. / máx. 24h", "Package moy. / max 24h", "Package Ø / Max 24h", "封装 平均 / 最高 24小时", "パッケージ 平均 / 最大 24時間", "Пакет сред. / макс. 24 ч") \
  X(GlobalLoad, "Carga global", "Global load", "Carga global", "Charge globale", "Gesamtlast", "总负载", "全体の負荷", "Общая нагрузка") \
  X(GpuMain, "GPU principal", "Primary GPU", "GPU principal", "GPU principal", "Haupt-GPU", "主 GPU", "メイン GPU", "Основной GPU") \
  X(NvmeHot, "Disco mais quente", "Hottest drive", "Disco más caliente", "Disque le plus chaud", "Heißestes Laufwerk", "最热磁盘", "最も高温のドライブ", "Самый горячий диск") \
  X(RamUsed, "Em uso / Total", "Used / Total", "En uso / Total", "Utilisée / Totale", "Belegt / Gesamt", "已用 / 总计", "使用中 / 合計", "Занято / Всего") \
  X(PcieWhea, "Erros PCIe WHEA (ID 17)", "PCIe WHEA errors (ID 17)", "Errores PCIe WHEA (ID 17)", "Erreurs PCIe WHEA (ID 17)", "PCIe-WHEA-Fehler (ID 17)", "PCIe WHEA 错误 (ID 17)", "PCIe WHEA エラー (ID 17)", "Ошибки PCIe WHEA (ID 17)") \
  X(ThrottleEv, "Thermal throttling", "Thermal throttling", "Thermal throttling", "Thermal throttling", "Thermal Throttling", "温度降频", "サーマルスロットリング", "Термальный троттлинг") \
  X(Telemetry, "Matriz de Telemetria", "Hardware Telemetry Matrix", "Matriz de telemetría de hardware", "Matrice de télémétrie matérielle", "Hardware-Telemetriematrix", "硬件遥测矩阵", "ハードウェアテレメトリマトリクス", "Матрица аппаратной телеметрии") \
  X(WheaAudit, "Auditoria WHEA", "WHEA Audit", "Auditoría WHEA", "Audit WHEA", "WHEA-Audit", "WHEA 审计", "WHEA 監査", "Аудит WHEA") \
  X(SecCpu, "CPU (por núcleo)", "CPU (per core)", "CPU (por núcleo)", "CPU (par cœur)", "CPU (pro Kern)", "CPU（按核心）", "CPU (コア別)", "CPU (по ядрам)") \
  X(SecGpu, "GPUs (NVIDIA / AMD)", "GPUs (NVIDIA / AMD)", "GPU (NVIDIA / AMD)", "GPU (NVIDIA / AMD)", "GPUs (NVIDIA / AMD)", "GPU (NVIDIA / AMD)", "GPU (NVIDIA / AMD)", "GPU (NVIDIA / AMD)") \
  X(SecNvme, "Discos", "Drives", "Discos", "Disques", "Laufwerke", "磁盘", "ドライブ", "Диски") \
  X(SecRam, "Memória RAM", "RAM", "Memoria RAM", "Mémoire RAM", "Arbeitsspeicher", "内存", "メモリ", "ОЗУ") \
  X(Sensor, "Sensor", "Sensor", "Sensor", "Capteur", "Sensor", "传感器", "センサー", "Датчик") \
  X(Current, "Atual", "Current", "Actual", "Actuel", "Aktuell", "当前", "現在", "Текущее") \
  X(Min, "Mín", "Min", "Mín", "Min", "Min", "最低", "最小", "Мин") \
  X(Avg, "Média", "Avg", "Prom", "Moy", "Ø", "平均", "平均", "Сред") \
  X(Max, "Máx", "Max", "Máx", "Max", "Max", "最高", "最大", "Макс") \
  X(Trend24h, "24h", "24h", "24h", "24h", "24h", "24小时", "24時間", "24 ч") \
  X(NoMatches, "Nenhum sensor corresponde ao filtro.", "No sensors match the filter.", "Ningún sensor coincide con el filtro.", "Aucun capteur ne correspond au filtre.", "Kein Sensor entspricht dem Filter.", "没有与筛选条件匹配的传感器。", "条件に一致するセンサーはありません。", "Нет датчиков, подходящих под фильтр.") \
  X(Severity, "Sev.", "Sev.", "Sev.", "Gravité", "Schw.", "级别", "重大度", "Важн.") \
  X(Timestamp, "Data/Hora", "Timestamp", "Fecha/Hora", "Date/Heure", "Zeitstempel", "时间", "日時", "Дата/время") \
  X(EventId, "ID", "ID", "ID", "ID", "ID", "ID", "ID", "ID") \
  X(Device, "Dispositivo", "Device", "Dispositivo", "Périphérique", "Gerät", "设备", "デバイス", "Устройство") \
  X(SevInfo, "INFO", "INFO", "INFO", "INFO", "INFO", "信息", "情報", "ИНФО") \
  X(SevWarn, "AVISO", "WARN", "AVISO", "ALERTE", "WARN", "警告", "警告", "ПРЕД.") \
  X(SevCrit, "CRÍTICO", "CRIT", "CRÍTICO", "CRITIQUE", "KRIT", "严重", "重大", "КРИТ.") \
  X(Decoder, "Decodificação do Evento", "Event Decoder", "Decodificación del evento", "Décodage de l'événement", "Ereignis-Decoder", "事件解码", "イベントデコーダー", "Расшифровка события") \
  X(NoSelection, "Selecione um evento na tabela para ver os detalhes.", "Select an event in the table to see details.", "Seleccione un evento de la tabla para ver los detalles.", "Sélectionnez un événement dans le tableau pour voir les détails.", "Wählen Sie ein Ereignis in der Tabelle, um Details zu sehen.", "请在表格中选择一个事件以查看详情。", "表のイベントを選択すると詳細が表示されます。", "Выберите событие в таблице, чтобы увидеть подробности.") \
  X(DevPcie, "Dispositivo PCIe", "PCIe device", "Dispositivo PCIe", "Périphérique PCIe", "PCIe-Gerät", "PCIe 设备", "PCIe デバイス", "Устройство PCIe") \
  X(Location, "Localização (B:D.F)", "Location (B:D.F)", "Ubicación (B:D.F)", "Emplacement (B:D.F)", "Position (B:D.F)", "位置 (B:D.F)", "位置 (B:D.F)", "Расположение (B:D.F)") \
  X(VendorDevice, "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID", "Vendor / Device ID") \
  X(Description, "Descrição decodificada", "Decoded description", "Descripción decodificada", "Description décodée", "Dekodierte Beschreibung", "解码描述", "デコードした説明", "Расшифрованное описание") \
  X(AlertStatus, "Status do alerta", "Alert status", "Estado de la alerta", "État de l'alerte", "Alarmstatus", "警报状态", "アラート状態", "Статус оповещения") \
  X(Sent, "Enviado", "Sent", "Enviado", "Envoyée", "Gesendet", "已发送", "送信済み", "Отправлено") \
  X(Failed, "Falhou", "Failed", "Falló", "Échec", "Fehlgeschlagen", "失败", "失敗", "Ошибка") \
  X(Disabled, "Desativado", "Disabled", "Desactivado", "Désactivée", "Deaktiviert", "已禁用", "無効", "Отключено") \
  X(Integrity, "Hash SHA-256 de integridade", "SHA-256 integrity hash", "Hash SHA-256 de integridad", "Hash SHA-256 d'intégrité", "SHA-256-Integritätshash", "SHA-256 完整性哈希", "SHA-256 整合性ハッシュ", "Хеш целостности SHA-256") \
  X(ExpCsv, "Tabela CSV", "Table CSV", "Tabla CSV", "Tableau CSV", "CSV-Tabelle", "CSV 表格", "CSV テーブル", "Таблица CSV") \
  X(ExpHtml, "Relatório HTML", "HTML report", "Informe HTML", "Rapport HTML", "HTML-Bericht", "HTML 报告", "HTML レポート", "Отчёт HTML") \
  X(ExpEvent, "Exportar evento", "Export event", "Exportar evento", "Exporter l'événement", "Ereignis exportieren", "导出事件", "イベントを出力", "Экспорт события") \
  X(ExpSaved, "Salvo em:", "Saved to:", "Guardado en:", "Enregistré dans :", "Gespeichert unter:", "已保存到：", "保存先:", "Сохранено в:") \
  X(ExpFailed, "Falha ao salvar em:", "Failed to save to:", "Error al guardar en:", "Échec de l'enregistrement dans :", "Speichern fehlgeschlagen unter:", "保存失败：", "保存に失敗:", "Не удалось сохранить в:") \
  X(ExpNothing, "Nenhum evento para exportar.", "No events to export.", "No hay eventos que exportar.", "Aucun événement à exporter.", "Keine Ereignisse zum Exportieren.", "没有可导出的事件。", "出力するイベントがありません。", "Нет событий для экспорта.") \
  X(Copy, "Copiar", "Copy", "Copiar", "Copier", "Kopieren", "复制", "コピー", "Копировать") \
  X(DescPcie, "Erro de barramento PCIe reportado via WHEA (ID 17): TLP/DLLP corrigível detectado no link. Verifique cabo riser, slot e energia do dispositivo.", "PCIe bus error reported via WHEA (ID 17): correctable TLP/DLLP error detected on the link. Check riser cable, slot seating and device power.", "Error de bus PCIe notificado por WHEA (ID 17): error TLP/DLLP corregible detectado en el enlace. Compruebe el cable riser, el asiento del slot y la alimentación del dispositivo.", "Erreur de bus PCIe signalée via WHEA (ID 17) : erreur TLP/DLLP corrigible détectée sur la liaison. Vérifiez le câble riser, l'insertion dans le slot et l'alimentation du périphérique.", "PCIe-Busfehler über WHEA gemeldet (ID 17): korrigierbarer TLP/DLLP-Fehler auf der Verbindung erkannt. Riser-Kabel, Sitz im Slot und Stromversorgung des Geräts prüfen.", "WHEA (ID 17) 报告的 PCIe 总线错误：链路上检测到可纠正的 TLP/DLLP 错误。请检查转接线、插槽接触和设备供电。", "WHEA (ID 17) が報告した PCIe バスエラー: リンクで訂正可能な TLP/DLLP エラーを検出しました。ライザーケーブル、スロットの装着、デバイスの電源を確認してください。", "Ошибка шины PCIe, сообщённая через WHEA (ID 17): на линии обнаружена исправимая ошибка TLP/DLLP. Проверьте райзер-кабель, посадку в слоте и питание устройства.") \
  X(DescMce, "Machine Check Exception fatal: falha de hardware não corrigível reportada pelo processador (banco MCA).", "Fatal Machine Check Exception: uncorrectable hardware fault reported by the processor (MCA bank).", "Machine Check Exception fatal: fallo de hardware no corregible notificado por el procesador (banco MCA).", "Machine Check Exception fatale : défaillance matérielle non corrigible signalée par le processeur (banque MCA).", "Fatale Machine Check Exception: nicht korrigierbarer Hardwarefehler, vom Prozessor gemeldet (MCA-Bank).", "致命的 Machine Check Exception：处理器报告了无法纠正的硬件故障（MCA 库）。", "致命的な Machine Check Exception: プロセッサー (MCA バンク) が訂正不能なハードウェア障害を報告しました。", "Фатальное Machine Check Exception: процессор сообщил о неисправимом сбое оборудования (банк MCA).") \
  X(DescThrottle, "Thermal throttling: frequência reduzida porque o limite térmico foi atingido. Verifique cooler, pasta térmica e fluxo de ar.", "Thermal throttling: clocks reduced because the thermal limit was reached. Check cooler, thermal paste and airflow.", "Thermal throttling: frecuencia reducida al alcanzar el límite térmico. Revise el disipador, la pasta térmica y el flujo de aire.", "Thermal throttling : fréquences réduites car la limite thermique est atteinte. Vérifiez le refroidisseur, la pâte thermique et la ventilation.", "Thermal Throttling: Takt reduziert, weil das thermische Limit erreicht wurde. Kühler, Wärmeleitpaste und Luftstrom prüfen.", "温度降频：达到温度上限，频率被降低。请检查散热器、导热硅脂和风道。", "サーマルスロットリング: 温度上限に達したためクロックを下げました。クーラー、サーマルグリス、エアフローを確認してください。", "Термальный троттлинг: частота снижена из-за достижения теплового предела. Проверьте кулер, термопасту и воздушный поток.") \
  X(DescCorrected, "Erro de hardware corrigido (ECC/cache). Nenhuma ação imediata, monitore a recorrência.", "Corrected hardware error (ECC/cache). No immediate action; watch for recurrence.", "Error de hardware corregido (ECC/caché). Sin acción inmediata; vigile si se repite.", "Erreur matérielle corrigée (ECC/cache). Aucune action immédiate ; surveillez la récurrence.", "Korrigierter Hardwarefehler (ECC/Cache). Keine sofortige Maßnahme; Wiederholung beobachten.", "已纠正的硬件错误 (ECC/缓存)。无需立即处理；请留意是否重复出现。", "訂正済みのハードウェアエラー (ECC/キャッシュ)。すぐの対応は不要です。再発に注意してください。", "Исправленная аппаратная ошибка (ECC/кэш). Немедленных действий не требуется; следите за повторением.") \
  X(CsvRec, "CSV: Gravando", "CSV: Recording", "CSV: Grabando", "CSV : Enregistrement", "CSV: Aufzeichnung", "CSV：记录中", "CSV: 記録中", "CSV: Запись") \
  X(CsvIdle, "CSV: Inativo", "CSV: Idle", "CSV: Inactivo", "CSV : Inactif", "CSV: Inaktiv", "CSV：空闲", "CSV: 停止中", "CSV: Простой") \
  X(Alerts, "Alertas", "Alerts", "Alertas", "Alertes", "Alarme", "警报", "アラート", "Оповещения") \
  X(Tray, "Bandeja", "Tray", "Bandeja", "Zone de notif.", "Infobereich", "托盘", "トレイ", "Трей") \
  X(Webhook, "Webhook", "Webhook", "Webhook", "Webhook", "Webhook", "Webhook", "Webhook", "Webhook") \
  X(Syslog, "Syslog", "Syslog", "Syslog", "Syslog", "Syslog", "Syslog", "Syslog", "Syslog") \
  X(Polling, "Polling", "Polling", "Sondeo", "Interrogation", "Abfrage", "轮询", "ポーリング", "Опрос") \
  X(SelfUsage, "WheaSentinel", "WheaSentinel", "WheaSentinel", "WheaSentinel", "WheaSentinel", "WheaSentinel", "WheaSentinel", "WheaSentinel") \
  X(ExportTitle, "Exportar Evidências", "Export Evidence", "Exportar evidencias", "Exporter les preuves", "Beweise exportieren", "导出证据", "証拠を出力", "Экспорт доказательств") \
  X(ExportIntro, "Gera o pacote de evidências do período selecionado (simulação).", "Builds the evidence package for the selected period (simulation).", "Genera el paquete de evidencias del período seleccionado (simulación).", "Génère le dossier de preuves de la période sélectionnée (simulation).", "Erstellt das Beweispaket für den gewählten Zeitraum (Simulation).", "为所选时间段生成证据包（模拟）。", "選択した期間の証拠パッケージを作成します (シミュレーション)。", "Создаёт пакет доказательств за выбранный период (симуляция).") \
  X(ExportHtml, "Relatório HTML com selo SHA-256", "HTML report with SHA-256 seal", "Informe HTML con sello SHA-256", "Rapport HTML avec sceau SHA-256", "HTML-Bericht mit SHA-256-Siegel", "带 SHA-256 封印的 HTML 报告", "SHA-256 封印付き HTML レポート", "Отчёт HTML с печатью SHA-256") \
  X(ExportZip, "Pacote ZIP de evidências", "Evidence ZIP package", "Paquete ZIP de evidencias", "Dossier ZIP de preuves", "ZIP-Beweispaket", "证据 ZIP 包", "証拠 ZIP パッケージ", "ZIP-пакет доказательств") \
  X(ExportCsv, "Gravação CSV da telemetria", "Telemetry CSV recording", "Registro CSV de telemetría", "Enregistrement CSV de la télémétrie", "CSV-Telemetrieaufzeichnung", "遥测 CSV 记录", "テレメトリ CSV 記録", "CSV-запись телеметрии") \
  X(ExportRun, "Gerar", "Generate", "Generar", "Générer", "Erstellen", "生成", "作成", "Создать") \
  X(ExportBusy, "Gerando...", "Generating...", "Generando...", "Génération...", "Wird erstellt...", "正在生成...", "作成中...", "Создание...") \
  X(ExportDone, "Concluído. Arquivos simulados:", "Done. Simulated files:", "Listo. Archivos simulados:", "Terminé. Fichiers simulés :", "Fertig. Simulierte Dateien:", "完成。模拟文件：", "完了。シミュレーションのファイル:", "Готово. Имитированные файлы:") \
  X(ExportSeal, "Selo SHA-256 do relatório", "Report SHA-256 seal", "Sello SHA-256 del informe", "Sceau SHA-256 du rapport", "SHA-256-Siegel des Berichts", "报告的 SHA-256 封印", "レポートの SHA-256 封印", "Печать SHA-256 отчёта") \
  X(Close, "Fechar", "Close", "Cerrar", "Fermer", "Schließen", "关闭", "閉じる", "Закрыть") \
  X(SetTitle, "Configurações", "Settings", "Configuración", "Paramètres", "Einstellungen", "设置", "設定", "Настройки") \
  X(SetAlerts, "Canais de alerta", "Alert channels", "Canales de alerta", "Canaux d'alerte", "Alarmkanäle", "警报渠道", "アラートの通知先", "Каналы оповещений") \
  X(SetBeep, "Bipe sonoro", "Beep", "Pitido", "Bip sonore", "Signalton", "蜂鸣声", "ビープ音", "Звуковой сигнал") \
  X(SetBalloon, "Balão na bandeja do sistema", "System tray balloon", "Globo en la bandeja del sistema", "Bulle dans la zone de notification", "Ballon im Infobereich", "系统托盘气泡", "システムトレイのバルーン", "Уведомление в трее") \
  X(SetWebhook, "Webhook JSON", "JSON Webhook", "Webhook JSON", "Webhook JSON", "JSON-Webhook", "JSON Webhook", "JSON Webhook", "JSON Webhook") \
  X(SetSyslog, "Syslog UDP", "Syslog UDP", "Syslog UDP", "Syslog UDP", "UDP-Syslog", "UDP Syslog", "UDP Syslog", "UDP Syslog") \
  X(SetUrl, "URL", "URL", "URL", "URL", "URL", "URL", "URL", "URL") \
  X(SetHost, "Host", "Host", "Host", "Hôte", "Host", "主机", "ホスト", "Хост") \
  X(SetPort, "Porta", "Port", "Puerto", "Port", "Port", "端口", "ポート", "Порт") \
  X(SetThresholds, "Limiares térmicos (°C)", "Thermal thresholds (°C)", "Umbrales térmicos (°C)", "Seuils thermiques (°C)", "Temperaturschwellen (°C)", "温度阈值 (°C)", "温度しきい値 (°C)", "Температурные пороги (°C)") \
  X(SetWarn, "Atenção", "Warning", "Aviso", "Alerte", "Warnung", "警告", "警告", "Предупреждение") \
  X(SetCrit, "Crítico", "Critical", "Crítico", "Critique", "Kritisch", "严重", "重大", "Критический") \
  X(SetGeneral, "Geral", "General", "General", "Général", "Allgemein", "常规", "全般", "Общие") \
  X(SetPolling, "Intervalo de amostragem", "Sampling interval", "Intervalo de muestreo", "Intervalle d'échantillonnage", "Abtastintervall", "采样间隔", "サンプリング間隔", "Интервал опроса") \
  X(SetCsv, "Gravar telemetria em CSV", "Record telemetry to CSV", "Grabar telemetría en CSV", "Enregistrer la télémétrie en CSV", "Telemetrie als CSV aufzeichnen", "将遥测记录为 CSV", "テレメトリを CSV に記録", "Записывать телеметрию в CSV") \
  X(SetToTray, "Minimizar para a bandeja ao fechar", "Minimize to tray on close", "Minimizar a la bandeja al cerrar", "Réduire dans la zone de notification à la fermeture", "Beim Schließen in den Infobereich minimieren", "关闭时最小化到托盘", "閉じるときにトレイへ最小化", "Сворачивать в трей при закрытии") \
  X(SetExport, "Exportações", "Exports", "Exportaciones", "Exportations", "Exporte", "导出", "エクスポート", "Экспорт") \
  X(SetExportDir, "Pasta de destino (relatórios, CSV, telemetria)", "Destination folder (reports, CSV, telemetry)", "Carpeta de destino (informes, CSV, telemetría)", "Dossier de destination (rapports, CSV, télémétrie)", "Zielordner (Berichte, CSV, Telemetrie)", "目标文件夹（报告、CSV、遥测）", "保存先フォルダー（レポート、CSV、テレメトリ）", "Папка назначения (отчёты, CSV, телеметрия)") \
  X(SetBrowse, "Procurar...", "Browse...", "Examinar...", "Parcourir...", "Durchsuchen...", "浏览...", "参照...", "Обзор...") \
  X(SetOpenFolder, "Abrir pasta", "Open folder", "Abrir carpeta", "Ouvrir le dossier", "Ordner öffnen", "打开文件夹", "フォルダーを開く", "Открыть папку") \
  X(SetDefaultDir, "Padrão", "Default", "Predeterminada", "Par défaut", "Standard", "默认", "既定", "По умолчанию") \
  X(SetDirOk, "Pasta gravável", "Folder is writable", "Carpeta con permiso de escritura", "Dossier accessible en écriture", "Ordner ist beschreibbar", "文件夹可写入", "フォルダーに書き込めます", "Папка доступна для записи") \
  X(SetDirFail, "Não foi possível gravar nesta pasta", "Cannot write to this folder", "No se puede escribir en esta carpeta", "Impossible d'écrire dans ce dossier", "In diesen Ordner kann nicht geschrieben werden", "无法写入此文件夹", "このフォルダーには書き込めません", "Не удаётся записать в эту папку") \
  X(SetExportNote, "O histórico de 24h continua em C:\\tmp. Se a pasta não existir, ela é criada ao exportar.", "The 24h history stays in C:\\tmp. A missing folder is created on export.", "El historial de 24h sigue en C:\\tmp. Si la carpeta no existe, se crea al exportar.", "L'historique de 24 h reste dans C:\\tmp. Un dossier absent est créé à l'export.", "Der 24-h-Verlauf bleibt in C:\\tmp. Ein fehlender Ordner wird beim Export angelegt.", "24 小时历史仍保存在 C:\\tmp。文件夹不存在时会在导出时创建。", "24 時間の履歴は C:\\tmp に残ります。フォルダーがない場合はエクスポート時に作成されます。", "История за 24 ч остаётся в C:\\tmp. Отсутствующая папка создаётся при экспорте.") \
  X(SetRestore, "Restaurar padrões", "Restore defaults", "Restaurar valores predeterminados", "Rétablir les valeurs par défaut", "Standardwerte wiederherstellen", "恢复默认设置", "既定値に戻す", "Сбросить настройки") \
  X(SetCpu, "CPU", "CPU", "CPU", "CPU", "CPU", "CPU", "CPU", "CPU") \
  X(SetGpu, "GPU", "GPU", "GPU", "GPU", "GPU", "GPU", "GPU", "GPU") \
  X(SetNvme, "NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe") \
  X(Detail24h, "Histórico de 24h", "24h history", "Historial de 24h", "Historique 24h", "24-h-Verlauf", "24小时历史", "24時間の履歴", "История за 24 ч") \
  X(DetailHint, "Scroll = zoom · Arrastar = mover · Duplo clique = ajustar", "Scroll = zoom · Drag = pan · Double-click = fit", "Rueda = zoom · Arrastrar = mover · Doble clic = ajustar", "Molette = zoom · Glisser = déplacer · Double-clic = ajuster", "Mausrad = Zoom · Ziehen = Verschieben · Doppelklick = Anpassen", "滚轮 = 缩放 · 拖动 = 平移 · 双击 = 适应", "ホイール = ズーム · ドラッグ = 移動 · ダブルクリック = 全体表示", "Колесо = масштаб · Перетаскивание = сдвиг · Двойной щелчок = по размеру") \
  X(Peaks, "Picos", "Peaks", "Picos", "Pics", "Spitzen", "峰值", "ピーク", "Пики") \
  X(HoursAgo, "minutos atrás", "minutes ago", "minutos atrás", "minutes", "Minuten her", "分钟前", "分前", "мин назад") \
  X(ThresholdWarn, "Atenção", "Warning", "Aviso", "Alerte", "Warnung", "警告", "警告", "Предупреждение") \
  X(ThresholdCrit, "Crítico", "Critical", "Crítico", "Critique", "Kritisch", "严重", "重大", "Критический") \
  X(TrayShow, "Abrir WheaSentinel", "Open WheaSentinel", "Abrir WheaSentinel", "Ouvrir WheaSentinel", "WheaSentinel öffnen", "打开 WheaSentinel", "WheaSentinel を開く", "Открыть WheaSentinel") \
  X(TrayToggle, "Pausar / Retomar", "Pause / Resume", "Pausar / Reanudar", "Pause / Reprise", "Pausieren / Fortsetzen", "暂停 / 继续", "一時停止 / 再開", "Пауза / Продолжить") \
  X(TrayOsd, "Alternar Modo OSD", "Toggle OSD Mode", "Alternar modo OSD", "Basculer le mode OSD", "OSD-Modus umschalten", "切换 OSD 模式", "OSD モードの切り替え", "Переключить режим OSD") \
  X(TrayExit, "Sair", "Exit", "Salir", "Quitter", "Beenden", "退出", "終了", "Выход") \
  X(TrayNewEvent, "Novo evento de hardware detectado", "New hardware event detected", "Nuevo evento de hardware detectado", "Nouvel événement matériel détecté", "Neues Hardware-Ereignis erkannt", "检测到新的硬件事件", "新しいハードウェアイベントを検出しました", "Обнаружено новое аппаратное событие") \
  X(StHealthy, "Saudável", "Healthy", "Saludable", "Sain", "Gesund", "健康", "正常", "Норма") \
  X(StAttention, "Atenção", "Attention", "Atención", "Attention", "Achtung", "注意", "注意", "Внимание") \
  X(StCritical, "Crítico", "Critical", "Crítico", "Critique", "Kritisch", "严重", "重大", "Критично") \
  X(StSystem, "Estado do sistema", "System status", "Estado del sistema", "État du système", "Systemstatus", "系统状态", "システム状態", "Состояние системы") \
  X(Corrected, "Corrigidos", "Corrected", "Corregidos", "Corrigées", "Korrigiert", "已纠正", "訂正済み", "Исправлено") \
  X(Fatal, "Fatais", "Fatal", "Fatales", "Fatales", "Fatal", "致命", "致命的", "Фатальные") \
  X(Last24h, "24h", "24h", "24h", "24h", "24h", "24小时", "24時間", "24 ч") \
  X(Simulate, "Simular", "Simulate", "Simular", "Simuler", "Simulieren", "模拟", "シミュレート", "Симулировать") \
  X(SimShort, "Sim", "Sim", "Sim", "Sim", "Sim", "模拟", "模擬", "Сим") \
  X(SimAuto, "Auto", "Auto", "Auto", "Auto", "Auto", "自动", "自動", "Авто") \
  X(KpiCorr24, "CORRIGIDOS (24h)", "CORRECTED (24h)", "CORREGIDOS (24h)", "CORRIGÉES (24h)", "KORRIGIERT (24h)", "已纠正 (24小时)", "訂正済み (24時間)", "ИСПРАВЛЕНО (24 ч)") \
  X(KpiMaxTemp, "TEMP. MÁXIMA", "MAX TEMP", "TEMP. MÁXIMA", "TEMP. MAX", "MAX. TEMP.", "最高温度", "最高温度", "МАКС. ТЕМП.") \
  X(KpiPower, "POTÊNCIA", "POWER", "POTENCIA", "PUISSANCE", "LEISTUNG", "功耗", "消費電力", "МОЩНОСТЬ") \
  X(KpiLastErr, "ÚLTIMO ERRO", "LAST ERROR", "ÚLTIMO ERROR", "DERNIÈRE ERREUR", "LETZTER FEHLER", "最近错误", "直近のエラー", "ПОСЛЕДНЯЯ ОШИБКА") \
  X(KpiPerHour, "por hora", "per hour", "por hora", "par heure", "pro Stunde", "每小时", "毎時", "в час") \
  X(KpiCpuGpu, "CPU + GPU", "CPU + GPU", "CPU + GPU", "CPU + GPU", "CPU + GPU", "CPU + GPU", "CPU + GPU", "CPU + GPU") \
  X(NoneYet, "Nenhum", "None", "Ninguno", "Aucune", "Keine", "无", "なし", "Нет") \
  X(RelNow, "agora", "now", "ahora", "à l'instant", "jetzt", "刚刚", "たった今", "сейчас") \
  X(RelAgo, "há %s", "%s ago", "hace %s", "il y a %s", "vor %s", "%s前", "%s前", "%s назад") \
  X(DurMin, "%d min", "%d min", "%d min", "%d min", "%d Min.", "%d 分钟", "%d 分", "%d мин") \
  X(DurHour, "%d h", "%d h", "%d h", "%d h", "%d Std.", "%d 小时", "%d 時間", "%d ч") \
  X(DurDay, "%d d", "%d d", "%d d", "%d j", "%d T.", "%d 天", "%d 日", "%d д") \
  X(MatrixTitle, "Status por núcleo", "Per-core status", "Estado por núcleo", "État par cœur", "Status pro Kern", "各核心状态", "コア別の状態", "Состояние по ядрам") \
  X(RowTemp, "Temp.", "Temp", "Temp.", "Temp.", "Temp.", "温度", "温度", "Темп.") \
  X(RowClock, "Clock", "Clock", "Reloj", "Horloge", "Takt", "频率", "クロック", "Частота") \
  X(RowVolt, "Tensão", "Volt.", "Tensión", "Tension", "Spann.", "电压", "電圧", "Напр.") \
  X(RowWhea, "WHEA", "WHEA", "WHEA", "WHEA", "WHEA", "WHEA", "WHEA", "WHEA") \
  X(RowThrottle, "Throttle", "Throttle", "Throttle", "Throttle", "Throttle", "降频", "スロットル", "Троттлинг") \
  X(CellOk, "OK", "OK", "OK", "OK", "OK", "正常", "OK", "OK") \
  X(CellWarn, "Atenção", "Warn", "Aviso", "Alerte", "Warn", "警告", "警告", "Пред.") \
  X(CellFail, "Falha", "Fail", "Fallo", "Échec", "Fehler", "故障", "失敗", "Сбой") \
  X(CellNA, "N/D", "N/A", "N/D", "N/D", "k. A.", "无", "なし", "Н/Д") \
  X(When, "Quando", "When", "Cuándo", "Quand", "Wann", "时间", "時刻", "Когда") \
  X(SuggestAction, "Ação sugerida", "Suggested action", "Acción sugerida", "Action suggérée", "Empfohlene Maßnahme", "建议操作", "推奨アクション", "Рекомендуемое действие") \
  X(ActPcie, "Reassente a placa/riser e confira a energia", "Reseat card/riser and check power", "Reasiente la tarjeta/riser y compruebe la alimentación", "Réinsérez la carte/le riser et vérifiez l'alimentation", "Karte/Riser neu einsetzen und Stromversorgung prüfen", "重新插拔显卡/转接线并检查供电", "カード/ライザーを挿し直し、電源を確認", "Переустановите карту/райзер и проверьте питание") \
  X(ActMce, "Exporte evidências e teste CPU/RAM", "Export evidence, stress-test CPU/RAM", "Exporte evidencias y pruebe CPU/RAM bajo carga", "Exportez les preuves et testez CPU/RAM en charge", "Beweise exportieren und CPU/RAM unter Last testen", "导出证据并对 CPU/内存做压力测试", "証拠を出力し、CPU/RAM に負荷テストを実施", "Экспортируйте доказательства и проверьте CPU/ОЗУ под нагрузкой") \
  X(ActThrottle, "Limpe o cooler e revise o fluxo de ar", "Clean cooler and check airflow", "Limpie el disipador y revise el flujo de aire", "Nettoyez le refroidisseur et vérifiez la ventilation", "Kühler reinigen und Luftstrom prüfen", "清理散热器并检查风道", "クーラーを清掃し、エアフローを確認", "Почистите кулер и проверьте воздушный поток") \
  X(ActCorrected, "Sem ação imediata: monitore", "No action yet: keep monitoring", "Sin acción inmediata: siga monitorizando", "Aucune action immédiate : continuez la surveillance", "Keine Maßnahme nötig: weiter beobachten", "暂无需处理：继续监控", "すぐの対応は不要: 監視を継続", "Действий не требуется: продолжайте наблюдение") \
  X(Updated, "Atualizado", "Updated", "Actualizado", "Mis à jour", "Aktualisiert", "更新于", "更新", "Обновлено") \
  X(NextIn, "próxima em", "next in", "próxima en", "prochaine dans", "nächste in", "下次在", "次回まで", "следующее через") \
  X(ExpList, "Exportar lista", "Export list", "Exportar lista", "Exporter la liste", "Liste exportieren", "导出列表", "一覧を出力", "Экспорт списка") \
  X(ExpListDecoded, "Lista + decodificação", "List + decoding", "Lista + decodificación", "Liste + décodage", "Liste + Dekodierung", "列表 + 解码", "一覧 + デコード", "Список + расшифровка") \
  X(SimulatedData, "DADOS SIMULADOS: não representam este computador.", "SIMULATED DATA: this is not from this computer.", "DATOS SIMULADOS: no representan este equipo.", "DONNÉES SIMULÉES : elles ne viennent pas de cet ordinateur.", "SIMULIERTE DATEN: stammen nicht von diesem Computer.", "模拟数据：并非来自本机。", "シミュレーションデータ: このコンピューターの値ではありません。", "СИМУЛИРОВАННЫЕ ДАННЫЕ: не с этого компьютера.") \
  X(DataSource, "Fonte: log System do Windows (Microsoft-Windows-WHEA-Logger) deste computador.", "Source: this computer's Windows System log (Microsoft-Windows-WHEA-Logger).", "Fuente: registro System de Windows (Microsoft-Windows-WHEA-Logger) de este equipo.", "Source : journal System de Windows (Microsoft-Windows-WHEA-Logger) de cet ordinateur.", "Quelle: Windows-Systemprotokoll (Microsoft-Windows-WHEA-Logger) dieses Computers.", "来源：本机 Windows System 日志 (Microsoft-Windows-WHEA-Logger)。", "出典: このコンピューターの Windows System ログ (Microsoft-Windows-WHEA-Logger)。", "Источник: системный журнал Windows (Microsoft-Windows-WHEA-Logger) этого компьютера.") \
  X(DescOther, "Registro informativo do WHEA.", "Informational WHEA record.", "Registro informativo de WHEA.", "Enregistrement WHEA informatif.", "Informativer WHEA-Eintrag.", "WHEA 信息记录。", "WHEA の情報レコードです。", "Информационная запись WHEA.") \
  X(AerDetail, "Status AER", "AER status", "Estado AER", "État AER", "AER-Status", "AER 状态", "AER ステータス", "Статус AER") \
  X(NeedAdmin, "Temperaturas da CPU indisponíveis: feche o app e abra como administrador (requer PawnIO).", "CPU temperatures unavailable: close the app and run it as administrator (needs PawnIO).", "Temperaturas de CPU no disponibles: cierre la app y ábrala como administrador (requiere PawnIO).", "Températures CPU indisponibles : fermez l'application et lancez-la en administrateur (PawnIO requis).", "CPU-Temperaturen nicht verfügbar: App schließen und als Administrator starten (PawnIO nötig).", "无法读取 CPU 温度：请退出应用并以管理员身份运行（需要 PawnIO）。", "CPU 温度を取得できません: アプリを終了し、管理者として実行してください (PawnIO が必要)。", "Температуры CPU недоступны: закройте приложение и запустите от администратора (нужен PawnIO).") \
  X(ExpReport, "Relatório HTML", "HTML report", "Informe HTML", "Rapport HTML", "HTML-Bericht", "HTML 报告", "HTML レポート", "Отчёт HTML") \
  X(TestHook, "Testar webhook", "Test webhook", "Probar webhook", "Tester le webhook", "Webhook testen", "测试 Webhook", "Webhook をテスト", "Проверить webhook") \
  X(HookOk, "Aceito pelo servidor.", "Accepted by the server.", "Aceptado por el servidor.", "Accepté par le serveur.", "Vom Server angenommen.", "服务器已接收。", "サーバーが受け付けました。", "Принято сервером.") \
  X(HookFail, "Falhou.", "Failed.", "Falló.", "Échec.", "Fehlgeschlagen.", "失败。", "失敗しました。", "Ошибка.") \
  X(NotSent, "Não enviado", "Not sent", "No enviado", "Non envoyée", "Nicht gesendet", "未发送", "未送信", "Не отправлено") \
  X(ActIgnored, "Dispositivo filtrado: não conta nos alertas", "Filtered device: not counted in alerts", "Dispositivo filtrado: no cuenta en las alertas", "Périphérique filtré : hors alertes", "Gefiltertes Gerät: zählt nicht für Alarme", "已过滤的设备：不计入警报", "除外デバイス: アラートに含めません", "Устройство отфильтровано: не учитывается") \
  X(KpiCpuLoad, "CARGA DA CPU", "CPU LOAD", "CARGA DE CPU", "CHARGE CPU", "CPU-LAST", "CPU 负载", "CPU 使用率", "ЗАГРУЗКА CPU") \
  X(NoReading, "N/D", "N/A", "N/D", "N/D", "k. A.", "无", "なし", "Н/Д") \
  X(OsdRightClick, "Clique direito: fechar", "Right-click: close", "Clic derecho: cerrar", "Clic droit : fermer", "Rechtsklick: schließen", "右键：关闭", "右クリック: 閉じる", "Правый щелчок: закрыть")

enum class S {
#define X(k, ...) k,
  WS_I18N_LIST(X)
#undef X
  Count_
};

inline Lang g_lang = Lang::PT;

// Texto da chave no idioma indicado.
inline const char* trLang(S key, Lang lang) {
  static const char* const table[][kLangCount] = {
#define X(k, ...) {__VA_ARGS__},
      WS_I18N_LIST(X)
#undef X
  };
  return table[static_cast<int>(key)][static_cast<int>(lang)];
}

// Retorna o texto traduzido para o idioma atual.
inline const char* tr(S key) { return trLang(key, g_lang); }

}  // namespace ws
