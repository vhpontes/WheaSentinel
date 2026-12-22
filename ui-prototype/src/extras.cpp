// extras.cpp - Persistência (configurações e histórico de 24 h), gravação CSV e webhook.
#include <windows.h>
#include <winhttp.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "export.hpp"
#include "i18n.hpp"
#include "telemetry.hpp"

namespace ws {
namespace {

const char* const kDir = "C:\\tmp";
const char* const kHistory = "C:\\tmp\\WheaSentinel_UI_history.txt";

std::wstring iniPath() {
  wchar_t exe[MAX_PATH] = {0};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  std::wstring p(exe);
  p.erase(p.find_last_of(L'\\') + 1);
  return p + L"whea_ui.ini";
}

std::wstring wide(const char* s) {
  const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  std::wstring w(n > 0 ? n - 1 : 0, L'\0');
  if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n);
  return w;
}

std::string jsonEscape(const std::string& v) {
  std::string r;
  for (char c : v) {
    if (c == '"' || c == '\\') r += '\\';
    if (static_cast<unsigned char>(c) >= 0x20) r += c;
  }
  return r;
}

// POST síncrono (chamado fora da thread da interface). true = resposta HTTP 2xx.
bool postJson(const std::wstring& url, const std::string& body) {
  URL_COMPONENTSW uc = {};
  uc.dwStructSize = sizeof uc;
  wchar_t host[256] = {0}, path[1024] = {0};
  uc.lpszHostName = host;
  uc.dwHostNameLength = 256;
  uc.lpszUrlPath = path;
  uc.dwUrlPathLength = 1024;
  if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return false;
  bool ok = false;
  HINTERNET s = WinHttpOpen(L"WheaSentinel", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!s) return false;
  WinHttpSetTimeouts(s, 5000, 5000, 5000, 5000);
  HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
  HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", path[0] ? path : L"/", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)
                  : nullptr;
  if (r && WinHttpSendRequest(r, L"Content-Type: application/json; charset=utf-8\r\n", static_cast<DWORD>(-1),
                              const_cast<char*>(body.data()), static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0) &&
      WinHttpReceiveResponse(r, nullptr)) {
    DWORD status = 0, len = sizeof status;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &len,
                        WINHTTP_NO_HEADER_INDEX);
    ok = status >= 200 && status < 300;
  }
  if (r) WinHttpCloseHandle(r);
  if (c) WinHttpCloseHandle(c);
  WinHttpCloseHandle(s);
  return ok;
}

}  // namespace

// ---- Configurações -----------------------------------------------------------
void Telemetry::loadSettings() {
  const std::wstring p = iniPath();
  auto num = [&](const wchar_t* k, int def) { return static_cast<int>(GetPrivateProfileIntW(L"ui", k, def, p.c_str())); };
  Settings& s = settings;
  s.beep = num(L"beep", s.beep) != 0;
  s.trayBalloon = num(L"balloon", s.trayBalloon) != 0;
  s.webhook = num(L"webhook", 0) != 0;
  s.csvRecording = num(L"csv", 0) != 0;
  s.minimizeToTray = num(L"toTray", s.minimizeToTray) != 0;
  s.pollingMs = std::max(500, num(L"pollingMs", s.pollingMs));
  s.cpuWarn = static_cast<float>(num(L"cpuWarn", static_cast<int>(s.cpuWarn)));
  s.cpuCrit = static_cast<float>(num(L"cpuCrit", static_cast<int>(s.cpuCrit)));
  s.gpuWarn = static_cast<float>(num(L"gpuWarn", static_cast<int>(s.gpuWarn)));
  s.gpuCrit = static_cast<float>(num(L"gpuCrit", static_cast<int>(s.gpuCrit)));
  s.nvmeWarn = static_cast<float>(num(L"nvmeWarn", static_cast<int>(s.nvmeWarn)));
  s.nvmeCrit = static_cast<float>(num(L"nvmeCrit", static_cast<int>(s.nvmeCrit)));
  wchar_t url[160] = {0};
  GetPrivateProfileStringW(L"ui", L"webhookUrl", L"", url, 160, p.c_str());
  WideCharToMultiByte(CP_UTF8, 0, url, -1, s.webhookUrl, sizeof s.webhookUrl - 1, nullptr, nullptr);
  wchar_t dir[260] = {0};
  GetPrivateProfileStringW(L"ui", L"exportDir", L"", dir, 260, p.c_str());
  if (dir[0]) WideCharToMultiByte(CP_UTF8, 0, dir, -1, s.exportDir, sizeof s.exportDir - 1, nullptr, nullptr);
  SetExportDir(s.exportDir);
  const int lang = num(L"lang", -1);  // idioma escolhido; ausente = o do Windows
  if (lang >= 0 && lang < kLangCount) g_lang = static_cast<Lang>(lang);
}

