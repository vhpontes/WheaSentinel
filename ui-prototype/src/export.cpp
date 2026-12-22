// export.cpp - ver export.hpp.
#include "export.hpp"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>

#include "i18n.hpp"

namespace ws {
namespace {

const char* const kDefaultDir = "C:\\tmp";  // mesma pasta usada pelo WheaSentinel para logs e relatórios
std::string g_dir = kDefaultDir;
std::filesystem::path dirPath() { return std::filesystem::u8path(g_dir); }
const char* const kBom = "\xEF\xBB\xBF";

std::string formatTime(std::time_t t, const char* fmt) {
  std::tm tmv{};
  localtime_s(&tmv, &t);
  char b[32];
  std::strftime(b, sizeof b, fmt, &tmv);
  return b;
}

const char* severityName(Severity s) {
  return tr(s == Severity::Critical ? S::SevCrit : s == Severity::Warning ? S::SevWarn : S::SevInfo);
}

const char* alertName(bool enabled, bool tried, bool sent) {
  return tr(sent ? S::Sent : tried ? S::Failed : enabled ? S::NotSent : S::Disabled);
}

// Campo CSV entre aspas (aspas internas duplicadas).
std::string quoted(const std::string& v) {
  std::string r = "\"";
  for (char c : v) {
    if (c == '"') r += '"';
    r += c;
  }
  return r + '"';
}

// Abre C:\tmp\<nome>_<data_hora><ext>; path recebe o caminho completo.
std::ofstream openExport(const std::string& name, const char* ext, std::string& path) {
  std::error_code ec;
  std::filesystem::create_directories(dirPath(), ec);
  const auto fp = dirPath() / std::filesystem::u8path(name + "_" + formatTime(std::time(nullptr), "%Y%m%d_%H%M%S") + ext);
  path = fp.u8string();
  std::ofstream f(fp, std::ios::binary);
  if (f) f << kBom;
  return f;
}

}  // namespace

void SetExportDir(const std::string& dir) {
  std::string d = dir;
  while (d.size() > 3 && (d.back() == '\\' || d.back() == '/')) d.pop_back();  // sem barra final (mantém "C:\\")
  g_dir = d.empty() ? kDefaultDir : d;
}
std::string ExportDir() { return g_dir; }

bool ExportDirWritable(const std::string& dir, bool create) {
  if (dir.empty()) return false;
  std::error_code ec;
  const auto d = std::filesystem::u8path(dir);
  if (create) std::filesystem::create_directories(d, ec);
  if (ec || !std::filesystem::is_directory(d, ec)) return false;
  const auto probe = d / L".wheasentinel_write_test";
  {
    std::ofstream f(probe, std::ios::binary);
    if (!f) return false;
    f << "x";
  }
  std::filesystem::remove(probe, ec);
  return true;
}

const char* kindDesc(EventKind k) {
  switch (k) {
    case EventKind::PcieWhea17: return tr(S::DescPcie);
    case EventKind::MachineCheck: return tr(S::DescMce);
    case EventKind::Corrected: return tr(S::DescCorrected);
    default: return tr(S::DescOther);
  }
}

std::string ExportAuditCsv(const std::vector<const WheaEvent*>& rows, bool withDecoding, const Settings& st, bool simulated) {
  std::string path;
  std::ofstream f = openExport(withDecoding ? "WheaSentinel_WheaAudit_Detail" : "WheaSentinel_WheaAudit", ".csv", path);
  if (!f) return "";
  // Nos idiomas europeus o Excel espera ';' como separador.
  const char sep = g_lang == Lang::EN || g_lang == Lang::ZH || g_lang == Lang::JA ? ',' : ';';
  auto line = [&](const std::vector<std::string>& cells) {
    for (size_t i = 0; i < cells.size(); ++i) {
      if (i) f << sep;
      f << quoted(cells[i]);
    }
    f << "\r\n";
  };

  line({tr(simulated ? S::SimulatedData : S::DataSource)});
  std::vector<std::string> head = {tr(S::Severity), tr(S::Timestamp), tr(S::EventId), tr(S::Device)};
  if (withDecoding) {
    for (S k : {S::Location, S::VendorDevice, S::Description, S::AerDetail, S::Webhook, S::Syslog, S::Integrity}) head.push_back(tr(k));
  }
  line(head);
  for (const WheaEvent* e : rows) {
    std::vector<std::string> c = {severityName(e->sev), formatTime(e->epoch, "%Y-%m-%d %H:%M:%S"),
                                  std::to_string(e->id), e->device};
    if (withDecoding) {
      c.insert(c.end(), {e->bdf, e->vendorDevice, kindDesc(e->kind), e->detail, alertName(st.webhook, e->webhookTried, e->webhookSent),
                         alertName(st.syslog, false, e->syslogSent), e->hash});
    }
    line(c);
  }
  f.close();
  return f ? path : "";
}

std::string ExportReportHtml(const std::vector<const WheaEvent*>& rows, const std::vector<Sensor>& sensors, bool simulated) {
  std::string path;
  std::error_code ec;
  std::filesystem::create_directories(dirPath(), ec);
  const auto fp = dirPath() / std::filesystem::u8path("WheaSentinel_Report_" + formatTime(std::time(nullptr), "%Y%m%d_%H%M%S") + ".html");
  path = fp.u8string();
  std::ofstream f(fp, std::ios::binary);
  if (!f) return "";
  auto esc = [](const std::string& v) {
    std::string o;
    for (char c : v) o += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '"' ? "&quot;" : std::string(1, c);
    return o;
  };
  auto row = [&](const char* tag, const std::vector<std::string>& cells) {
    f << "<tr>";
    for (const auto& c : cells) f << '<' << tag << '>' << esc(c) << "</" << tag << '>';
    f << "</tr>";
  };
  auto num = [](float v, int dec) {
    char b[32];
    std::snprintf(b, sizeof b, "%.*f", dec, v);
    return std::string(b);
  };
  f << "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>WheaSentinel</title><style>"
       "body{background:#121417;color:#E6EDF3;font-family:'Segoe UI',sans-serif;margin:24px}"
       "table{border-collapse:collapse;width:100%}th,td{border-bottom:1px solid #2A2E35;padding:6px 10px;text-align:left;"
       "vertical-align:top;font-size:13px}th{color:#8B949E}</style></head><body><h1>WheaSentinel</h1><p>"
    << esc(tr(simulated ? S::SimulatedData : S::DataSource)) << "<br>" << formatTime(std::time(nullptr), "%Y-%m-%d %H:%M:%S")
    << "</p><h2>" << tr(S::Sensor) << " (24h)</h2><table>";
  row("th", {tr(S::Device), tr(S::Sensor), tr(S::Current), tr(S::Min), tr(S::Avg), tr(S::Max)});
  for (const Sensor& s : sensors)
    if (s.valid() && !s.name.empty())
      row("td", {s.device, s.name, num(s.cur, s.decimals) + " " + s.unit, num(s.mn, s.decimals), num(s.avg, s.decimals), num(s.mx, s.decimals)});
  f << "</table><h2>" << esc(tr(S::WheaAudit)) << " (" << rows.size() << ")</h2><table>";
  row("th", {tr(S::Severity), tr(S::Timestamp), tr(S::EventId), tr(S::Device), tr(S::Location), tr(S::VendorDevice), tr(S::AerDetail), tr(S::Integrity)});
  for (const WheaEvent* e : rows)
    row("td", {severityName(e->sev), formatTime(e->epoch, "%Y-%m-%d %H:%M:%S"), std::to_string(e->id), e->device, e->bdf,
               e->vendorDevice, e->detail, e->hash});
  f << "</table></body></html>";
  f.close();
  return f ? path : "";
}

std::string ExportEventTxt(const WheaEvent& e, const Settings& st, bool simulated) {
  std::string path;
  std::ofstream f = openExport("WheaSentinel_Event_" + std::to_string(e.id) + "_" + std::to_string(e.uid), ".txt", path);
  if (!f) return "";
  auto field = [&](S label, const std::string& v) { f << tr(label) << ": " << v << "\r\n"; };
  f << "WheaSentinel - " << tr(S::Decoder) << "\r\n" << tr(simulated ? S::SimulatedData : S::DataSource) << "\r\n\r\n";
  f << "RecordId: " << e.uid << "\r\n";
  field(S::Severity, severityName(e.sev));
  field(S::Timestamp, formatTime(e.epoch, "%Y-%m-%d %H:%M:%S"));
  field(S::EventId, std::to_string(e.id));
  field(S::DevPcie, e.device);
  field(S::Location, e.bdf);
  field(S::VendorDevice, e.vendorDevice);
  field(S::Description, kindDesc(e.kind));
  if (!e.detail.empty()) field(S::AerDetail, e.detail);
  field(S::Webhook, alertName(st.webhook, e.webhookTried, e.webhookSent));
  field(S::Syslog, alertName(st.syslog, false, e.syslogSent));
  field(S::Integrity, e.hash);
  f.close();
  return f ? path : "";
}

}  // namespace ws
