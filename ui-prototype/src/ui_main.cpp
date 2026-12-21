#include "ui_main.hpp"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ctime>
#include <numeric>

#include "i18n.hpp"
#include "imgui.h"
#include "implot.h"

namespace ws {
namespace {

// ---- Paleta (spec) ---------------------------------------------------------
constexpr ImVec4 rgb(unsigned hex, float a = 1.0f) {
  return ImVec4(((hex >> 16) & 0xFF) / 255.0f, ((hex >> 8) & 0xFF) / 255.0f, (hex & 0xFF) / 255.0f, a);
}
const ImVec4 kBg      = rgb(0x121417);
const ImVec4 kCard    = rgb(0x1B1E23);
const ImVec4 kBorder  = rgb(0x2A2E35);
const ImVec4 kText    = rgb(0xE6EDF3);
const ImVec4 kDim     = rgb(0x8B949E);
const ImVec4 kGreen   = rgb(0x2EA043);
const ImVec4 kAmber   = rgb(0xD29922);
const ImVec4 kRed     = rgb(0xF85149);
const ImVec4 kCyan    = rgb(0x58A6FF);

ImFont* g_fontUi = nullptr;
ImFont* g_fontMono = nullptr;
ImFont* g_fontBig = nullptr;  // Consolas grande (KPIs)
ImFont* g_langFonts[kLangCount][3] = {};  // [idioma][ui, mono, big]; os globais acima apontam para o idioma atual

void SelectLangFonts() {
  const int i = static_cast<int>(g_lang);
  g_fontUi = g_langFonts[i][0];
  g_fontMono = g_langFonts[i][1];
  g_fontBig = g_langFonts[i][2];
  ImGui::GetIO().FontDefault = g_fontUi;
}

ImU32 col(const ImVec4& c, float a = -1.0f) {
  ImVec4 v = c;
  if (a >= 0) v.w = a;
  return ImGui::ColorConvertFloat4ToU32(v);
}

ImVec4 statusColor(float v, float warn, float crit) {
  if (crit > 0 && v >= crit) return kRed;
  if (warn > 0 && v >= warn) return kAmber;
  return kGreen;
}

bool icontains(const std::string& h, const char* needle) {
  if (!*needle) return true;
  auto lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
  std::string a(h), b(needle);
  std::transform(a.begin(), a.end(), a.begin(), lower);
  std::transform(b.begin(), b.end(), b.begin(), lower);
  return a.find(b) != std::string::npos;
}

// Texto com a fonte monoespaçada (valores numéricos, IDs, hashes).
template <typename... A>
void monoText(const ImVec4& c, const char* fmt, A... a) {
  ImGui::PushFont(g_fontMono);
  ImGui::PushStyleColor(ImGuiCol_Text, c);
  ImGui::Text(fmt, a...);
  ImGui::PopStyleColor();
  ImGui::PopFont();
}

void dimText(const char* t) { ImGui::TextColored(kDim, "%s", t); }

// Barra de progresso estilizada (cantos arredondados, cor por limiar).
void styledBar(float frac, const ImVec4& c, float height = 8.0f) {
  ImVec2 p = ImGui::GetCursorScreenPos();
  float w = ImGui::GetContentRegionAvail().x;
  ImDrawList* dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled(p, ImVec2(p.x + w, p.y + height), col(kBorder), height * 0.5f);
  dl->AddRectFilled(p, ImVec2(p.x + w * std::clamp(frac, 0.0f, 1.0f), p.y + height), col(c), height * 0.5f);
  ImGui::Dummy(ImVec2(w, height));
}

// Badge de severidade desenhado com ImDrawList.
void severityBadge(ImDrawList* dl, ImVec2 p, Severity s, float w = 58, float h = 18) {
  ImVec4 c = s == Severity::Critical ? kRed : s == Severity::Warning ? kAmber : kCyan;
  const char* t = tr(s == Severity::Critical ? S::SevCrit : s == Severity::Warning ? S::SevWarn : S::SevInfo);
  dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), col(c, 0.18f), h * 0.5f);
  dl->AddRect(p, ImVec2(p.x + w, p.y + h), col(c, 0.55f), h * 0.5f);
  ImVec2 ts = ImGui::CalcTextSize(t);
  dl->AddText(ImVec2(p.x + (w - ts.x) * 0.5f, p.y + (h - ts.y) * 0.5f), col(c), t);
}

std::string fmtVal(const Sensor& s, float v) {
  char b[48];
  std::snprintf(b, sizeof b, "%.*f %s", s.decimals, v, s.unit);
  return b;
}

const char* kindDesc(EventKind k) {
  switch (k) {
    case EventKind::PcieWhea17: return tr(S::DescPcie);
    case EventKind::MachineCheck: return tr(S::DescMce);
    case EventKind::Throttle: return tr(S::DescThrottle);
    default: return tr(S::DescCorrected);
  }
}


const char* kindAction(EventKind k) {
  switch (k) {
    case EventKind::PcieWhea17: return tr(S::ActPcie);
    case EventKind::MachineCheck: return tr(S::ActMce);
    case EventKind::Throttle: return tr(S::ActThrottle);
    default: return tr(S::ActCorrected);
  }
}

float uiScale() { return ImGui::GetIO().FontGlobalScale; }

// ---- Tempo relativo ("há 12 min") ------------------------------------------
std::string durText(int64_t sec) {
  char b[32];
  if (sec < 60) return tr(S::RelNow);
  if (sec < 3600) std::snprintf(b, sizeof b, tr(S::DurMin), static_cast<int>(sec / 60));
  else if (sec < 48 * 3600) std::snprintf(b, sizeof b, tr(S::DurHour), static_cast<int>(sec / 3600));
  else std::snprintf(b, sizeof b, tr(S::DurDay), static_cast<int>(sec / 86400));
  return b;
}
std::string relTime(int64_t epoch) {
  const int64_t sec = std::max<int64_t>(0, static_cast<int64_t>(std::time(nullptr)) - epoch);
  if (sec < 60) return tr(S::RelNow);
  char b[48];
  std::snprintf(b, sizeof b, tr(S::RelAgo), durText(sec).c_str());
  return b;
}

// Corta o texto com reticências para caber em maxW pixels (UTF-8 seguro).
std::string ellipsize(const std::string& t, float maxW) {
  if (ImGui::CalcTextSize(t.c_str()).x <= maxW) return t;
  std::string r = t;
  while (!r.empty()) {
    while (!r.empty() && (static_cast<unsigned char>(r.back()) & 0xC0) == 0x80) r.pop_back();
    if (!r.empty()) r.pop_back();
    const std::string c = r + "\xE2\x80\xA6";
    if (ImGui::CalcTextSize(c.c_str()).x <= maxW) return c;
  }
  return "\xE2\x80\xA6";
}

// ---- Ícones de estado: a FORMA diferencia o estado (não depende só da cor) --
// OK = círculo + visto | Atenção = triângulo + ! | Falha = quadrado + X | N/D = círculo vazado + traço
ImVec4 cellColor(Cell c) { return c == Cell::Ok ? kGreen : c == Cell::Warn ? kAmber : c == Cell::Fail ? kRed : kDim; }
const char* cellName(Cell c) {
  return tr(c == Cell::Ok ? S::CellOk : c == Cell::Warn ? S::CellWarn : c == Cell::Fail ? S::CellFail : S::CellNA);
}
Cell healthCell(Health h) { return h == Health::Healthy ? Cell::Ok : h == Health::Attention ? Cell::Warn : Cell::Fail; }
const char* healthName(Health h) {
  return tr(h == Health::Healthy ? S::StHealthy : h == Health::Attention ? S::StAttention : S::StCritical);
}

void stateIcon(ImDrawList* dl, ImVec2 c, float r, Cell s) {
  const ImVec4 v = cellColor(s);
  const ImU32 cc = col(v);
  const float t = std::max(1.5f, r * 0.18f);
  switch (s) {
    case Cell::Ok: {
      dl->AddCircleFilled(c, r, col(v, 0.20f));
      dl->AddCircle(c, r, cc, 0, t * 0.8f);
      const ImVec2 pts[3] = {{c.x - r * 0.45f, c.y + r * 0.02f}, {c.x - r * 0.10f, c.y + r * 0.38f}, {c.x + r * 0.50f, c.y - r * 0.36f}};
      dl->AddPolyline(pts, 3, cc, ImDrawFlags_None, t);
      break;
    }
    case Cell::Warn: {
      const ImVec2 a(c.x, c.y - r), b(c.x - r * 1.05f, c.y + r * 0.8f), d(c.x + r * 1.05f, c.y + r * 0.8f);
      dl->AddTriangleFilled(a, b, d, col(v, 0.20f));
      dl->AddTriangle(a, b, d, cc, t * 0.8f);
      dl->AddLine(ImVec2(c.x, c.y - r * 0.28f), ImVec2(c.x, c.y + r * 0.22f), cc, t);
      dl->AddCircleFilled(ImVec2(c.x, c.y + r * 0.52f), t * 0.7f, cc);
      break;
    }
    case Cell::Fail: {
      dl->AddRectFilled(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), cc, r * 0.3f);
      const float k = r * 0.42f;
      dl->AddLine(ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k), col(kBg), t);
      dl->AddLine(ImVec2(c.x - k, c.y + k), ImVec2(c.x + k, c.y - k), col(kBg), t);
      break;
    }
    default:
      dl->AddCircle(c, r, cc, 0, t * 0.8f);
      dl->AddLine(ImVec2(c.x - r * 0.45f, c.y), ImVec2(c.x + r * 0.45f, c.y), cc, t);
      break;
  }
}

