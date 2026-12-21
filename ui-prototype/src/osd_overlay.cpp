#include "osd_overlay.hpp"

#include <cstdio>
#include <string>

#include "i18n.hpp"

namespace ws {
namespace {
constexpr int kW = 270, kH = 168;
constexpr UINT_PTR kTimer = 1;

std::wstring widen(const char* s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  std::wstring w(n > 0 ? n - 1 : 0, L'\0');
  if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
  return w;
}
COLORREF tempColor(float v, float warn, float crit) {
  if (v >= crit) return RGB(0xF8, 0x51, 0x49);
  if (v >= warn) return RGB(0xD2, 0x99, 0x22);
  return RGB(0x2E, 0xA0, 0x43);
}
}  // namespace

bool OsdOverlay::create(HINSTANCE inst, const Telemetry* data) {
  data_ = data;
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof wc;
  wc.lpfnWndProc = proc;
  wc.hInstance = inst;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.lpszClassName = L"WheaSentinelOSD";
  RegisterClassExW(&wc);

  RECT wa{};
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
  hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName,
                          L"WheaSentinel OSD", WS_POPUP, wa.right - kW - 16, wa.bottom - kH - 64, kW, kH, nullptr, nullptr,
                          inst, this);
  if (!hwnd_) return false;
  SetLayeredWindowAttributes(hwnd_, 0, 215, LWA_ALPHA);  // ~84% opaco: translúcido sobre o desktop/jogo
  HRGN rgn = CreateRoundRectRgn(0, 0, kW + 1, kH + 1, 14, 14);
  SetWindowRgn(hwnd_, rgn, TRUE);

  makeFonts();
  return true;
}

void OsdOverlay::makeFonts() {
  for (HFONT* f : {&fontUi_, &fontMono_, &fontBold_}) if (*f) { DeleteObject(*f); *f = nullptr; }
  const wchar_t* face = L"Segoe UI";
  if (g_lang == Lang::ZH) face = L"Microsoft YaHei UI";
  else if (g_lang == Lang::JA) face = L"Yu Gothic UI";
  fontUi_ = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
  fontBold_ = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
  fontMono_ = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Consolas");
  fontLang_ = static_cast<int>(g_lang);
}

void OsdOverlay::destroy() {
  if (hwnd_) { KillTimer(hwnd_, kTimer); DestroyWindow(hwnd_); hwnd_ = nullptr; }
  for (HFONT* f : {&fontUi_, &fontMono_, &fontBold_}) if (*f) { DeleteObject(*f); *f = nullptr; }
}

void OsdOverlay::setVisible(bool v) {
  if (!hwnd_) return;
  visible_ = v;
  if (v) { SetTimer(hwnd_, kTimer, 500, nullptr); ShowWindow(hwnd_, SW_SHOWNA); InvalidateRect(hwnd_, nullptr, FALSE); }
  else   { KillTimer(hwnd_, kTimer); ShowWindow(hwnd_, SW_HIDE); }
}

LRESULT CALLBACK OsdOverlay::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) {
    auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
    SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
  }
  auto* self = reinterpret_cast<OsdOverlay*>(GetWindowLongPtrW(h, GWLP_USERDATA));
  return self ? self->handle(h, m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT OsdOverlay::handle(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_TIMER: InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_NCHITTEST: return HTCAPTION;  // arrastar em qualquer ponto
    case WM_NCRBUTTONUP:
      setVisible(false);
      if (onClose_) onClose_();
      return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(h, &ps);
      HDC mem = CreateCompatibleDC(dc);
      HBITMAP bmp = CreateCompatibleBitmap(dc, kW, kH);
      HGDIOBJ old = SelectObject(mem, bmp);
      paint(mem, kW, kH);
      BitBlt(dc, 0, 0, kW, kH, mem, 0, 0, SRCCOPY);
      SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem);
      EndPaint(h, &ps);
      return 0;
    }
  }
  return DefWindowProcW(h, m, w, l);
}

