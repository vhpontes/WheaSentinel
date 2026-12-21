#include "ui_main.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <numeric>

#include "export.hpp"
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

}  // namespace

// ============================================================================
// Tema e fontes
// ============================================================================
void SetupThemeAndFonts() {
  ImGuiIO& io = ImGui::GetIO();
  static const ImWchar ranges[] = {0x0020, 0x00FF, 0x2010, 0x2026, 0x2190, 0x2193, 0x2713, 0x2717, 0};
  ImFontConfig cfg;
  cfg.OversampleH = 2;
  cfg.OversampleV = 1;
  g_fontUi   = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f, &cfg, ranges);
  g_fontMono = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 15.0f, &cfg, ranges);
  g_fontBig  = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 26.0f, &cfg, ranges);
  if (!g_fontUi) g_fontUi = io.Fonts->AddFontDefault();     // fallback se as fontes não existirem
  if (!g_fontMono) g_fontMono = g_fontUi;
  if (!g_fontBig) g_fontBig = g_fontUi;
  io.FontDefault = g_fontUi;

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

  drawHeader();
  drawKpis();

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

  drawFooter();
  drawModals(dt);
  ImGui::End();
}

// ============================================================================
// 1. Header
// ============================================================================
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
  if (ImGui::Button(on ? tr(S::Pause) : tr(S::Start), ImVec2(92, 0))) data_.monitoring = !data_.monitoring;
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

  // Seletor de idioma PT | EN
  for (int i = 0; i < 2; ++i) {
    const bool sel = static_cast<int>(g_lang) == i;
    if (sel) ImGui::PushStyleColor(ImGuiCol_Button, rgb(0x58A6FF, 0.28f));
    if (ImGui::Button(i == 0 ? "PT" : "EN", ImVec2(38, 0)) && !sel) {
      g_lang = static_cast<Lang>(i);
      if (onLanguageChanged) onLanguageChanged();
    }
    if (sel) ImGui::PopStyleColor();
    ImGui::SameLine(0, 3);
  }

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
// 2. KPI cards
// ============================================================================
void UiMain::drawKpis() {
  const float sp = ImGui::GetStyle().ItemSpacing.x;
  const float cw = std::floor((ImGui::GetContentRegionAvail().x - 3 * sp) / 4.0f);
  const float ch = 108.0f;
  const auto& S_ = data_.sensors;
  const Sensor& pk = S_[data_.iCpuPkgTemp];
  const Sensor& ld = S_[data_.iCpuLoad];
  const Sensor& gp = S_[data_.iGpuTemp];
  float w1, c1, wn, cr;
  data_.thresholdsFor(pk, w1, c1);

  auto card = [&](const char* id, S title, auto&& body) {
    ImGui::BeginChild(id, ImVec2(cw, ch), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPosY(8);
    ImGui::TextColored(kDim, "%s", tr(title));
    body();
    ImGui::EndChild();
    ImGui::SameLine();
  };

  card("##k1", S::KpiCpu, [&] {
    ImGui::PushFont(g_fontBig);
    if (pk.valid()) ImGui::TextColored(statusColor(pk.cur, w1, c1), "%.0f°C / %.0f°C", pk.avg, pk.mx);
    else ImGui::TextColored(kDim, "- / -");
    ImGui::PopFont();
    dimText(tr(S::PkgAvgMax));
    ImGui::SameLine(0, 14);
    monoText(kText, "%s %.0f%%", tr(S::GlobalLoad), ld.cur);
  });

  card("##k2", S::KpiGpuStor, [&] {
    float hot = 0;
    for (int i : data_.nvmeTempIdx) hot = std::max(hot, S_[i].cur);
    data_.thresholdsFor(gp, wn, cr);
    ImGui::PushFont(g_fontBig);
    if (gp.valid()) ImGui::TextColored(statusColor(gp.cur, wn, cr), "%.0f°C", gp.cur);
    else ImGui::TextColored(kDim, "-");
    ImGui::SameLine(0, 18);
    if (hot > 0) ImGui::TextColored(statusColor(hot, data_.settings.nvmeWarn, data_.settings.nvmeCrit), "%.0f°C", hot);
    else ImGui::TextColored(kDim, "-");
    ImGui::PopFont();
    dimText(tr(S::GpuMain));
    ImGui::SameLine(0, 24);
    dimText(tr(S::NvmeHot));
  });

  card("##k3", S::KpiRam, [&] {
    const float used = S_[data_.iRamUsed].cur, frac = used / data_.totalRamGB;
    ImGui::PushFont(g_fontBig);
    ImGui::TextColored(kText, "%.1f / %.0f GB", used, data_.totalRamGB);
    ImGui::PopFont();
    styledBar(frac, statusColor(frac * 100, 85, 95));
    dimText(tr(S::RamUsed));
    ImGui::SameLine(0, 12);
    monoText(kText, "%.0f%%", frac * 100.0f);
  });

  // Último card sem SameLine final
  ImGui::BeginChild("##k4", ImVec2(cw, ch), true, ImGuiWindowFlags_NoScrollbar);
  ImGui::SetCursorPosY(8);
  ImGui::TextColored(kDim, "%s", tr(S::KpiWhea));
  const int w17 = data_.countWhea17(), thr = data_.countThrottle();
  ImGui::PushFont(g_fontBig);
  ImGui::TextColored(w17 > 0 ? kRed : kGreen, "%d", w17);
  ImGui::SameLine(0, 22);
  if (thr < 0) ImGui::TextColored(kDim, "-");
  else ImGui::TextColored(thr > 0 ? kRed : kGreen, "%d", thr);
  ImGui::PopFont();
  dimText(tr(S::PcieWhea));
  ImGui::TextColored(kDim, "%s", tr(S::ThrottleEv));
  ImGui::EndChild();
}

// ============================================================================
// 3a. Matriz de telemetria (esquerda)
// ============================================================================
void UiMain::drawTelemetry(float w, float h) {
  ImGui::BeginChild("##telemetry", ImVec2(w, h), true);
  const struct { Group g; S title; } secs[] = {{Group::Cpu, S::SecCpu}, {Group::Gpu, S::SecGpu},
                                              {Group::Nvme, S::SecNvme}, {Group::Ram, S::SecRam}};
  bool any = false;
  for (auto& s : secs) {
    bool has = false;
    for (auto& sn : data_.sensors)
      if (sn.group == s.g && sn.valid() && matches(sn.name, sn.device)) { has = true; break; }
    if (!has) continue;
    any = true;
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::CollapsingHeader(tr(s.title))) drawSensorTable(s.g);
  }
  if (data_.sensorsSimulated()) {
    ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
    ImGui::TextWrapped("%s", tr(S::SimulatedData));
    ImGui::PopStyleColor();
  }
  if (!data_.cpuTempAvailable) {
    ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
    ImGui::TextWrapped("%s", tr(S::NeedAdmin));
    ImGui::PopStyleColor();
  }
  if (!any) dimText(tr(S::NoMatches));
  ImGui::EndChild();
}