void Telemetry::saveSettings() const {
  const std::wstring p = iniPath();
  auto put = [&](const wchar_t* k, const std::wstring& v) { WritePrivateProfileStringW(L"ui", k, v.c_str(), p.c_str()); };
  auto num = [&](const wchar_t* k, int v) { put(k, std::to_wstring(v)); };
  const Settings& s = settings;
  num(L"beep", s.beep);
  num(L"balloon", s.trayBalloon);
  num(L"webhook", s.webhook);
  num(L"csv", s.csvRecording);
  num(L"toTray", s.minimizeToTray);
  num(L"pollingMs", s.pollingMs);
  num(L"cpuWarn", static_cast<int>(s.cpuWarn));
  num(L"cpuCrit", static_cast<int>(s.cpuCrit));
  num(L"gpuWarn", static_cast<int>(s.gpuWarn));
  num(L"gpuCrit", static_cast<int>(s.gpuCrit));
  num(L"nvmeWarn", static_cast<int>(s.nvmeWarn));
  num(L"nvmeCrit", static_cast<int>(s.nvmeCrit));
  put(L"webhookUrl", wide(s.webhookUrl));
  put(L"exportDir", wide(s.exportDir));
  num(L"lang", static_cast<int>(g_lang));
}

// ---- Histórico de 24 h ---------------------------------------------------------
// Uma linha por sensor: dispositivo TAB nome TAB último-bucket TAB "média,mín,máx;..." (vazio = sem leitura).
void Telemetry::saveHistory() const {
  if (simSensors_) return;
  std::error_code ec;
  std::filesystem::create_directories(kDir, ec);
  const std::string tmp = std::string(kHistory) + ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary);
    if (!f) return;
    for (const Sensor& s : sensors) {
      if (s.hist.empty() || s.name.empty()) continue;
      f << s.device << '\t' << s.name << '\t' << s.bucket << '\t';
      for (size_t i = 0; i < s.hist.size(); ++i) {
        if (!std::isnan(s.hist[i])) f << s.hist[i] << ',' << s.lo[i] << ',' << s.hi[i];
        f << ';';
      }
      f << '\n';
    }
    if (!f) return;
  }
  MoveFileExA(tmp.c_str(), kHistory, MOVEFILE_REPLACE_EXISTING);
}

void Telemetry::loadHistory() {
  std::ifstream f(kHistory, std::ios::binary);
  std::string line;
  const int64_t now = static_cast<int64_t>(std::time(nullptr)) / kBucketSec;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string dev, name, bucket, data;
    if (!std::getline(in, dev, '\t') || !std::getline(in, name, '\t') || !std::getline(in, bucket, '\t') || !std::getline(in, data))
      continue;
    const int64_t last = std::strtoll(bucket.c_str(), nullptr, 10);
    if (last > now || now - last >= kHistN) continue;  // velho demais (ou relógio atrasado)
    for (Sensor& s : sensors) {
      if (s.device != dev || s.name != name || !s.hist.empty()) continue;
      std::istringstream cells(data);
      std::string cell;
      while (std::getline(cells, cell, ';')) {
        float a = NAN, mn = NAN, mx = NAN;
        if (std::sscanf(cell.c_str(), "%f,%f,%f", &a, &mn, &mx) != 3) a = mn = mx = NAN;
        s.hist.push_back(a);
        s.lo.push_back(mn);
        s.hi.push_back(mx);
      }
      s.bucket = last;
      s.samples = 1000000;  // o último bucket carregado já está fechado
      break;
    }
  }
}