// ---- Sparklines dos cartões KPI (ImDrawList puro: leves e sem ImPlot) -------
void sparkBg(ImDrawList* dl, ImVec2 p, ImVec2 sz) {
  dl->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), col(kBg, 0.55f), 4.0f);
}
void sparkLine(ImDrawList* dl, ImVec2 p, ImVec2 sz, const float* v, int n, const ImVec4& c) {
  sparkBg(dl, p, sz);
  if (n < 2) return;
  float mn = FLT_MAX, mx = -FLT_MAX;
  for (int i = 0; i < n; ++i) { mn = std::min(mn, v[i]); mx = std::max(mx, v[i]); }
  if (mx - mn < 1e-3f) { mx = mn + 1.0f; }
  const float padY = 3.0f, bottom = p.y + sz.y - padY;
  std::vector<ImVec2> pts(n);
  for (int i = 0; i < n; ++i)
    pts[i] = ImVec2(p.x + sz.x * i / (n - 1), bottom - (v[i] - mn) / (mx - mn) * (sz.y - 2 * padY));
  for (int i = 0; i + 1 < n; ++i)
    dl->AddQuadFilled(pts[i], pts[i + 1], ImVec2(pts[i + 1].x, bottom), ImVec2(pts[i].x, bottom), col(c, 0.16f));
  dl->AddPolyline(pts.data(), n, col(c), ImDrawFlags_None, 1.6f);
  dl->AddCircleFilled(pts[n - 1], 2.6f, col(c));
}
void sparkBars(ImDrawList* dl, ImVec2 p, ImVec2 sz, const float* v, int n, const ImVec4& c) {
  sparkBg(dl, p, sz);
  float mx = 1.0f;
  for (int i = 0; i < n; ++i) mx = std::max(mx, v[i]);
  const float bw = sz.x / n, bottom = p.y + sz.y - 2.0f;
  for (int i = 0; i < n; ++i) {
    if (v[i] <= 0) { dl->AddRectFilled(ImVec2(p.x + i * bw + 1, bottom - 1), ImVec2(p.x + (i + 1) * bw - 1, bottom), col(kBorder)); continue; }
    const float h = std::max(2.0f, (v[i] / mx) * (sz.y - 6.0f));
    dl->AddRectFilled(ImVec2(p.x + i * bw + 1, bottom - h), ImVec2(p.x + (i + 1) * bw - 1, bottom), col(c, i == n - 1 ? 1.0f : 0.75f), 1.0f);
  }
}


// ---- Exportação (arquivos reais com os dados simulados) --------------------
std::string stampNow() {
  std::time_t t = std::time(nullptr);
  std::tm tmv{};
#ifdef _WIN32
  localtime_s(&tmv, &t);
#else
  localtime_r(&t, &tmv);
#endif
  char b[32];
  std::strftime(b, sizeof b, "%Y%m%d_%H%M%S", &tmv);
  return b;
}
std::string csvEsc(const std::string& v) {
  std::string o = "\"";
  for (char c : v) { if (c == '"') o += '"'; o += c; }
  return o + "\"";
}
std::string htmlEsc(const std::string& v) {
  std::string o;
  for (char c : v) {
    switch (c) { case '&': o += "&amp;"; break; case '<': o += "&lt;"; break; case '>': o += "&gt;"; break;
                 case '"': o += "&quot;"; break; default: o += c; }
  }
  return o;
}
const char* sevName(Severity s) {
  return tr(s == Severity::Critical ? S::SevCrit : s == Severity::Warning ? S::SevWarn : S::SevInfo);
}
const char* sevCss(Severity s) { return s == Severity::Critical ? "#F85149" : s == Severity::Warning ? "#D29922" : "#58A6FF"; }
const char* kHtmlHead =
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>WheaSentinel</title><style>"
    "body{background:#121417;color:#E6EDF3;font-family:'Segoe UI',sans-serif;margin:24px}"
    "h1{font-size:20px}h2{font-size:15px;color:#58A6FF;margin-top:22px}.dim{color:#8B949E}"
    "table{border-collapse:collapse;width:100%}th,td{border-bottom:1px solid #2A2E35;padding:6px 10px;text-align:left}"
    "th{color:#8B949E;font-weight:600}.mono{font-family:Consolas,monospace}"
    ".card{background:#1B1E23;border:1px solid #2A2E35;border-radius:6px;padding:12px 16px;margin:12px 0}"
    ".badge{border:1px solid;border-radius:10px;padding:1px 8px;font-size:12px}</style></head><body>";

void htmlEventBlock(std::ofstream& f, const WheaEvent& e, const Settings& st) {
  f << "<div class=\"card\"><span class=\"badge\" style=\"color:" << sevCss(e.sev) << "\">" << sevName(e.sev)
    << "</span> <span class=\"mono dim\">ID " << e.id << " · " << e.timestamp << "</span>"
    << "<p><b>" << tr(S::DevPcie) << ":</b> " << htmlEsc(e.device) << "<br><b>" << tr(S::Location) << ":</b> <span class=\"mono\">"
    << htmlEsc(e.bdf) << "</span><br><b>" << tr(S::VendorDevice) << ":</b> <span class=\"mono\">" << htmlEsc(e.vendorDevice)
    << "</span></p><p><b>" << tr(S::Description) << ":</b> " << htmlEsc(kindDesc(e.kind)) << "</p><p><b>" << tr(S::AlertStatus)
    << ":</b> " << tr(S::Webhook) << " " << tr(!st.webhook ? S::Disabled : e.webhookSent ? S::Sent : S::Failed) << " · "
    << tr(S::Syslog) << " " << tr(!st.syslog ? S::Disabled : e.syslogSent ? S::Sent : S::Failed) << "</p><p><b>"
    << tr(S::Integrity) << ":</b><br><span class=\"mono dim\">" << e.hash << "</span></p></div>";
}

}  // namespace

// ============================================================================
// Tema e fontes
// ============================================================================
bool FileExists(const char* path) {
  std::error_code ec;
  return std::filesystem::exists(path, ec);
}

// Divide uma lista de faixas (pares inclusivos, terminada em 0) em: abaixo de 0x2E80 (Latim, cirílico, símbolos: vêm
// da Segoe UI / Consolas) e de 0x2E80 em diante (CJK: vêm da fonte CJK mesclada).
void SplitRanges(const ImVector<ImWchar>& all, ImVector<ImWchar>& low, ImVector<ImWchar>& cjk) {
  const ImWchar kSplit = 0x2E80;
  for (int i = 0; all[i] != 0; i += 2) {
    const ImWchar a = all[i], b = all[i + 1];
    if (b < kSplit) { low.push_back(a); low.push_back(b); }
    else if (a >= kSplit) { cjk.push_back(a); cjk.push_back(b); }
    else { low.push_back(a); low.push_back(kSplit - 1); cjk.push_back(kSplit); cjk.push_back(b); }
  }
  low.push_back(0);
  cjk.push_back(0);
}

void SetupThemeAndFonts() {
  ImGuiIO& io = ImGui::GetIO();
  static const ImWchar baseRanges[] = {0x0020, 0x00FF, 0x0152, 0x0153, 0x2010, 0x2026, 0x2190, 0x2193, 0x2713, 0x2717, 0};
  ImFontConfig cfg;
  cfg.OversampleH = 2;
  cfg.OversampleV = 1;

  // Fontes CJK do Windows (índice 0 do .ttc). Se faltarem, o texto CJK aparece como '?'.
  const char* zhFont = FileExists("C:\\Windows\\Fonts\\msyh.ttc") ? "C:\\Windows\\Fonts\\msyh.ttc" : nullptr;
  const char* jaFont = FileExists("C:\\Windows\\Fonts\\YuGothR.ttc")  ? "C:\\Windows\\Fonts\\YuGothR.ttc"
                     : FileExists("C:\\Windows\\Fonts\\meiryo.ttc") ? "C:\\Windows\\Fonts\\meiryo.ttc" : nullptr;

  static ImVector<ImWchar> lowRanges[kLangCount], cjkRanges[kLangCount];  // precisam viver até o Build do atlas
  ImFont* fallback = nullptr;
  for (int li = 0; li < kLangCount; ++li) {
    const Lang L = static_cast<Lang>(li);
    // Glifos realmente usados pelas strings deste idioma (e pelos rótulos do seletor).
    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(baseRanges);
    if (L == Lang::RU) builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
    for (int k = 0; k < static_cast<int>(S::Count_); ++k) builder.AddText(trLang(static_cast<S>(k), L));
    for (int l2 = 0; l2 < kLangCount; ++l2) builder.AddText(langLabel(static_cast<Lang>(l2)));
    ImVector<ImWchar> all;
    builder.BuildRanges(&all);
    SplitRanges(all, lowRanges[li], cjkRanges[li]);

    const char* cjkFile = (L == Lang::ZH) ? zhFont : (L == Lang::JA) ? jaFont : nullptr;
    auto make = [&](const char* latin, float size) -> ImFont* {
      ImFont* f = io.Fonts->AddFontFromFileTTF(latin, size, &cfg, lowRanges[li].Data);
      if (f && cjkFile && cjkRanges[li].Size > 1) {
        ImFontConfig merge = cfg;
        merge.MergeMode = true;
        io.Fonts->AddFontFromFileTTF(cjkFile, size, &merge, cjkRanges[li].Data);
      }
      return f;
    };
    g_langFonts[li][0] = make("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f);
    g_langFonts[li][1] = make("C:\\Windows\\Fonts\\consola.ttf", 15.0f);
    g_langFonts[li][2] = make("C:\\Windows\\Fonts\\consola.ttf", 26.0f);
    if (!g_langFonts[li][0]) {  // fallback se as fontes não existirem
      if (!fallback) fallback = io.Fonts->AddFontDefault();
      g_langFonts[li][0] = fallback;
    }
    if (!g_langFonts[li][1]) g_langFonts[li][1] = g_langFonts[li][0];
    if (!g_langFonts[li][2]) g_langFonts[li][2] = g_langFonts[li][0];
  }
  SelectLangFonts();

  ImGuiStyle& st = ImGui::GetStyle();
  st.WindowRounding = 6.0f;
  st.ChildRounding = 6.0f;
  st.FrameRounding = 4.0f;
  st.PopupRounding = 6.0f;
  st.GrabRounding = 4.0f;
  st.ScrollbarRounding = 6.0f;
  st.TabRounding = 4.0f;
  st.WindowPadding = ImVec2(12, 10);
  st.FramePadding = ImVec2(10, 5);
  st.ItemSpacing = ImVec2(8, 7);
  st.ItemInnerSpacing = ImVec2(6, 4);
  st.CellPadding = ImVec2(6, 3);
  st.ScrollbarSize = 8.0f;  // barras discretas
  st.FrameBorderSize = 0.0f;
  st.ChildBorderSize = 1.0f;
  st.WindowBorderSize = 1.0f;
  st.PopupBorderSize = 1.0f;

  ImVec4* c = st.Colors;
  c[ImGuiCol_Text] = kText;
  c[ImGuiCol_TextDisabled] = kDim;
  c[ImGuiCol_WindowBg] = kBg;
  c[ImGuiCol_ChildBg] = kCard;
  c[ImGuiCol_PopupBg] = rgb(0x171A1E);
  c[ImGuiCol_Border] = kBorder;
  c[ImGuiCol_FrameBg] = rgb(0x14171B);
  c[ImGuiCol_FrameBgHovered] = rgb(0x20242A);
  c[ImGuiCol_FrameBgActive] = rgb(0x262B32);
  c[ImGuiCol_TitleBg] = kCard;
  c[ImGuiCol_TitleBgActive] = kCard;
  c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
  c[ImGuiCol_ScrollbarGrab] = rgb(0x3A3F47);
  c[ImGuiCol_ScrollbarGrabHovered] = rgb(0x4A515B);
  c[ImGuiCol_ScrollbarGrabActive] = kCyan;
  c[ImGuiCol_CheckMark] = kCyan;
  c[ImGuiCol_SliderGrab] = kCyan;
  c[ImGuiCol_SliderGrabActive] = rgb(0x79B8FF);
  c[ImGuiCol_Button] = rgb(0x23272E);
  c[ImGuiCol_ButtonHovered] = rgb(0x2D333B);
  c[ImGuiCol_ButtonActive] = rgb(0x38404A);
  c[ImGuiCol_Header] = rgb(0x58A6FF, 0.14f);
  c[ImGuiCol_HeaderHovered] = rgb(0x58A6FF, 0.22f);
  c[ImGuiCol_HeaderActive] = rgb(0x58A6FF, 0.32f);
  c[ImGuiCol_Separator] = kBorder;
  c[ImGuiCol_TableHeaderBg] = rgb(0x171A1E);
  c[ImGuiCol_TableBorderStrong] = kBorder;
  c[ImGuiCol_TableBorderLight] = rgb(0x23272E);
  c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
  c[ImGuiCol_TableRowBgAlt] = rgb(0xFFFFFF, 0.02f);
  c[ImGuiCol_TextSelectedBg] = rgb(0x58A6FF, 0.35f);
  c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.6f);

  // ImPlot: gráficos integrados ao tema
  ImPlotStyle& ps = ImPlot::GetStyle();
  ps.Colors[ImPlotCol_PlotBg] = rgb(0x14171B);
  ps.Colors[ImPlotCol_PlotBorder] = kBorder;
  ps.Colors[ImPlotCol_FrameBg] = ImVec4(0, 0, 0, 0);
  ps.Colors[ImPlotCol_AxisGrid] = rgb(0xFFFFFF, 0.07f);
  ps.Colors[ImPlotCol_AxisText] = kDim;
  ps.Colors[ImPlotCol_Crosshairs] = rgb(0xFFFFFF, 0.35f);
  ps.PlotPadding = ImVec2(0, 0);
  ps.LineWeight = 1.5f;
}