void UiMain::drawSensorTable(Group g) {
  const ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                             ImGuiTableFlags_PadOuterX;
  if (!ImGui::BeginTable(("##sens" + std::to_string(static_cast<int>(g))).c_str(), 6, tf)) return;
  ImGui::TableSetupColumn(tr(S::Sensor), ImGuiTableColumnFlags_WidthStretch, 2.6f);
  ImGui::TableSetupColumn(tr(S::Current), ImGuiTableColumnFlags_WidthStretch, 1.3f);
  ImGui::TableSetupColumn(tr(S::Min), ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn(tr(S::Avg), ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn(tr(S::Max), ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn(tr(S::Trend24h), ImGuiTableColumnFlags_WidthStretch, 3.2f);
  ImGui::TableHeadersRow();

  static float xs[kHistN];
  static bool xsInit = false;
  if (!xsInit) { for (int i = 0; i < kHistN; ++i) xs[i] = (i - (kHistN - 1)) / 60.0f; xsInit = true; }

  std::string lastDev;
  const float rowH = 30.0f;
  for (int i = 0; i < static_cast<int>(data_.sensors.size()); ++i) {
    const Sensor& s = data_.sensors[i];
    if (s.group != g || !s.valid() || !matches(s.name, s.device)) continue;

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
      ImPlot::SetupAxesLimits(-kHistN / 60.0, 0, s.mn - pad, s.mx + pad, ImPlotCond_Always);
      ImPlot::SetNextFillStyle(vc, 0.18f);
      ImPlot::PlotShaded("##f", xs + kHistN - s.hist.size(), s.hist.data(), static_cast<int>(s.hist.size()), s.mn - pad);
      ImPlot::SetNextLineStyle(vc, 1.3f);
      ImPlot::PlotLine("##l", xs + kHistN - s.hist.size(), s.hist.data(), static_cast<int>(s.hist.size()));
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
  ImGui::SameLine(0, 18);
  const bool expList = ImGui::SmallButton(tr(S::ExpList));
  ImGui::SameLine();
  const bool expFull = ImGui::SmallButton(tr(S::ExpListDecoded));
  if (data_.eventsSimulated()) {
    ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
    ImGui::TextWrapped("%s", tr(S::SimulatedData));
    ImGui::PopStyleColor();
  }
  if (!auditMsg_.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::TextWrapped("%s", auditMsg_.c_str());
    ImGui::PopStyleColor();
  }

  const ImGuiTableFlags tf = ImGuiTableFlags_Sortable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                             ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit;
  if (ImGui::BeginTable("##evt", 4, tf)) {
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn(tr(S::Severity), ImGuiTableColumnFlags_WidthFixed, 74, 0);
    ImGui::TableSetupColumn(tr(S::Timestamp), ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort |
                                                  ImGuiTableColumnFlags_PreferSortDescending, 128, 1);
    ImGui::TableSetupColumn(tr(S::EventId), ImGuiTableColumnFlags_WidthFixed, 52, 2);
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

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(rows.size()));
    while (clipper.Step()) {
      for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
        const WheaEvent& e = data_.events[rows[r]];
        ImGui::PushID(static_cast<int>(e.uid));
        ImGui::TableNextRow(0, 24);
        ImGui::TableSetColumnIndex(0);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##sel", selectedEvent_ == e.uid,
                              ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, ImVec2(0, 22)))
          selectedEvent_ = e.uid;
        severityBadge(ImGui::GetWindowDrawList(), ImVec2(p.x + 2, p.y + 2), e.sev, 66, 18);
        ImGui::TableSetColumnIndex(1);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        monoText(kText, "%s", e.timestamp.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        monoText(e.id == 17 ? kRed : kText, "%d", e.id);
        ImGui::TableSetColumnIndex(3);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        ImGui::TextUnformatted(e.device.c_str());
        ImGui::PopID();
      }
    }
    ImGui::EndTable();

    if (expList || expFull) {  // o que está na tabela: mesmo filtro e mesma ordem
      std::vector<const WheaEvent*> out;
      for (int i : rows) out.push_back(&data_.events[i]);
      const std::string path = ExportAuditCsv(out, expFull, data_.settings, data_.eventsSimulated());
      auditMsg_ = path.empty() ? tr(S::ExpFailed) : tr(S::ExpSaved) + (" " + path);
    }
  }
  ImGui::EndChild();
}

void UiMain::drawEventDetails(float h) {
  ImGui::BeginChild("##details", ImVec2(0, h), true);
  ImGui::TextColored(kText, "%s", tr(S::Decoder));
  const WheaEvent* ev = nullptr;
  for (auto& e : data_.events) if (e.uid == selectedEvent_) { ev = &e; break; }
  if (ev) {
    ImGui::SameLine(0, 18);
    if (ImGui::SmallButton(tr(S::ExpEvent))) {
      const std::string path = ExportEventTxt(*ev, data_.settings, data_.eventsSimulated());
      eventMsg_ = path.empty() ? tr(S::ExpFailed) : tr(S::ExpSaved) + (" " + path);
      eventMsgUid_ = ev->uid;
    }
    if (eventMsgUid_ == ev->uid) {
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::TextWrapped("%s", eventMsg_.c_str());
      ImGui::PopStyleColor();
    }
  }
  ImGui::Separator();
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
  severityBadge(ImGui::GetWindowDrawList(), p, ev->sev, 66, 18);
  ImGui::Dummy(ImVec2(66, 18));
  ImGui::SameLine();
  monoText(kDim, "ID %d  ·  %s", ev->id, ev->timestamp.c_str());

  field(S::DevPcie, [&] { ImGui::TextUnformatted(ev->device.c_str()); });
  field(S::Location, [&] { monoText(kText, "%s", ev->bdf.c_str()); });
  field(S::VendorDevice, [&] { monoText(kCyan, "%s", ev->vendorDevice.c_str()); });
  field(S::Description, [&] { ImGui::TextWrapped("%s", kindDesc(ev->kind)); });
  if (!ev->detail.empty()) field(S::AerDetail, [&] { ImGui::TextWrapped("%s", ev->detail.c_str()); });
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
  });
  ImGui::EndChild();
}