void OsdOverlay::paint(HDC dc, int w, int h) {
  if (fontLang_ != static_cast<int>(g_lang)) makeFonts();
  // Fundo, borda sutil
  HBRUSH bg = CreateSolidBrush(RGB(0x12, 0x14, 0x17));
  RECT rc{0, 0, w, h};
  FillRect(dc, &rc, bg);
  DeleteObject(bg);
  HPEN pen = CreatePen(PS_SOLID, 1, RGB(0x2A, 0x2E, 0x35));
  HGDIOBJ op = SelectObject(dc, pen);
  HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
  RoundRect(dc, 0, 0, w, h, 14, 14);
  SelectObject(dc, op); SelectObject(dc, ob); DeleteObject(pen);
  SetBkMode(dc, TRANSPARENT);

  auto text = [&](HFONT f, COLORREF c, int x, int y, const std::wstring& s) {
    SelectObject(dc, f); SetTextColor(dc, c);
    TextOutW(dc, x, y, s.c_str(), static_cast<int>(s.size()));
  };
  const COLORREF fg = RGB(0xE6, 0xED, 0xF3), dim = RGB(0x8B, 0x94, 0x9E);

  // Cabeçalho: indicador de status + título
  const bool on = data_->monitoring;
  const bool pulse = (GetTickCount() / 500) % 2 == 0;
  COLORREF dot = on ? (pulse ? RGB(0x2E, 0xA0, 0x43) : RGB(0x1F, 0x6B, 0x2D)) : RGB(0xD2, 0x99, 0x22);
  HBRUSH db = CreateSolidBrush(dot);
  HGDIOBJ obr = SelectObject(dc, db);
  HGDIOBJ opn = SelectObject(dc, GetStockObject(NULL_PEN));
  Ellipse(dc, 14, 16, 24, 26);
  SelectObject(dc, obr); SelectObject(dc, opn); DeleteObject(db);
  text(fontBold_, fg, 32, 10, L"WheaSentinel");
  text(fontUi_, dim, 140, 11, widen(on ? tr(S::Monitoring) : tr(S::Paused)));

  const auto& s = data_->sensors;
  auto line = [&](int y, const wchar_t* label, const std::wstring& val, COLORREF c) {
    text(fontUi_, dim, 16, y + 1, label);
    text(fontMono_, c, 84, y, val);
  };
  wchar_t b[96];
  const Sensor& pk = s[data_->iCpuPkgTemp];
  float wn, cr;
  data_->thresholdsFor(pk, wn, cr);
  if (pk.valid()) swprintf(b, 96, L"%2.0f°C  %3.0f%%", pk.cur, s[data_->iCpuLoad].cur);
  else swprintf(b, 96, L"--  %3.0f%%", s[data_->iCpuLoad].cur);
  line(38, L"CPU", b, tempColor(pk.cur, wn, cr));
  const Sensor& g = s[data_->iGpuTemp];
  data_->thresholdsFor(g, wn, cr);
  if (g.valid()) swprintf(b, 96, L"%2.0f°C  %3.0f%%", g.cur, s[data_->iGpuLoad].cur);
  else swprintf(b, 96, L"--  %3.0f%%", s[data_->iGpuLoad].cur);
  line(60, L"GPU", b, tempColor(g.cur, wn, cr));
  float hot = 0;
  for (int i : data_->nvmeTempIdx) hot = hot > s[i].cur ? hot : s[i].cur;
  wn = data_->settings.nvmeWarn;
  cr = data_->settings.nvmeCrit;
  swprintf(b, 96, L"%2.0f°C", hot);
  line(82, L"NVMe", b, tempColor(hot, wn, cr));
  swprintf(b, 96, L"%.1f / %.0f GB", s[data_->iRamUsed].cur, data_->totalRamGB);
  line(104, L"RAM", b, fg);
  const int w17 = data_->countWhea17(), thr = data_->countThrottle();
  if (thr < 0) swprintf(b, 96, L"WHEA17: %d   THR: --", w17);  // -1 = sem leitura (sem administrador)
  else swprintf(b, 96, L"WHEA17: %d   THR: %d", w17, thr);
  text(fontMono_, w17 > 0 ? RGB(0xF8, 0x51, 0x49) : RGB(0x2E, 0xA0, 0x43), 16, 128, b);
  text(fontUi_, dim, 16, 148, widen(tr(S::OsdRightClick)));
}

}  // namespace ws