// ============================================================================
// Filtro
// ============================================================================
bool UiMain::matches(const std::string& a, const std::string& b) const {
  return icontains(a, filter_) || (!b.empty() && icontains(b, filter_));
}

// ============================================================================
// Frame principal
// ============================================================================
void UiMain::render(float dt) {
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->WorkPos);
  ImGui::SetNextWindowSize(vp->WorkSize);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::Begin("##root", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus);
  ImGui::PopStyleVar(2);

  // Versão compacta (janela pequena / celular): uma coluna rolável, KPIs 2x2, matriz sem valores numéricos.
  const bool compact = ImGui::GetContentRegionAvail().x < 1100.0f * uiScale();
  if (compact) drawLayoutCompact();
  else drawLayoutWide();

  drawModals(dt);
  ImGui::End();
}

void UiMain::drawLayoutWide() {
  drawHeader();
  drawStatusBanner(false);
  drawKpiRow(false);

  const float footerH = 30.0f;
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float bodyH = std::max(200.0f, avail.y - footerH - ImGui::GetStyle().ItemSpacing.y);
  const float sp = ImGui::GetStyle().ItemSpacing.x;
  const float leftW = std::floor((avail.x - sp) * 0.65f);  // 65% / 35%
  const float rightW = avail.x - sp - leftW;

  drawTelemetry(leftW, bodyH);
  ImGui::SameLine();
  ImGui::BeginGroup();
  const float evH = std::floor(bodyH * 0.52f);
  drawEvents(rightW, evH);
  drawEventDetails(bodyH - evH - ImGui::GetStyle().ItemSpacing.y);
  ImGui::EndGroup();

  drawFooter(false);
}

void UiMain::drawLayoutCompact() {
  drawHeaderCompact();
  const float footerH = 30.0f;
  ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
  ImGui::BeginChild("##scroll", ImVec2(0, -(footerH + ImGui::GetStyle().ItemSpacing.y)), false);
  ImGui::PopStyleColor();

  drawStatusBanner(true);
  drawKpiRow(true);

  ImGui::BeginChild("##matrixc", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
  ImGui::TextColored(kText, "%s", tr(S::MatrixTitle));
  drawCoreMatrix(true);
  ImGui::EndChild();

  ImGui::BeginChild("##eventsc", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
  drawEventCards();
  ImGui::EndChild();

  ImGui::SetNextItemOpen(false, ImGuiCond_Once);
  if (ImGui::CollapsingHeader(tr(S::Telemetry))) drawSensorSections(true);
  ImGui::EndChild();

  drawFooter(true);
}

// ============================================================================
// 1. Header
// ============================================================================
void UiMain::languagePicker(float width) {
  ImGui::SetNextItemWidth(width);
  if (ImGui::BeginCombo("##lang", langCode(g_lang))) {
    for (int i = 0; i < kLangCount; ++i) {
      const Lang L = static_cast<Lang>(i);
      const bool sel = L == g_lang;
      if (ImGui::Selectable(langLabel(L), sel) && !sel) {
        g_lang = L;
        SelectLangFonts();  // novos ponteiros de fonte valem a partir das próximas chamadas
        if (onLanguageChanged) onLanguageChanged();
      }
      if (sel) ImGui::SetItemDefaultFocus();
    }
    ImGui::EndCombo();
  }
}

void UiMain::drawHeader() {
  ImGui::PushStyleColor(ImGuiCol_ChildBg, kCard);
  ImGui::BeginChild("##header", ImVec2(0, 56), true, ImGuiWindowFlags_NoScrollbar);
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const float cy = 56.0f * 0.5f;

  // Logo + badge de versão + indicador pulsante
  ImGui::SetCursorPos(ImVec2(14, cy - 10));
  ImVec2 p = ImGui::GetCursorScreenPos();
  dl->AddRectFilled(ImVec2(p.x, p.y + 1), ImVec2(p.x + 20, p.y + 21), col(kCyan, 0.18f), 5.0f);
  dl->AddRect(ImVec2(p.x, p.y + 1), ImVec2(p.x + 20, p.y + 21), col(kCyan), 5.0f);
  dl->AddCircleFilled(ImVec2(p.x + 10, p.y + 11), 4.0f, col(kCyan));
  ImGui::SetCursorPosX(42);
  ImGui::SetCursorPosY(cy - 10);
  ImGui::PushFont(g_fontBig);
  ImGui::SetWindowFontScale(0.72f);
  ImGui::TextColored(kText, "WheaSentinel");
  ImGui::SetWindowFontScale(1.0f);
  ImGui::PopFont();
  ImGui::SameLine();
  ImVec2 bp = ImGui::GetCursorScreenPos();
  bp.y += 3;
  dl->AddRectFilled(bp, ImVec2(bp.x + 42, bp.y + 20), col(kCyan, 0.16f), 10.0f);
  dl->AddText(g_fontMono, 14.0f, ImVec2(bp.x + 8, bp.y + 2), col(kCyan), "v2.2");
  ImGui::Dummy(ImVec2(46, 20));
  ImGui::SameLine();

  // Indicador pulsante de vigilância
  const bool on = data_.monitoring;
  const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 4.0f);
  ImVec2 dp = ImGui::GetCursorScreenPos();
  dp.x += 8; dp.y += 12;
  if (on) dl->AddCircleFilled(dp, 4.0f + 4.0f * pulse, col(kGreen, 0.25f * (1.0f - pulse) + 0.05f));
  dl->AddCircleFilled(dp, 4.5f, col(on ? kGreen : kAmber));
  ImGui::Dummy(ImVec2(22, 20));
  ImGui::SameLine(0, 0);
  ImGui::TextColored(on ? kGreen : kAmber, "%s", tr(on ? S::Monitoring : S::Paused));
  ImGui::SameLine(0, 24);

  // Botões de ação
  ImGui::SetCursorPosY(cy - ImGui::GetFrameHeight() * 0.5f);
  ImGui::PushStyleColor(ImGuiCol_Button, on ? rgb(0x3A2E12) : rgb(0x153A20));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, on ? rgb(0x4B3B16) : rgb(0x1B4B28));
  if (ImGui::Button(on ? tr(S::Pause) : tr(S::Start), ImVec2(92 * uiScale(), 0))) data_.monitoring = !data_.monitoring;
  ImGui::PopStyleColor(2);
  ImGui::SameLine();
  if (ImGui::Button(tr(S::Export))) { openExport_ = true; exportDone_ = exportRunning_ = false; exportProgress_ = 0; }
  ImGui::SameLine();
  if (osdActive) {
    ImGui::PushStyleColor(ImGuiCol_Button, rgb(0x58A6FF, 0.25f));
    ImGui::PushStyleColor(ImGuiCol_Border, kCyan);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
  }
  if (ImGui::Button(tr(S::Osd)) && onToggleOsd) onToggleOsd();
  if (osdActive) { ImGui::PopStyleVar(); ImGui::PopStyleColor(2); }
  ImGui::SameLine();
  if (ImGui::Button(tr(S::Settings))) openSettings_ = true;
  ImGui::SameLine(0, 14);

  // Seletor de idioma (8 idiomas)
  languagePicker(78 * uiScale());
  ImGui::SameLine(0, 3);

  // Busca/filtro alinhado à direita
  const float sw = 300.0f;
  ImGui::SameLine();
  ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 8, ImGui::GetWindowWidth() - sw - 14));
  ImGui::SetNextItemWidth(sw);
  ImGui::InputTextWithHint("##filter", tr(S::SearchHint), filter_, sizeof filter_);

  ImGui::EndChild();
  ImGui::PopStyleColor();
}

