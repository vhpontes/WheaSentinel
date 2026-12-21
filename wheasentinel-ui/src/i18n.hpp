// i18n.hpp - Localização bilíngue (PT-BR / EN-US) com troca dinâmica em tempo de execução.
// Todas as strings são UTF-8. Para adicionar um texto, inclua uma linha em WS_I18N_LIST.
#pragma once

namespace ws {

enum class Lang { PT = 0, EN = 1 };

//        chave            PT-BR                                   EN-US
#define WS_I18N_LIST(X) \
  X(Monitoring,    "Monitorando",                         "Monitoring") \
  X(Paused,        "Pausado",                             "Paused") \
  X(Start,         "Iniciar",                             "Start") \
  X(Pause,         "Pausar",                              "Pause") \
  X(Export,        "Exportar Evidências",                 "Export Evidence") \
  X(Osd,           "Modo OSD",                            "OSD Mode") \
  X(Settings,      "Configurações",                       "Settings") \
  X(SearchHint,    "Filtrar sensores, núcleos, eventos, IDs...", "Filter sensors, cores, events, IDs...") \
  X(KpiCpu,        "SAÚDE GERAL & CPU",                   "OVERALL HEALTH & CPU") \
  X(KpiGpuStor,    "GPUs & ARMAZENAMENTO",                "GPUs & STORAGE") \
  X(KpiRam,        "MEMÓRIA RAM",                         "RAM") \
  X(KpiWhea, "WHEA (24h) & THROTTLING (sessão)", "WHEA (24h) & THROTTLING (session)") \
  X(PkgAvgMax, "Pacote média / máx (10 min)", "Package avg / max (10 min)") \
  X(GlobalLoad,    "Carga global",                        "Global load") \
  X(GpuMain,       "GPU principal",                       "Primary GPU") \
  X(NvmeHot, "Disco mais quente", "Hottest drive") \
  X(RamUsed,       "Em uso / Total",                      "Used / Total") \
  X(PcieWhea,      "Erros PCIe WHEA (ID 17)",             "PCIe WHEA errors (ID 17)") \
  X(ThrottleEv,    "Thermal throttling",                  "Thermal throttling") \
  X(Telemetry,     "Matriz de Telemetria",                "Hardware Telemetry Matrix") \
  X(WheaAudit,     "Auditoria WHEA",                      "WHEA Audit") \
  X(SecCpu,        "CPU (por núcleo)",                    "CPU (per core)") \
  X(SecGpu,        "GPUs (NVIDIA / AMD)",                 "GPUs (NVIDIA / AMD)") \
  X(SecNvme, "Discos", "Drives") \
  X(SecRam,        "Memória RAM",                         "RAM") \
  X(Sensor,        "Sensor",                              "Sensor") \
  X(Current,       "Atual",                               "Current") \
  X(Min,           "Mín",                                 "Min") \
  X(Avg,           "Média",                               "Avg") \
  X(Max,           "Máx",                                 "Max") \
  X(Trend24h, "10 min", "10 min") \
  X(NoMatches,     "Nenhum sensor corresponde ao filtro.", "No sensors match the filter.") \
  X(Severity,      "Sev.",                                "Sev.") \
  X(Timestamp,     "Data/Hora",                           "Timestamp") \
  X(EventId,       "ID",                                  "ID") \
  X(Device,        "Dispositivo",                         "Device") \
  X(SevInfo,       "INFO",                                "INFO") \
  X(SevWarn,       "AVISO",                               "WARN") \
  X(SevCrit,       "CRÍTICO",                             "CRIT") \
  X(Decoder,       "Decodificação do Evento",             "Event Decoder") \
  X(ExpList,       "Exportar lista",                      "Export list") \
  X(ExpListDecoded,"Lista + decodificação",               "List + decoding") \
  X(ExpEvent,      "Exportar evento",                     "Export event") \
  X(ExpSaved,      "Salvo em:",                           "Saved to:") \
  X(ExpFailed,     "Não foi possível gravar em C:\\tmp.", "Could not write to C:\\tmp.") \
  X(SimulatedData, "DADOS SIMULADOS: não representam este computador.", "SIMULATED DATA: this is not from this computer.") \
  X(DataSource,    "Fonte: log System do Windows (Microsoft-Windows-WHEA-Logger) deste computador.", "Source: this computer's Windows System log (Microsoft-Windows-WHEA-Logger).") \
  X(NoSelection,   "Selecione um evento na tabela para ver os detalhes.", "Select an event in the table to see details.") \
  X(DevPcie,       "Dispositivo PCIe",                    "PCIe device") \
  X(Location,      "Localização (B:D.F)",                 "Location (B:D.F)") \
  X(VendorDevice,  "Vendor / Device ID",                  "Vendor / Device ID") \
  X(Description,   "Descrição decodificada",              "Decoded description") \
  X(AlertStatus,   "Status do alerta",                    "Alert status") \
  X(Sent,          "Enviado",                             "Sent") \
  X(Failed,        "Falhou",                              "Failed") \
  X(Disabled,      "Desativado",                          "Disabled") \
  X(Integrity,     "Hash SHA-256 de integridade",         "SHA-256 integrity hash") \
  X(Copy,          "Copiar",                              "Copy") \
  X(DescPcie,      "Erro de barramento PCIe reportado via WHEA (ID 17): TLP/DLLP corrigível detectado no link. Verifique cabo riser, slot e energia do dispositivo.", "PCIe bus error reported via WHEA (ID 17): correctable TLP/DLLP error detected on the link. Check riser cable, slot seating and device power.") \
  X(DescMce,       "Machine Check Exception fatal: falha de hardware não corrigível reportada pelo processador (banco MCA).", "Fatal Machine Check Exception: uncorrectable hardware fault reported by the processor (MCA bank).") \
  X(DescOther,     "Registro informativo do WHEA.", "Informational WHEA record.") \
  X(AerDetail,     "Status AER", "AER status") \
  X(NeedAdmin,     "Temperaturas da CPU indisponíveis: feche o app e abra como administrador (requer PawnIO).", "CPU temperatures unavailable: close the app and run it as administrator (needs PawnIO).") \
  X(DescCorrected, "Erro de hardware corrigido (ECC/cache). Nenhuma ação imediata, monitore a recorrência.", "Corrected hardware error (ECC/cache). No immediate action; watch for recurrence.") \
  X(CsvRec,        "CSV: Gravando",                       "CSV: Recording") \
  X(CsvIdle,       "CSV: Inativo",                        "CSV: Idle") \
  X(Alerts,        "Alertas",                             "Alerts") \
  X(Tray,          "Bandeja",                             "Tray") \
  X(Webhook,       "Webhook",                             "Webhook") \
  X(Syslog,        "Syslog",                              "Syslog") \
  X(Polling,       "Polling",                             "Polling") \
  X(SelfUsage,     "WheaSentinel",                        "WheaSentinel") \
  X(ExportTitle,   "Exportar Evidências",                 "Export Evidence") \
  X(ExportIntro,   "Gera o pacote de evidências do período selecionado (simulação).", "Builds the evidence package for the selected period (simulation).") \
  X(ExportHtml,    "Relatório HTML com selo SHA-256",     "HTML report with SHA-256 seal") \
  X(ExportZip,     "Pacote ZIP de evidências",            "Evidence ZIP package") \
  X(ExportCsv,     "Gravação CSV da telemetria",          "Telemetry CSV recording") \
  X(ExportRun,     "Gerar",                               "Generate") \
  X(ExportBusy,    "Gerando...",                          "Generating...") \
  X(ExportDone,    "Concluído. Arquivos simulados:",      "Done. Simulated files:") \
  X(ExportSeal,    "Selo SHA-256 do relatório",           "Report SHA-256 seal") \
  X(Close,         "Fechar",                              "Close") \
  X(SetTitle,      "Configurações",                       "Settings") \
  X(SetAlerts,     "Canais de alerta",                    "Alert channels") \
  X(SetBeep,       "Bipe sonoro",                         "Beep") \
  X(SetBalloon,    "Balão na bandeja do sistema",         "System tray balloon") \
  X(SetWebhook,    "Webhook JSON",                        "JSON Webhook") \
  X(SetSyslog,     "Syslog UDP",                          "Syslog UDP") \
  X(SetUrl,        "URL",                                 "URL") \
  X(SetHost,       "Host",                                "Host") \
  X(SetPort,       "Porta",                               "Port") \
  X(SetThresholds, "Limiares térmicos (°C)",              "Thermal thresholds (°C)") \
  X(SetWarn,       "Atenção",                             "Warning") \
  X(SetCrit,       "Crítico",                             "Critical") \
  X(SetGeneral,    "Geral",                               "General") \
  X(SetPolling,    "Intervalo de amostragem",             "Sampling interval") \
  X(SetCsv,        "Gravar telemetria em CSV",            "Record telemetry to CSV") \
  X(SetToTray,     "Minimizar para a bandeja ao fechar",  "Minimize to tray on close") \
  X(SetCpu,        "CPU",                                 "CPU") \
  X(SetGpu,        "GPU",                                 "GPU") \
  X(SetNvme,       "NVMe",                                "NVMe") \
  X(Detail24h, "Últimos 10 minutos", "Last 10 minutes") \
  X(DetailHint,    "Scroll = zoom · Arrastar = mover · Duplo clique = ajustar", "Scroll = zoom · Drag = pan · Double-click = fit") \
  X(Peaks,         "Picos",                               "Peaks") \
  X(HoursAgo, "minutos atrás", "minutes ago") \
  X(ThresholdWarn, "Atenção",                             "Warning") \
  X(ThresholdCrit, "Crítico",                             "Critical") \
  X(TrayShow,      "Abrir WheaSentinel",                  "Open WheaSentinel") \
  X(TrayToggle,    "Pausar / Retomar",                    "Pause / Resume") \
  X(TrayOsd,       "Alternar Modo OSD",                   "Toggle OSD Mode") \
  X(TrayExit,      "Sair",                                "Exit") \
  X(TrayNewEvent,  "Novo evento de hardware detectado",   "New hardware event detected") \
  X(OsdRightClick, "Clique direito: fechar",              "Right-click: close")

enum class S {
#define X(k, pt, en) k,
  WS_I18N_LIST(X)
#undef X
  Count_
};

inline Lang g_lang = Lang::PT;

// Retorna o texto traduzido para o idioma atual.
inline const char* tr(S key) {
  static const char* const table[][2] = {
#define X(k, pt, en) {pt, en},
      WS_I18N_LIST(X)
#undef X
  };
  return table[static_cast<int>(key)][static_cast<int>(g_lang)];
}

}  // namespace ws