// ---- CSV -----------------------------------------------------------------------
void Telemetry::writeCsv() {
  const int64_t now = static_cast<int64_t>(std::time(nullptr));
  if (!settings.csvRecording || simSensors_ || tickCount_ < 3 || now - lastCsv_ < 5) return;  // nas 1as leituras faltam colunas
  std::string head = "timestamp";
  for (const Sensor& s : sensors)
    if (s.valid()) head += ",\"" + s.device + " " + s.name + " (" + s.unit + ")\"";
  const std::time_t t = static_cast<std::time_t>(now);
  std::tm tmv{};
  localtime_s(&tmv, &t);
  char day[16], stamp[32], clock[16];
  std::strftime(day, sizeof day, "%Y%m%d", &tmv);
  std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &tmv);
  std::strftime(clock, sizeof clock, "%H%M%S", &tmv);
  // Arquivo novo ao abrir, ao virar o dia e quando o conjunto de colunas muda.
  const bool fresh = csvPath_.empty() || csvDay_ != day || csvHead_ != head ||
                     std::filesystem::u8path(csvPath_).parent_path() != std::filesystem::u8path(ExportDir());
  if (fresh) {
    std::error_code ec;
    const auto dirp = std::filesystem::u8path(ExportDir());
    std::filesystem::create_directories(dirp, ec);
    csvPath_ = (dirp / std::filesystem::u8path(std::string("WheaSentinel_Telemetry_") + day + "_" + clock + ".csv")).u8string();
    csvDay_ = day;
    csvHead_ = head;
  }
  std::ofstream f(std::filesystem::u8path(csvPath_), std::ios::binary | std::ios::app);
  if (!f) return;
  if (fresh) f << "\xEF\xBB\xBF" << head << "\r\n";
  f << stamp;
  for (const Sensor& s : sensors)
    if (s.valid()) f << ',' << s.cur;
  f << "\r\n";
  lastCsv_ = now;
}

// ---- Webhook -----------------------------------------------------------------
void Telemetry::dispatchWebhook(size_t count, bool test) {
  if (!test && (!settings.webhook || simEvents_)) return;
  if (!settings.webhookUrl[0] || (!test && (count == 0 || events.empty()))) return;
  char host[MAX_COMPUTERNAME_LENGTH + 1] = {0};
  DWORD len = sizeof host;
  GetComputerNameA(host, &len);
  const WheaEvent* first = nullptr;  // o mais novo que não é filtrado
  if (!test)
    for (const WheaEvent& e : events)
      if (!e.ignored) { first = &e; break; }
  if (!test && !first) return;
  std::string summary = "Teste de alerta do WheaSentinel";
  std::string body = "{\"source\":\"WheaSentinel\",\"host\":\"" + jsonEscape(host) + "\"";
  if (!test) {
    const WheaEvent& e = *first;
    summary = "WHEA " + std::to_string(e.id) + ": " + e.device + " (" + std::to_string(count) + ")";
    body += ",\"event_id\":" + std::to_string(e.id) + ",\"new_events\":" + std::to_string(count) + ",\"hardware_id\":\"" +
            jsonEscape(e.vendorDevice) + "\",\"location\":\"" + jsonEscape(e.bdf) + "\",\"sha256\":\"" + e.hash + "\"";
  }
  body += ",\"summary\":\"" + jsonEscape(summary) + "\",\"content\":\"" + jsonEscape("[WheaSentinel | " + std::string(host) + "] " + summary) + "\"}";
  Pending p;
  if (!test)
    for (WheaEvent& e : events) {
      if (p.uids.size() >= count) break;
      if (e.ignored) continue;
      p.uids.push_back(e.uid);
    }
  p.test = test;
  p.ok = std::async(std::launch::async, postJson, wide(settings.webhookUrl), body);
  pending_.push_back(std::move(p));
}

void Telemetry::pollWebhook() {
  for (size_t i = 0; i < pending_.size();) {
    Pending& p = pending_[i];
    if (p.ok.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { ++i; continue; }
    const bool ok = p.ok.get();
    if (p.test) webhookTest = ok ? 1 : -1;
    for (uint64_t uid : p.uids)
      for (WheaEvent& e : events)
        if (e.uid == uid) {
          e.webhookSent = ok;
          e.webhookTried = true;
        }
    pending_.erase(pending_.begin() + i);
  }
}

}  // namespace ws