// ============================================================================
// 1b. Header compacto (janela pequena)
// ============================================================================
void UiMain::drawHeaderCompact() {
  const float sc = uiScale();
  ImGui::BeginChild("##hdrc", ImVec2(0, 86.0f * sc), ImGuiChildFlags_Border, ImGuiWindowFlags_NoScrollbar);
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const bool on = data_.monitoring;

  // Linha 1: logo + nome + estado | Pausar | PT EN
  ImVec2 p = ImGui::GetCursorScreenPos();
  dl->AddRectFilled(ImVec2(p.x, p.y + 2), ImVec2(p.x + 18 * sc, p.y + 20 * sc), col(kCyan, 0.18f), 5.0f);
  dl->AddRect(ImVec2(p.x, p.y + 2), ImVec2(p.x + 18 * sc, p.y + 20 * sc), col(kCyan), 5.0f);
  dl->AddCircleFilled(ImVec2(p.x + 9 * sc, p.y + 11 * sc), 3.5f * sc, col(kCyan));
  ImGui::Dummy(ImVec2(22 * sc, 22 * sc));
  ImGui::SameLine();
  ImGui::TextColored(kText, "WheaSentinel");
  ImGui::SameLine(0, 8);
  dl->AddCircleFilled(ImVec2(ImGui::GetCursorScreenPos().x + 4, ImGui::GetCursorScreenPos().y + 10 * sc), 4.0f, col(on ? kGreen : kAmber));
  ImGui::Dummy(ImVec2(10, 10));

  ImGui::SameLine();
  {  // grupo da direita: Pausar + PT + EN, alinhado pela largura real dos botões
    const float fp = ImGui::GetStyle().FramePadding.x * 2;
    const float groupW = ImGui::CalcTextSize(tr(on ? S::Pause : S::Start)).x + fp + ImGui::CalcTextSize("PT").x + fp +
                         ImGui::CalcTextSize("EN").x + fp + 2 * 3.0f;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 6, ImGui::GetWindowWidth() - groupW - ImGui::GetStyle().WindowPadding.x));
  }
  ImGui::PushStyleColor(ImGuiCol_Button, on ? rgb(0x3A2E12) : rgb(0x153A20));
  if (ImGui::SmallButton(on ? tr(S::Pause) : tr(S::Start))) data_.monitoring = !data_.monitoring;
  ImGui::PopStyleColor();
  ImGui::SameLine(0, 3);
  languagePicker(64 * uiScale());

  // Linha 2: filtro + menu (Exportar / OSD / Configurações)
  const float menuW = 40.0f * sc;
  ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - menuW - ImGui::GetStyle().ItemSpacing.x);
  ImGui::InputTextWithHint("##filter", tr(S::SearchHint), filter_, sizeof filter_);
  ImGui::SameLine();
  if (ImGui::Button("...", ImVec2(menuW, 0))) ImGui::OpenPopup("##hmenu");
  if (ImGui::BeginPopup("##hmenu")) {
    if (ImGui::Selectable(tr(S::Export))) { openExport_ = true; exportDone_ = exportRunning_ = false; exportProgress_ = 0; }
    if (ImGui::Selectable(tr(S::Osd)) && onToggleOsd) onToggleOsd();
    if (ImGui::Selectable(tr(S::Settings))) openSettings_ = true;
    ImGui::EndPopup();
  }
  ImGui::EndChild();
}

// ============================================================================
// 2a. Faixa de status global (Saudável / Atenção / Crítico)
// ============================================================================
void UiMain::drawStatusBanner(bool compact) {
  const float sc = uiScale();
  const StatusSummary st = data_.summary();
  const Health hv = healthOverride_ >= 0 ? static_cast<Health>(healthOverride_) : st.health;
  const ImVec4 hc = cellColor(healthCell(hv));
  const float height = (compact ? 70.0f : 50.0f) * sc;

  const ImVec4 bg(kCard.x * 0.85f + hc.x * 0.15f, kCard.y * 0.85f + hc.y * 0.15f, kCard.z * 0.85f + hc.z * 0.15f, 1.0f);
  ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
  ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(hc.x, hc.y, hc.z, 0.65f));
  ImGui::BeginChild("##banner", ImVec2(0, height), ImGuiChildFlags_Border, ImGuiWindowFlags_NoScrollbar);
  ImGui::PopStyleColor(2);
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const ImVec2 wp = ImGui::GetWindowPos();
  const float line1Y = compact ? 20.0f * sc : height * 0.5f;

  stateIcon(dl, ImVec2(wp.x + 24 * sc, wp.y + line1Y), 11.0f * sc, healthCell(hv));
  ImGui::SetCursorPos(ImVec2(46 * sc, line1Y - 11.0f * sc));
  ImGui::PushFont(g_fontBig);
  ImGui::SetWindowFontScale(0.72f);
  ImGui::TextColored(hc, "%s", healthName(hv));
  ImGui::SetWindowFontScale(1.0f);
  ImGui::PopFont();

  // Contadores WHEA (24h): sempre com número e texto, a cor só reforça.
  auto chip = [&](S label, int n, const ImVec4& active) {
    ImGui::TextColored(kDim, "%s", tr(label));
    ImGui::SameLine(0, 5);
    monoText(n > 0 ? active : kText, "%d", n);
  };
  if (compact) {
    ImGui::SetCursorPos(ImVec2(46 * sc, 42.0f * sc));
  } else {
    ImGui::SameLine(0, 28 * sc);
    ImGui::SetCursorPosY(line1Y - ImGui::GetTextLineHeight() * 0.5f);
  }
  chip(S::Corrected, st.corrected24h, kAmber);
  ImGui::SameLine(0, 5);
  dimText(tr(S::Last24h));
  ImGui::SameLine(0, 18 * sc);
  chip(S::Fatal, st.fatal24h, kRed);
  ImGui::SameLine(0, 5);
  dimText(tr(S::Last24h));

  // Simulação do estado (apenas protótipo): Auto -> Saudável -> Atenção -> Crítico
  char lbl[64];
  const char* cur = healthOverride_ < 0 ? tr(S::SimAuto) : healthName(static_cast<Health>(healthOverride_));
  std::snprintf(lbl, sizeof lbl, "%s: %s###sim", tr(compact ? S::SimShort : S::Simulate), cur);
  const float bw = ImGui::CalcTextSize(lbl).x + ImGui::GetStyle().FramePadding.x * 2;
  ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - bw - 12 * sc, compact ? 6.0f * sc : height * 0.5f - ImGui::GetTextLineHeight() * 0.5f - 2));
  if (ImGui::SmallButton(lbl)) healthOverride_ = healthOverride_ >= 2 ? -1 : healthOverride_ + 1;
  ImGui::EndChild();
}