// ============================================================================
// 4. Footer
// ============================================================================
void UiMain::drawFooter() {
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
  const bool rec = false;  // gravação CSV ainda não existe no protótipo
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
  ImGui::SetNextWindowSize(ImVec2(560, 0));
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
      exportSeal_ = "-";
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
  ImGui::SetNextWindowSize(ImVec2(580, 0));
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
  ImGui::SetNextItemWidth(300);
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
    ImGui::SameLine(80);
    ImGui::SetNextItemWidth(190);
    char id1[16], id2[16];
    std::snprintf(id1, sizeof id1, "##w%d", static_cast<int>(name));
    std::snprintf(id2, sizeof id2, "##c%d", static_cast<int>(name));
    ImGui::SliderFloat(id1, warn, lo, hi, (std::string(tr(S::SetWarn)) + " %.0f°C").c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(190);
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
  ImGui::SetNextWindowSize(ImVec2(std::min(980.0f, vp->WorkSize.x - 60), std::min(600.0f, vp->WorkSize.y - 60)));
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
  const int n = static_cast<int>(s.hist.size());
  for (int i = 0; i < n; ++i) xs[i] = (i - (n - 1)) / 60.0f;
  const float pad = std::max(1.0f, (s.mx - s.mn) * 0.2f);

  // Picos locais: os 3 maiores separados por >= 12 amostras (1h)
  std::vector<int> idx(n);
  std::iota(idx.begin(), idx.end(), 0);
  std::sort(idx.begin(), idx.end(), [&](int a, int b) { return s.hist[a] > s.hist[b]; });
  std::vector<int> peaks;
  for (int i : idx) {
    if (peaks.size() >= 3) break;
    bool far = true;
    for (int p : peaks) if (std::abs(p - i) < 60) far = false;
    if (far) peaks.push_back(i);
  }

  if (ImPlot::BeginPlot("##big", ImVec2(-1, -1), ImPlotFlags_Crosshairs | ImPlotFlags_NoLegend)) {
    ImPlot::SetupAxes(tr(S::HoursAgo), s.unit);
    ImPlot::SetupAxisLimits(ImAxis_X1, -kHistN / 60.0, 0, ImPlotCond_Once);
    ImPlot::SetupAxisLimits(ImAxis_Y1, s.mn - pad, s.mx + pad, ImPlotCond_Once);
    ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -kHistN / 60.0, 0);
    ImPlot::SetupAxisFormat(ImAxis_X1, "%g min");
    const ImVec4 lc = kCyan;
    ImPlot::SetNextFillStyle(lc, 0.15f);
    ImPlot::PlotShaded("##fill", xs, s.hist.data(), n, s.mn - pad);
    ImPlot::SetNextLineStyle(lc, 2.0f);
    ImPlot::PlotLine("##line", xs, s.hist.data(), n);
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
      int k = std::clamp(static_cast<int>(std::lround(m.x * 60.0)) + n - 1, 0, n - 1);
      ImGui::BeginTooltip();
      monoText(kText, "%.1f min  →  %.*f %s", xs[k], s.decimals, s.hist[k], s.unit);
      ImGui::EndTooltip();
    }
    ImPlot::EndPlot();
  }
  ImGui::EndPopup();
}

}  // namespace ws