// ============================================================================
// 2b. Cartões KPI com sparkline
// ============================================================================
void UiMain::drawKpiRow(bool compact) {
  const float sc = uiScale();
  const float sp = ImGui::GetStyle().ItemSpacing.x;
  const int cols = compact ? 2 : 4;
  const float cw = std::floor((ImGui::GetContentRegionAvail().x - (cols - 1) * sp) / cols);
  const float ch = (compact ? 104.0f : 116.0f) * sc;
  const float sparkH = (compact ? 24.0f : 28.0f) * sc;
  const auto& SN = data_.sensors;
  const StatusSummary st = data_.summary();

  auto card = [&](int idx, const char* id, S title, auto&& body) {
    if (idx % cols != 0) ImGui::SameLine();
    ImGui::BeginChild(id, ImVec2(cw, ch), ImGuiChildFlags_Border, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPosY(6 * sc);
    ImGui::TextColored(kDim, "%s", ellipsize(tr(title), cw - 20 * sc).c_str());
    const ImVec2 wp = ImGui::GetWindowPos();
    const ImVec2 sp0(wp.x + 10 * sc, wp.y + ch - sparkH - 8 * sc);
    const ImVec2 ssz(cw - 20 * sc, sparkH);
    ImGui::PushFont(g_fontBig);
    ImGui::SetWindowFontScale(compact ? 0.78f : 0.92f);
    body(sp0, ssz);
    ImGui::EndChild();
  };
  // Valor grande + legenda (o corpo do cartão termina com PopFont via bigEnd)
  auto bigEnd = [&] { ImGui::SetWindowFontScale(1.0f); ImGui::PopFont(); };

  // 1) Erros WHEA corrigidos nas últimas 24h (barras por hora)
  card(0, "##k1", S::KpiCorr24, [&](ImVec2 p, ImVec2 sz) {
    ImGui::TextColored(st.corrected24h > 0 ? kAmber : kGreen, "%d", st.corrected24h);
    bigEnd();
    dimText(tr(S::KpiPerHour));
    float perHour[24];
    data_.errorsPerHour(perHour, true);
    sparkBars(ImGui::GetWindowDrawList(), p, sz, perHour, 24, kAmber);
  });

  // 2) Temperatura máxima entre todos os sensores térmicos
  card(1, "##k2", S::KpiMaxTemp, [&](ImVec2 p, ImVec2 sz) {
    const Sensor* hot = nullptr;
    std::vector<float> histMax(kHistN, 0.0f);
    for (const auto& s : SN) {
      if (!s.isTemp) continue;
      if (!hot || s.cur > hot->cur) hot = &s;
      for (int k = 0; k < kHistN; ++k) histMax[k] = std::max(histMax[k], s.hist[k]);
    }
    float w = 0, c = 0;
    if (hot) data_.thresholdsFor(*hot, w, c);
    ImGui::TextColored(hot ? statusColor(hot->cur, w, c) : kDim, "%.0f°C", hot ? hot->cur : 0.0f);
    bigEnd();
    dimText(hot ? ellipsize(hot->device + " · " + hot->name, cw - 20 * sc).c_str() : "-");
    sparkLine(ImGui::GetWindowDrawList(), p, sz, histMax.data(), kHistN, hot ? statusColor(hot->cur, w, c) : kDim);
  });

  // 3) Potência (CPU + GPU)
  card(2, "##k3", S::KpiPower, [&](ImVec2 p, ImVec2 sz) {
    const Sensor& cp = SN[data_.iCpuPower];
    const Sensor& gp = SN[data_.iGpuPower];
    std::vector<float> sum(kHistN);
    for (int k = 0; k < kHistN; ++k) sum[k] = cp.hist[k] + gp.hist[k];
    ImGui::TextColored(kText, "%.0f W", cp.cur + gp.cur);
    bigEnd();
    dimText(tr(S::KpiCpuGpu));
    sparkLine(ImGui::GetWindowDrawList(), p, sz, sum.data(), kHistN, kCyan);
  });

  // 4) Tempo desde o último erro + linha do tempo de 24h (marcas por evento)
  card(3, "##k4", S::KpiLastErr, [&](ImVec2 p, ImVec2 sz) {
    const bool none = st.lastErrorAgoSec < 0;
    const ImVec4 c = none ? kGreen : st.lastErrorAgoSec < 900 ? (st.lastErrorSev == Severity::Critical ? kRed : kAmber) : kGreen;
    ImGui::TextColored(c, "%s", none ? tr(S::NoneYet) : durText(st.lastErrorAgoSec).c_str());
    bigEnd();
    dimText(none ? "" : relTime(static_cast<int64_t>(std::time(nullptr)) - st.lastErrorAgoSec).c_str());
    ImDrawList* dl = ImGui::GetWindowDrawList();
    sparkBg(dl, p, sz);
    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    for (const auto& e : data_.events) {
      if (e.kind == EventKind::Throttle) continue;
      const float ago = static_cast<float>(now - e.epoch);
      if (ago < 0 || ago > 24 * 3600.0f) continue;
      const float x = p.x + sz.x * (1.0f - ago / (24 * 3600.0f));
      const bool fatal = e.kind == EventKind::MachineCheck;
      const float h = fatal ? sz.y - 6 : (sz.y - 6) * 0.6f;
      dl->AddLine(ImVec2(x, p.y + sz.y - 3), ImVec2(x, p.y + sz.y - 3 - h), col(fatal ? kRed : e.id == 17 ? kAmber : kCyan), 2.0f);
    }
  });
}

// ============================================================================
// 2c. Matriz de status por núcleo (ícone + cor; a forma do ícone carrega o estado)
// ============================================================================
void UiMain::drawCoreMatrix(bool compact) {
  const float sc = uiScale();
  struct Row { CoreMetric m; S label; };
  static const Row rows[] = {{CoreMetric::Temp, S::RowTemp}, {CoreMetric::Clock, S::RowClock}, {CoreMetric::Volt, S::RowVolt},
                             {CoreMetric::Whea, S::RowWhea}, {CoreMetric::Throttle, S::RowThrottle}};
  const float availW = ImGui::GetContentRegionAvail().x;
  const float labelW = (compact ? 62.0f : 78.0f) * sc;
  const float cellW = std::clamp((availW - labelW) / kCores, 24.0f * sc, 78.0f * sc);
  const float cellH = (compact ? 28.0f : 32.0f) * sc;
  const float hdrH = 22.0f * sc;
  const bool showVal = cellW >= 54.0f * sc;
  const float r = std::min(cellH * 0.34f, 10.0f * sc);
  const float fh = ImGui::GetFontSize();

  ImDrawList* dl = ImGui::GetWindowDrawList();
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float totalW = labelW + kCores * cellW;

  for (int c = 0; c < kCores; ++c) {
    char b[8];
    std::snprintf(b, sizeof b, "C%d", c);
    const ImVec2 ts = ImGui::CalcTextSize(b);
    dl->AddText(ImVec2(p.x + labelW + c * cellW + (cellW - ts.x) * 0.5f, p.y + (hdrH - ts.y) * 0.5f), col(kDim), b);
  }
  for (int ri = 0; ri < 5; ++ri) {
    const float y0 = p.y + hdrH + ri * cellH;
    if (ri % 2 == 0) dl->AddRectFilled(ImVec2(p.x, y0), ImVec2(p.x + totalW, y0 + cellH), col(ImVec4(1, 1, 1, 0.035f)), 4.0f);
    dl->AddText(ImVec2(p.x + 6 * sc, y0 + (cellH - fh) * 0.5f), col(kDim), ellipsize(tr(rows[ri].label), labelW - 8 * sc).c_str());
    for (int c = 0; c < kCores; ++c) {
      const CoreCellInfo ci = data_.coreCell(c, rows[ri].m);
      const float x0 = p.x + labelW + c * cellW;
      char val[24] = "";
      switch (rows[ri].m) {
        case CoreMetric::Temp: std::snprintf(val, sizeof val, "%.0f°", ci.value); break;
        case CoreMetric::Clock: std::snprintf(val, sizeof val, "%.2f", ci.value / 1000.0f); break;
        case CoreMetric::Volt: std::snprintf(val, sizeof val, "%.2f", ci.value); break;
        default: std::snprintf(val, sizeof val, "%d", static_cast<int>(ci.value)); break;
      }
      if (ci.state == Cell::NA) std::snprintf(val, sizeof val, "%s", tr(S::CellNA));
      if (showVal) {
        stateIcon(dl, ImVec2(x0 + cellW * 0.28f, y0 + cellH * 0.5f), r, ci.state);
        ImGui::PushFont(g_fontMono);
        dl->AddText(ImVec2(x0 + cellW * 0.28f + r + 5 * sc, y0 + (cellH - ImGui::GetFontSize()) * 0.5f),
                    col(ci.state == Cell::NA ? kDim : kText), val);
        ImGui::PopFont();
      } else {
        stateIcon(dl, ImVec2(x0 + cellW * 0.5f, y0 + cellH * 0.5f), r, ci.state);
      }
      // Tooltip (também funciona por toque): "Núcleo · Métrica: valor (estado)"
      ImGui::SetCursorScreenPos(ImVec2(x0, y0));
      ImGui::PushID(ri * 16 + c);
      ImGui::InvisibleButton("##cell", ImVec2(cellW, cellH));
      if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::TextColored(kText, "C%d · %s", c, tr(rows[ri].label));
        ImGui::TextColored(cellColor(ci.state), "%s", cellName(ci.state));
        if (ci.state != Cell::NA) {
          switch (rows[ri].m) {
            case CoreMetric::Temp: monoText(kDim, "%.0f °C", ci.value); break;
            case CoreMetric::Clock: monoText(kDim, "%.0f MHz", ci.value); break;
            case CoreMetric::Volt: monoText(kDim, "%.3f V", ci.value); break;
            default: monoText(kDim, "%d (24h)", static_cast<int>(ci.value)); break;
          }
        }
        ImGui::EndTooltip();
      }
      ImGui::PopID();
    }
  }
  ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + hdrH + 5 * cellH + 4 * sc));
  ImGui::Dummy(ImVec2(totalW, 1));

  // Legenda: forma + texto (acessível sem depender da cor)
  const Cell states[] = {Cell::Ok, Cell::Warn, Cell::Fail, Cell::NA};
  for (int i = 0; i < 4; ++i) {
    if (i > 0) ImGui::SameLine(0, 14 * sc);
    const ImVec2 q = ImGui::GetCursorScreenPos();
    stateIcon(dl, ImVec2(q.x + 7 * sc, q.y + ImGui::GetTextLineHeight() * 0.5f), 6.5f * sc, states[i]);
    ImGui::Dummy(ImVec2(17 * sc, ImGui::GetTextLineHeight()));
    ImGui::SameLine(0, 2);
    ImGui::TextColored(kDim, "%s", cellName(states[i]));
  }
}

// ============================================================================
// 2d. Event Log em cartões (versão compacta)
// ============================================================================
void UiMain::drawEventCards() {
  const float sc = uiScale();
  ImGui::TextColored(kText, "%s", tr(S::WheaAudit));
  ImGui::SameLine();
  ImGui::TextColored(kDim, "(%d)", static_cast<int>(data_.events.size()));
  ImGui::SameLine();
  ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 8, ImGui::GetWindowWidth() - 150 * sc));
  if (ImGui::SmallButton("CSV")) exportTable(false);
  ImGui::SameLine();
  if (ImGui::SmallButton("HTML")) exportTable(true);
  if (ImGui::GetTime() < toastUntil_) {
    ImGui::TextColored(toastOk_ ? kGreen : kRed, "%s", tr(toastOk_ ? S::ExpSaved : S::ExpFailed));
    ImGui::PushFont(g_fontMono);
    ImGui::TextWrapped("%s", toast_.c_str());
    ImGui::PopFont();
  }

  visibleRows_.clear();
  for (int i = 0; i < static_cast<int>(data_.events.size()); ++i) {
    const WheaEvent& e = data_.events[i];
    if (matches(e.device, e.timestamp + " " + std::to_string(e.id) + " " + e.vendorDevice + " " + kindDesc(e.kind)))
      visibleRows_.push_back(i);
  }
  std::stable_sort(visibleRows_.begin(), visibleRows_.end(),
                   [&](int a, int b) { return data_.events[a].epoch > data_.events[b].epoch; });

  ImDrawList* dl = ImGui::GetWindowDrawList();
  int shown = 0;
  for (int idx : visibleRows_) {
    if (++shown > 40) break;  // protótipo: limita a lista rolável
    const WheaEvent& e = data_.events[idx];
    const bool sel = selectedEvent_ == e.uid;
    ImGui::PushID(static_cast<int>(e.uid));
    dl->ChannelsSplit(2);
    dl->ChannelsSetCurrent(1);
    ImGui::BeginGroup();
    const float cardW = ImGui::GetContentRegionAvail().x;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    severityBadge(dl, ImVec2(p.x + 4 * sc, p.y + 3 * sc), e.sev, 66 * sc, 18 * sc);
    ImGui::Dummy(ImVec2(70 * sc, 22 * sc));
    ImGui::SameLine();
    monoText(kText, "%s", relTime(e.epoch).c_str());
    ImGui::SameLine(0, 10);
    monoText(e.id == 17 ? kRed : kDim, "ID %d", e.id);
    ImGui::Indent(4 * sc);
    ImGui::TextUnformatted(e.device.c_str());
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::TextWrapped("-> %s", kindAction(e.kind));
    ImGui::PopStyleColor();
    if (sel) {
      ImGui::Spacing();
      ImGui::TextWrapped("%s", kindDesc(e.kind));
      monoText(kDim, "%s  %s", e.timestamp.c_str(), e.bdf.c_str());
    }
    ImGui::Unindent(4 * sc);
    ImGui::Dummy(ImVec2(cardW, 2));
    ImGui::EndGroup();
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
    dl->ChannelsSetCurrent(0);
    dl->AddRectFilled(ImVec2(mn.x - 2, mn.y), ImVec2(mx.x + 2, mx.y), col(sel ? ImVec4(kCyan.x, kCyan.y, kCyan.z, 0.14f) : kBg, sel ? -1.0f : 0.5f), 5.0f);
    dl->ChannelsMerge();
    ImGui::SetCursorScreenPos(mn);
    ImGui::SetNextItemAllowOverlap();
    if (ImGui::InvisibleButton("##card", ImVec2(std::max(1.0f, mx.x - mn.x), std::max(1.0f, mx.y - mn.y))))
      selectedEvent_ = sel ? 0 : e.uid;
    ImGui::PopID();
    ImGui::Dummy(ImVec2(0, 1));
  }
}

// ============================================================================
// 3a. Matriz de telemetria (esquerda)
// ============================================================================
void UiMain::drawTelemetry(float w, float h) {
  ImGui::BeginChild("##telemetry", ImVec2(w, h), true);
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader(tr(S::MatrixTitle))) {
    drawCoreMatrix(false);
    ImGui::Spacing();
  }
  drawSensorSections(false);
  ImGui::EndChild();
}

void UiMain::drawSensorSections(bool compact) {
  const struct { Group g; S title; } secs[] = {{Group::Cpu, S::SecCpu}, {Group::Gpu, S::SecGpu},
                                              {Group::Nvme, S::SecNvme}, {Group::Ram, S::SecRam}};
  bool any = false;
  for (auto& s : secs) {
    bool has = false;
    for (auto& sn : data_.sensors)
      if (sn.group == s.g && matches(sn.name, sn.device)) { has = true; break; }
    if (!has) continue;
    any = true;
    ImGui::SetNextItemOpen(!compact, ImGuiCond_Once);
    if (ImGui::CollapsingHeader(tr(s.title))) drawSensorTable(s.g, compact);
  }
  if (!any) dimText(tr(S::NoMatches));
}

void UiMain::drawSensorTable(Group g, bool compact) {
  const ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                             ImGuiTableFlags_PadOuterX | ImGuiTableFlags_Hideable;
  if (!ImGui::BeginTable(((compact ? "##sensc" : "##sens") + std::to_string(static_cast<int>(g))).c_str(), 6, tf)) return;
  const ImGuiTableColumnFlags hid = compact ? ImGuiTableColumnFlags_DefaultHide : 0;
  ImGui::TableSetupColumn(tr(S::Sensor), ImGuiTableColumnFlags_WidthStretch, 2.6f);
  ImGui::TableSetupColumn(tr(S::Current), ImGuiTableColumnFlags_WidthStretch, 1.3f);
  ImGui::TableSetupColumn(tr(S::Min), ImGuiTableColumnFlags_WidthStretch | hid, 1.0f);
  ImGui::TableSetupColumn(tr(S::Avg), ImGuiTableColumnFlags_WidthStretch | hid, 1.0f);
  ImGui::TableSetupColumn(tr(S::Max), ImGuiTableColumnFlags_WidthStretch | hid, 1.0f);
  ImGui::TableSetupColumn(tr(S::Trend24h), ImGuiTableColumnFlags_WidthStretch, 3.2f);
  ImGui::TableHeadersRow();

  static float xs[kHistN];
  static bool xsInit = false;
  if (!xsInit) { for (int i = 0; i < kHistN; ++i) xs[i] = (i - (kHistN - 1)) * (24.0f / (kHistN - 1)); xsInit = true; }

  std::string lastDev;
  const float rowH = 30.0f;
  for (int i = 0; i < static_cast<int>(data_.sensors.size()); ++i) {
    const Sensor& s = data_.sensors[i];
    if (s.group != g || !matches(s.name, s.device)) continue;

    if (s.device != lastDev) {  // sub-cabeçalho do dispositivo
      lastDev = s.device;
      ImGui::TableNextRow();
      ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, col(kBg, 0.55f));
      ImGui::TableSetColumnIndex(0);
      ImGui::TextColored(kCyan, "%s", s.device.c_str());
    }
    ImGui::PushID(i);
    ImGui::TableNextRow(0, rowH);
    float warn, crit;
    data_.thresholdsFor(s, warn, crit);
    const ImVec4 vc = statusColor(s.cur, warn, crit);

    ImGui::TableSetColumnIndex(0);
    bool clicked = ImGui::Selectable("##row", false,
                                     ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                                     ImVec2(0, rowH - 4));
    const bool hovered = ImGui::IsItemHovered();
    ImGui::SameLine(0, 0);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8);
    ImGui::TextUnformatted(s.name.c_str());

    ImGui::TableSetColumnIndex(1);
    ImGui::PushFont(g_fontMono);
    ImGui::TextColored(vc, "%s", fmtVal(s, s.cur).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextColored(kDim, "%.*f", s.decimals, s.mn);
    ImGui::TableSetColumnIndex(3);
    ImGui::TextColored(kDim, "%.*f", s.decimals, s.avg);
    ImGui::TableSetColumnIndex(4);
    ImGui::TextColored(kDim, "%.*f", s.decimals, s.mx);
    ImGui::PopFont();

    // Sparkline de 24h (ImPlot)
    ImGui::TableSetColumnIndex(5);
    const float pad = std::max(0.5f, (s.mx - s.mn) * 0.15f);
    ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));
    ImPlot::PushStyleColor(ImPlotCol_PlotBg, rgb(0x14171B));
    if (ImPlot::BeginPlot("##sp", ImVec2(-1, rowH - 6),
                          ImPlotFlags_CanvasOnly | ImPlotFlags_NoInputs | ImPlotFlags_NoFrame)) {
      ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations, ImPlotAxisFlags_NoDecorations);
      ImPlot::SetupAxesLimits(-24, 0, s.mn - pad, s.mx + pad, ImPlotCond_Always);
      ImPlot::SetNextFillStyle(vc, 0.18f);
      ImPlot::PlotShaded("##f", xs, s.hist.data(), kHistN, s.mn - pad);
      ImPlot::SetNextLineStyle(vc, 1.3f);
      ImPlot::PlotLine("##l", xs, s.hist.data(), kHistN);
      if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(0)) clicked = true;
      ImPlot::EndPlot();
    }
    ImPlot::PopStyleColor();
    ImPlot::PopStyleVar();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (clicked) { detailSensor_ = i; openDetail_ = true; }
    ImGui::PopID();
  }
  ImGui::EndTable();
}

// ============================================================================
// 3b. Auditoria WHEA (direita)
// ============================================================================
void UiMain::drawEvents(float w, float h) {
  ImGui::BeginChild("##events", ImVec2(w, h), true);
  ImGui::TextColored(kText, "%s", tr(S::WheaAudit));
  ImGui::SameLine();
  ImGui::TextColored(kDim, "(%d)", static_cast<int>(data_.events.size()));
  ImGui::SameLine();
  ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 232);
  if (ImGui::SmallButton(tr(S::ExpCsv))) exportTable(false);
  ImGui::SameLine();
  if (ImGui::SmallButton(tr(S::ExpHtml))) exportTable(true);
  if (ImGui::GetTime() < toastUntil_) {
    ImGui::TextColored(toastOk_ ? kGreen : kRed, "%s", tr(toastOk_ ? S::ExpSaved : S::ExpFailed));
    ImGui::SameLine();
    ImGui::PushFont(g_fontMono);
    ImGui::TextColored(kDim, "%s", toast_.c_str());
    ImGui::PopFont();
  }

  const ImGuiTableFlags tf = ImGuiTableFlags_Sortable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                             ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit;
  if (ImGui::BeginTable("##evt", 4, tf)) {
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn(tr(S::Severity), ImGuiTableColumnFlags_WidthFixed, 74 * uiScale(), 0);
    ImGui::TableSetupColumn(tr(S::When), ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort |
                                             ImGuiTableColumnFlags_PreferSortDescending, 92 * uiScale(), 1);
    ImGui::TableSetupColumn(tr(S::EventId), ImGuiTableColumnFlags_WidthFixed, 52 * uiScale(), 2);
    ImGui::TableSetupColumn(tr(S::Device), ImGuiTableColumnFlags_WidthStretch, 0, 3);
    ImGui::TableHeadersRow();

    std::vector<int> rows;
    for (int i = 0; i < static_cast<int>(data_.events.size()); ++i) {
      const WheaEvent& e = data_.events[i];
      if (matches(e.device, e.timestamp + " " + std::to_string(e.id) + " " + e.vendorDevice + " " + kindDesc(e.kind)))
        rows.push_back(i);
    }
    if (ImGuiTableSortSpecs* sp = ImGui::TableGetSortSpecs()) {
      std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) {
        const WheaEvent &x = data_.events[a], &y = data_.events[b];
        for (int n = 0; n < sp->SpecsCount; ++n) {
          const auto& spec = sp->Specs[n];
          int d = 0;
          switch (spec.ColumnUserID) {
            case 0: d = static_cast<int>(x.sev) - static_cast<int>(y.sev); break;
            case 1: d = x.epoch < y.epoch ? -1 : x.epoch > y.epoch ? 1 : 0; break;
            case 2: d = x.id - y.id; break;
            case 3: d = x.device.compare(y.device); break;
          }
          if (d != 0) return spec.SortDirection == ImGuiSortDirection_Ascending ? d < 0 : d > 0;
        }
        return false;
      });
    }

    visibleRows_ = rows;
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(rows.size()));
    while (clipper.Step()) {
      for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
        const WheaEvent& e = data_.events[rows[r]];
        ImGui::PushID(static_cast<int>(e.uid));
        const float rowH = 44.0f * uiScale();
        ImGui::TableNextRow(0, rowH);
        ImGui::TableSetColumnIndex(0);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##sel", selectedEvent_ == e.uid,
                              ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, ImVec2(0, rowH - 4)))
          selectedEvent_ = e.uid;
        const bool rowHover = ImGui::IsItemHovered();
        severityBadge(ImGui::GetWindowDrawList(), ImVec2(p.x + 2, p.y + 2), e.sev, 66 * uiScale(), 18 * uiScale());
        ImGui::TableSetColumnIndex(1);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        monoText(kText, "%s", relTime(e.epoch).c_str());  // horário relativo; absoluto no tooltip
        ImGui::TableSetColumnIndex(2);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        monoText(e.id == 17 ? kRed : kText, "%d", e.id);
        ImGui::TableSetColumnIndex(3);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        const float colW = ImGui::GetContentRegionAvail().x;
        ImGui::TextUnformatted(ellipsize(e.device, colW).c_str());
        ImGui::TextColored(kDim, "-> %s", ellipsize(kindAction(e.kind), colW - 22).c_str());
        if (rowHover) {
          ImGui::BeginTooltip();
          monoText(kDim, "%s", e.timestamp.c_str());
          ImGui::TextColored(kText, "%s: %s", tr(S::SuggestAction), kindAction(e.kind));
          ImGui::EndTooltip();
        }
        ImGui::PopID();
      }
    }
    ImGui::EndTable();
  }
  ImGui::EndChild();
}

void UiMain::drawEventDetails(float h) {
  ImGui::BeginChild("##details", ImVec2(0, h), true);
  ImGui::TextColored(kText, "%s", tr(S::Decoder));
  ImGui::Separator();
  const WheaEvent* ev = nullptr;
  for (auto& e : data_.events) if (e.uid == selectedEvent_) { ev = &e; break; }
  if (!ev) {
    ImGui::Spacing();
    ImGui::TextWrapped("%s", tr(S::NoSelection));
    ImGui::EndChild();
    return;
  }
  auto field = [&](S label, auto&& value) {
    ImGui::TextColored(kDim, "%s", tr(label));
    ImGui::Indent(8);
    value();
    ImGui::Unindent(8);
  };
  ImVec2 p = ImGui::GetCursorScreenPos();
  severityBadge(ImGui::GetWindowDrawList(), p, ev->sev, 66 * uiScale(), 18 * uiScale());
  ImGui::Dummy(ImVec2(66 * uiScale(), 18 * uiScale()));
  ImGui::SameLine();
  monoText(kDim, "ID %d  ·  %s", ev->id, ev->timestamp.c_str());

  field(S::DevPcie, [&] { ImGui::TextUnformatted(ev->device.c_str()); });
  field(S::Location, [&] { monoText(kText, "%s", ev->bdf.c_str()); });
  field(S::VendorDevice, [&] { monoText(kCyan, "%s", ev->vendorDevice.c_str()); });
  field(S::Description, [&] { ImGui::TextWrapped("%s", kindDesc(ev->kind)); });
  field(S::SuggestAction, [&] { ImGui::TextColored(kAmber, "%s", kindAction(ev->kind)); });
  field(S::AlertStatus, [&] {
    auto chan = [&](const char* name, bool enabled, bool sent) {
      ImGui::TextUnformatted(name);
      ImGui::SameLine();
      ImGui::TextColored(!enabled ? kDim : sent ? kGreen : kAmber, "%s",
                         tr(!enabled ? S::Disabled : sent ? S::Sent : S::Failed));
    };
    chan(tr(S::Webhook), data_.settings.webhook, ev->webhookSent);
    ImGui::SameLine(0, 18);
    chan(tr(S::Syslog), data_.settings.syslog, ev->syslogSent);
  });
  field(S::Integrity, [&] {
    ImGui::PushFont(g_fontMono);
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::TextWrapped("%s", ev->hash.c_str());
    ImGui::PopStyleColor();
    ImGui::PopFont();
    if (ImGui::SmallButton(tr(S::Copy))) ImGui::SetClipboardText(ev->hash.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(tr(S::ExpEvent))) exportEvent(*ev);
  });
  ImGui::EndChild();
}


// ============================================================================
// Exportação da auditoria WHEA
// ============================================================================
void UiMain::setToast(const std::string& path, bool ok) {
  toast_ = path;
  toastOk_ = ok;
  toastUntil_ = ImGui::GetTime() + 8.0;
}

// Exporta a tabela como aparece na tela (filtro + ordenação). html=true inclui a decodificação de cada evento.
void UiMain::exportTable(bool html) {
  if (visibleRows_.empty()) { setToast(tr(S::ExpNothing), false); return; }
  const std::string path = "C:/tmp/WheaSentinel_WheaAudit_" + stampNow() + (html ? ".html" : ".csv");
  std::error_code ec;
  std::filesystem::create_directories("C:/tmp", ec);
  std::ofstream f(path, std::ios::binary);
  if (!f) { setToast(path, false); return; }
  if (html) {
    f << kHtmlHead << "<h1>WheaSentinel — " << tr(S::WheaAudit) << "</h1><p class=\"dim\">" << visibleRows_.size() << " / "
      << data_.events.size() << "</p><table><tr><th>" << tr(S::Severity) << "</th><th>" << tr(S::Timestamp) << "</th><th>"
      << tr(S::EventId) << "</th><th>" << tr(S::Device) << "</th></tr>";
    for (int i : visibleRows_) {
      const WheaEvent& e = data_.events[i];
      f << "<tr><td style=\"color:" << sevCss(e.sev) << "\">" << sevName(e.sev) << "</td><td class=\"mono\">" << e.timestamp
        << "</td><td class=\"mono\">" << e.id << "</td><td>" << htmlEsc(e.device) << "</td></tr>";
    }
    f << "</table><h2>" << tr(S::Decoder) << "</h2>";
    for (int i : visibleRows_) htmlEventBlock(f, data_.events[i], data_.settings);
    f << "</body></html>";
  } else {
    f << "\xEF\xBB\xBF";  // BOM UTF-8 para o Excel
    f << "severity,timestamp,event_id,device,location,vendor_device,description,webhook,syslog,sha256\n";
    for (int i : visibleRows_) {
      const WheaEvent& e = data_.events[i];
      f << csvEsc(sevName(e.sev)) << ',' << csvEsc(e.timestamp) << ',' << e.id << ',' << csvEsc(e.device) << ','
        << csvEsc(e.bdf) << ',' << csvEsc(e.vendorDevice) << ',' << csvEsc(kindDesc(e.kind)) << ','
        << (e.webhookSent ? "sent" : "no") << ',' << (e.syslogSent ? "sent" : "no") << ',' << e.hash << '\n';
    }
  }
  setToast(path, f.good());
}

void UiMain::exportEvent(const WheaEvent& e) {
  const std::string path = "C:/tmp/WheaSentinel_Event_" + std::to_string(e.id) + "_" + stampNow() + ".html";
  std::error_code ec;
  std::filesystem::create_directories("C:/tmp", ec);
  std::ofstream f(path, std::ios::binary);
  if (!f) { setToast(path, false); return; }
  f << kHtmlHead << "<h1>WheaSentinel — " << tr(S::Decoder) << "</h1>";
  htmlEventBlock(f, e, data_.settings);
  f << "</body></html>";
  setToast(path, f.good());
}

// ============================================================================
// 4. Footer
// ============================================================================
void UiMain::drawFooter(bool compact) {
  ImGui::BeginChild("##footer", ImVec2(0, 30), true, ImGuiWindowFlags_NoScrollbar);
  ImDrawList* dl = ImGui::GetWindowDrawList();
  ImGui::SetCursorPosY(5);
  auto dot = [&](bool on) {
    ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddCircleFilled(ImVec2(p.x + 5, p.y + 9), 4.0f, col(on ? kGreen : kDim));
    ImGui::Dummy(ImVec2(14, 18));
    ImGui::SameLine(0, 2);
  };
  const auto& st = data_.settings;
  const bool rec = st.csvRecording && data_.monitoring;
  // "Atualizado HH:MM:SS · próxima em N s" (ou "Pausado")
  auto updateInfo = [&](bool rightAlign) {
    char tb[16];
    std::time_t t = static_cast<std::time_t>(data_.lastUpdateEpoch);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    std::strftime(tb, sizeof tb, "%H:%M:%S", &tmv);
    char nx[48];
    const float nxt = data_.nextUpdateInSec();
    if (nxt < 0) std::snprintf(nx, sizeof nx, "%s", tr(S::Paused));
    else std::snprintf(nx, sizeof nx, "%s %d s", tr(S::NextIn), static_cast<int>(std::ceil(nxt)));
    char full[96];
    std::snprintf(full, sizeof full, "%s %s · %s", tr(S::Updated), tb, nx);
    if (rightAlign) {
      ImGui::PushFont(g_fontMono);
      const float w = ImGui::CalcTextSize(full).x;
      ImGui::PopFont();
      ImGui::SameLine();
      ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 16, ImGui::GetWindowWidth() - w - 14));
    }
    monoText(nxt < 0 ? kAmber : kDim, "%s", full);
  };
  if (compact) {
    updateInfo(false);
    ImGui::EndChild();
    return;
  }
  dot(rec);
  ImGui::TextColored(rec ? kText : kDim, "%s", tr(rec ? S::CsvRec : S::CsvIdle));
  ImGui::SameLine(0, 22);
  dimText(tr(S::Alerts));
  ImGui::SameLine(0, 8);
  dot(st.trayBalloon); ImGui::TextColored(kText, "%s", tr(S::Tray));
  ImGui::SameLine(0, 12);
  dot(st.webhook); ImGui::TextColored(kText, "%s", tr(S::Webhook));
  ImGui::SameLine(0, 12);
  dot(st.syslog); ImGui::TextColored(kText, "%s", tr(S::Syslog));
  ImGui::SameLine(0, 22);
  ImGui::TextColored(kDim, "%s:", tr(S::Polling));
  ImGui::SameLine(0, 6);
  monoText(kText, "%dms", st.pollingMs);
  ImGui::SameLine(0, 22);
  ImGui::TextColored(kDim, "%s:", tr(S::SelfUsage));
  ImGui::SameLine(0, 6);
  monoText(kText, "CPU %.1f%%  RAM %.0f MB", data_.selfCpuPct, data_.selfRamMB);
  updateInfo(true);
  ImGui::EndChild();
}

// ============================================================================
// Modais
// ============================================================================
void UiMain::drawModals(float dt) {
  if (openExport_) { ImGui::OpenPopup("##export"); openExport_ = false; }
  if (openSettings_) { ImGui::OpenPopup("##settings"); openSettings_ = false; }
  if (openDetail_) { ImGui::OpenPopup("##sensor"); openDetail_ = false; }
  drawExportModal(dt);
  drawSettingsModal();
  drawSensorDetailModal();
}

void UiMain::drawExportModal(float dt) {
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(std::min(560.0f, vp->WorkSize.x - 16), 0));
  bool open = true;
  if (!ImGui::BeginPopupModal("##export", &open, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) return;
  ImGui::PushFont(g_fontBig); ImGui::SetWindowFontScale(0.75f);
  ImGui::TextColored(kText, "%s", tr(S::ExportTitle));
  ImGui::SetWindowFontScale(1.0f); ImGui::PopFont();
  dimText(tr(S::ExportIntro));
  ImGui::Separator();
  ImGui::BeginDisabled(exportRunning_);
  ImGui::Checkbox(tr(S::ExportHtml), &expHtml_);
  ImGui::Checkbox(tr(S::ExportZip), &expZip_);
  ImGui::Checkbox(tr(S::ExportCsv), &expCsv_);
  ImGui::EndDisabled();
  ImGui::Spacing();

  if (exportRunning_) {
    exportProgress_ += dt * 0.45f;
    if (exportProgress_ >= 1.0f) {
      exportProgress_ = 1.0f; exportRunning_ = false; exportDone_ = true;
      std::time_t t = std::time(nullptr); std::tm tmv{};
#ifdef _WIN32
      localtime_s(&tmv, &t);
#else
      localtime_r(&t, &tmv);
#endif
      char b[32]; std::strftime(b, sizeof b, "%Y%m%d_%H%M%S", &tmv);
      exportStamp_ = b;
      exportSeal_ = TelemetryMock::fakeSha256(static_cast<uint64_t>(t));
    }
  }
  if (exportRunning_ || exportDone_) styledBar(exportProgress_, exportDone_ ? kGreen : kCyan, 10);
  if (exportDone_) {
    ImGui::TextColored(kGreen, "%s", tr(S::ExportDone));
    if (expHtml_) monoText(kText, "WheaSentinel_Report_%s.html", exportStamp_.c_str());
    if (expZip_)  monoText(kText, "WheaSentinel_Evidence_%s.zip", exportStamp_.c_str());
    if (expCsv_)  monoText(kText, "WheaSentinel_Telemetry_%s.csv", exportStamp_.c_str());
    ImGui::Spacing();
    dimText(tr(S::ExportSeal));
    ImGui::PushFont(g_fontMono); ImGui::TextWrapped("%s", exportSeal_.c_str()); ImGui::PopFont();
  }
  ImGui::Spacing();
  ImGui::BeginDisabled(exportRunning_ || (!expHtml_ && !expZip_ && !expCsv_));
  if (ImGui::Button(exportRunning_ ? tr(S::ExportBusy) : tr(S::ExportRun), ImVec2(120, 0))) {
    exportRunning_ = true; exportDone_ = false; exportProgress_ = 0;
  }
  ImGui::EndDisabled();
  ImGui::SameLine();
  if (ImGui::Button(tr(S::Close), ImVec2(100, 0)) || !open) ImGui::CloseCurrentPopup();
  ImGui::EndPopup();
}

void UiMain::drawSettingsModal() {
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(std::min(580.0f, vp->WorkSize.x - 16), 0));
  ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(FLT_MAX, vp->WorkSize.y - 16));  // rola em janelas baixas
  bool open = true;
  if (!ImGui::BeginPopupModal("##settings", &open, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) return;
  Settings& s = data_.settings;
  ImGui::PushFont(g_fontBig); ImGui::SetWindowFontScale(0.75f);
  ImGui::TextColored(kText, "%s", tr(S::SetTitle));
  ImGui::SetWindowFontScale(1.0f); ImGui::PopFont();
  ImGui::Separator();

  ImGui::TextColored(kCyan, "%s", tr(S::SetAlerts));
  ImGui::Checkbox(tr(S::SetBeep), &s.beep);
  ImGui::Checkbox(tr(S::SetBalloon), &s.trayBalloon);
  ImGui::Checkbox(tr(S::SetWebhook), &s.webhook);
  ImGui::BeginDisabled(!s.webhook);
  ImGui::SetNextItemWidth(-1);
  ImGui::InputTextWithHint("##url", tr(S::SetUrl), s.webhookUrl, sizeof s.webhookUrl);
  ImGui::EndDisabled();
  ImGui::Checkbox(tr(S::SetSyslog), &s.syslog);
  ImGui::BeginDisabled(!s.syslog);
  ImGui::SetNextItemWidth(std::max(100.0f, ImGui::GetContentRegionAvail().x - 190.0f));
  ImGui::InputTextWithHint("##host", tr(S::SetHost), s.syslogHost, sizeof s.syslogHost);
  ImGui::SameLine();
  ImGui::SetNextItemWidth(110);
  ImGui::InputInt(tr(S::SetPort), &s.syslogPort, 0, 0);
  s.syslogPort = std::clamp(s.syslogPort, 1, 65535);
  ImGui::EndDisabled();

  ImGui::Spacing();
  ImGui::TextColored(kCyan, "%s", tr(S::SetThresholds));
  auto row = [&](S name, float* warn, float* crit, float lo, float hi) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(tr(name));
    ImGui::SameLine(70);
    const float sw = std::max(70.0f, (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f);
    ImGui::SetNextItemWidth(sw);
    char id1[16], id2[16];
    std::snprintf(id1, sizeof id1, "##w%d", static_cast<int>(name));
    std::snprintf(id2, sizeof id2, "##c%d", static_cast<int>(name));
    ImGui::SliderFloat(id1, warn, lo, hi, (std::string(tr(S::SetWarn)) + " %.0f°C").c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat(id2, crit, lo, hi, (std::string(tr(S::SetCrit)) + " %.0f°C").c_str());
    if (*crit < *warn) *crit = *warn;
  };
  row(S::SetCpu, &s.cpuWarn, &s.cpuCrit, 50, 105);
  row(S::SetGpu, &s.gpuWarn, &s.gpuCrit, 50, 105);
  row(S::SetNvme, &s.nvmeWarn, &s.nvmeCrit, 40, 90);

  ImGui::Spacing();
  ImGui::TextColored(kCyan, "%s", tr(S::SetGeneral));
  static const int opts[] = {500, 1000, 2000, 5000};
  char cur[16];
  std::snprintf(cur, sizeof cur, "%d ms", s.pollingMs);
  ImGui::SetNextItemWidth(140);
  if (ImGui::BeginCombo(tr(S::SetPolling), cur)) {
    for (int o : opts) {
      char l[16]; std::snprintf(l, sizeof l, "%d ms", o);
      if (ImGui::Selectable(l, o == s.pollingMs)) s.pollingMs = o;
    }
    ImGui::EndCombo();
  }
  ImGui::Checkbox(tr(S::SetCsv), &s.csvRecording);
  ImGui::Checkbox(tr(S::SetToTray), &s.minimizeToTray);
  ImGui::Spacing();
  if (ImGui::Button(tr(S::Close), ImVec2(110, 0)) || !open) ImGui::CloseCurrentPopup();
  ImGui::EndPopup();
}

// Modal ampliado de 24h: zoom/pan (ImPlot), crosshair com leitura e marcação de picos.
void UiMain::drawSensorDetailModal() {
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(std::min(980.0f, vp->WorkSize.x - 16), std::min(600.0f, vp->WorkSize.y - 16)));
  bool open = true;
  if (!ImGui::BeginPopupModal("##sensor", &open, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) return;
  if (detailSensor_ < 0 || detailSensor_ >= static_cast<int>(data_.sensors.size())) {
    ImGui::CloseCurrentPopup(); ImGui::EndPopup(); return;
  }
  const Sensor& s = data_.sensors[detailSensor_];
  float warn, crit;
  data_.thresholdsFor(s, warn, crit);

  ImGui::PushFont(g_fontBig); ImGui::SetWindowFontScale(0.75f);
  ImGui::TextColored(kText, "%s · %s", s.device.c_str(), s.name.c_str());
  ImGui::SetWindowFontScale(1.0f); ImGui::PopFont();
  ImGui::TextColored(kDim, "%s — %s", tr(S::Detail24h), tr(S::DetailHint));
  ImGui::SameLine(ImGui::GetWindowWidth() - 120);
  if (ImGui::Button(tr(S::Close), ImVec2(100, 0)) || !open) { ImGui::CloseCurrentPopup(); }
  monoText(statusColor(s.cur, warn, crit), "%s", fmtVal(s, s.cur).c_str());
  ImGui::SameLine(0, 20);
  monoText(kDim, "%s %.*f  %s %.*f  %s %.*f", tr(S::Min), s.decimals, s.mn, tr(S::Avg), s.decimals, s.avg,
           tr(S::Max), s.decimals, s.mx);

  static float xs[kHistN];
  for (int i = 0; i < kHistN; ++i) xs[i] = (i - (kHistN - 1)) * (24.0f / (kHistN - 1));
  const float pad = std::max(1.0f, (s.mx - s.mn) * 0.2f);

  // Picos locais: os 3 maiores separados por >= 12 amostras (1h)
  std::vector<int> idx(kHistN);
  std::iota(idx.begin(), idx.end(), 0);
  std::sort(idx.begin(), idx.end(), [&](int a, int b) { return s.hist[a] > s.hist[b]; });
  std::vector<int> peaks;
  for (int i : idx) {
    if (peaks.size() >= 3) break;
    bool far = true;
    for (int p : peaks) if (std::abs(p - i) < 12) far = false;
    if (far) peaks.push_back(i);
  }

  if (ImPlot::BeginPlot("##big", ImVec2(-1, -1), ImPlotFlags_Crosshairs | ImPlotFlags_NoLegend)) {
    ImPlot::SetupAxes(tr(S::HoursAgo), s.unit);
    ImPlot::SetupAxisLimits(ImAxis_X1, -24, 0, ImPlotCond_Once);
    ImPlot::SetupAxisLimits(ImAxis_Y1, s.mn - pad, s.mx + pad, ImPlotCond_Once);
    ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -24, 0);
    ImPlot::SetupAxisFormat(ImAxis_X1, "%g h");
    const ImVec4 lc = kCyan;
    ImPlot::SetNextFillStyle(lc, 0.15f);
    ImPlot::PlotShaded("##fill", xs, s.hist.data(), kHistN, s.mn - pad);
    ImPlot::SetNextLineStyle(lc, 2.0f);
    ImPlot::PlotLine("##line", xs, s.hist.data(), kHistN);
    if (warn > 0) { double v = warn; ImPlot::SetNextLineStyle(kAmber, 1.0f); ImPlot::PlotInfLines("##warn", &v, 1, ImPlotInfLinesFlags_Horizontal); }
    if (crit > 0) { double v = crit; ImPlot::SetNextLineStyle(kRed, 1.0f); ImPlot::PlotInfLines("##crit", &v, 1, ImPlotInfLinesFlags_Horizontal); }

    for (int p : peaks) {  // marcação de picos
      double px = xs[p], py = s.hist[p];
      ImPlot::SetNextMarkerStyle(ImPlotMarker_Diamond, 7, kRed, 1.0f, kRed);
      ImPlot::PlotScatter("##peak", &px, &py, 1);
      char lb[32];
      std::snprintf(lb, sizeof lb, "%.*f %s", s.decimals, s.hist[p], s.unit);
      ImPlot::Annotation(px, py, ImVec4(0, 0, 0, 0.6f), ImVec2(0, -14), true, "%s", lb);
    }
    if (ImPlot::IsPlotHovered()) {  // inspeção por cursor
      ImPlotPoint m = ImPlot::GetPlotMousePos();
      int k = std::clamp(static_cast<int>(std::lround((m.x + 24.0) / 24.0 * (kHistN - 1))), 0, kHistN - 1);
      ImGui::BeginTooltip();
      monoText(kText, "%.1f h  →  %.*f %s", xs[k], s.decimals, s.hist[k], s.unit);
      ImGui::EndTooltip();
    }
    ImPlot::EndPlot();
  }
  ImGui::EndPopup();
}

}  // namespace ws
