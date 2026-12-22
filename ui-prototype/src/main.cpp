// main.cpp - Ponto de entrada Win32: janela principal, ícone na bandeja, loop de mensagens e ImGui.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include <string>

#include "dx11_backend.hpp"
#include "i18n.hpp"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "implot.h"
#include "osd_overlay.hpp"
#include "telemetry.hpp"
#include "ui_main.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

constexpr UINT WM_TRAYICON = WM_APP + 1;
constexpr UINT kTrayId = 1;
enum : UINT { ID_TRAY_SHOW = 1001, ID_TRAY_TOGGLE, ID_TRAY_OSD, ID_TRAY_EXIT };
constexpr int IDI_APPICON = 101;

ws::Telemetry* g_data = nullptr;
ws::Dx11Backend g_dx;
ws::OsdOverlay g_osd;
ws::UiMain* g_ui = nullptr;
NOTIFYICONDATAW g_nid{};
bool g_hidden = false;   // janela principal oculta na bandeja
bool g_running = true;

std::wstring widen(const char* s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  std::wstring w(n > 0 ? n - 1 : 0, L'\0');
  if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
  return w;
}

void setTrayTip() {
  std::wstring tip = L"WheaSentinel — " + widen(ws::tr(g_data->monitoring ? ws::S::Monitoring : ws::S::Paused));
  wcsncpy_s(g_nid.szTip, tip.c_str(), _TRUNCATE);
  g_nid.uFlags = NIF_TIP;
  Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

void addTrayIcon(HWND hwnd, HINSTANCE inst) {
  g_nid = {};
  g_nid.cbSize = sizeof g_nid;
  g_nid.hWnd = hwnd;
  g_nid.uID = kTrayId;
  g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  g_nid.uCallbackMessage = WM_TRAYICON;
  g_nid.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APPICON));
  if (!g_nid.hIcon) g_nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
  Shell_NotifyIconW(NIM_ADD, &g_nid);
  setTrayTip();
}

void showBalloon(const std::wstring& title, const std::wstring& text) {
  NOTIFYICONDATAW n = g_nid;
  n.uFlags = NIF_INFO;
  n.dwInfoFlags = NIIF_WARNING;
  wcsncpy_s(n.szInfoTitle, title.c_str(), _TRUNCATE);
  wcsncpy_s(n.szInfo, text.c_str(), _TRUNCATE);
  Shell_NotifyIconW(NIM_MODIFY, &n);
}

void showMainWindow(HWND hwnd) {
  g_hidden = false;
  ShowWindow(hwnd, SW_SHOW);
  if (IsIconic(hwnd)) ShowWindow(hwnd, SW_RESTORE);  // SW_RESTORE numa janela maximizada a reduziria
  SetForegroundWindow(hwnd);
}

void showTrayMenu(HWND hwnd) {
  HMENU m = CreatePopupMenu();
  AppendMenuW(m, MF_STRING, ID_TRAY_SHOW, widen(ws::tr(ws::S::TrayShow)).c_str());
  AppendMenuW(m, MF_STRING, ID_TRAY_TOGGLE, widen(ws::tr(ws::S::TrayToggle)).c_str());
  AppendMenuW(m, MF_STRING | (g_osd.visible() ? MF_CHECKED : 0), ID_TRAY_OSD, widen(ws::tr(ws::S::TrayOsd)).c_str());
  AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(m, MF_STRING, ID_TRAY_EXIT, widen(ws::tr(ws::S::TrayExit)).c_str());
  POINT pt;
  GetCursorPos(&pt);
  SetForegroundWindow(hwnd);  // necessário para o menu fechar ao clicar fora
  TrackPopupMenu(m, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
  PostMessageW(hwnd, WM_NULL, 0, 0);
  DestroyMenu(m);
}

void toggleOsd() {
  g_osd.toggle();
  if (g_ui) g_ui->osdActive = g_osd.visible();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return TRUE;
  switch (msg) {
    case WM_SIZE:
      if (wp != SIZE_MINIMIZED) g_dx.resize(LOWORD(lp), HIWORD(lp));
      return 0;
    case WM_GETMINMAXINFO:
      reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {360, 520};
      return 0;
    case WM_SYSCOMMAND:
      if ((wp & 0xFFF0) == SC_KEYMENU) return 0;  // desativa o menu ALT
      break;
    case WM_CLOSE:
      if (g_data && g_data->settings.minimizeToTray) {  // fechar = enviar para a bandeja
        g_hidden = true;
        ShowWindow(hwnd, SW_HIDE);
        return 0;
      }
      DestroyWindow(hwnd);
      return 0;
    case WM_TRAYICON:
      if (LOWORD(lp) == WM_LBUTTONDBLCLK || LOWORD(lp) == WM_LBUTTONUP) showMainWindow(hwnd);
      else if (LOWORD(lp) == WM_RBUTTONUP) showTrayMenu(hwnd);
      return 0;
    case WM_COMMAND:
      switch (LOWORD(wp)) {
        case ID_TRAY_SHOW: showMainWindow(hwnd); break;
        case ID_TRAY_TOGGLE: g_data->monitoring = !g_data->monitoring; setTrayTip(); break;
        case ID_TRAY_OSD: toggleOsd(); break;
        case ID_TRAY_EXIT: DestroyWindow(hwnd); break;
      }
      return 0;
    case WM_DESTROY:
      g_running = false;
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);  // seletor de pastas das Configurações
  // Instância única
  HANDLE mtx = CreateMutexW(nullptr, TRUE, L"Local\\WheaSentinelUIPrototype");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

  ImGui_ImplWin32_EnableDpiAwareness();
  const float dpi = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY));

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof wc;
  wc.style = CS_CLASSDC;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = inst;
  wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APPICON));
  wc.hIconSm = wc.hIcon;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpszClassName = L"WheaSentinelMain";
  RegisterClassExW(&wc);
  HWND hwnd = CreateWindowW(wc.lpszClassName, L"WheaSentinel", WS_OVERLAPPEDWINDOW, 100, 60,
                            static_cast<int>(1520 * dpi), static_cast<int>(940 * dpi), nullptr, nullptr, inst, nullptr);
  if (!hwnd || !g_dx.create(hwnd)) {
    MessageBoxW(nullptr, L"Falha ao inicializar Direct3D 11 / Failed to initialise Direct3D 11", L"WheaSentinel",
                MB_ICONERROR);
    return 1;
  }
  ShowWindow(hwnd, SW_MAXIMIZE);  // inicia maximizado
  ShowWindow(hwnd, SW_SHOW);      // o Windows pode trocar o 1º ShowWindow pelo que o lançador pediu
  UpdateWindow(hwnd);

  // Idioma inicial conforme o Windows
  switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_PORTUGUESE: ws::g_lang = ws::Lang::PT; break;
    case LANG_SPANISH:    ws::g_lang = ws::Lang::ES; break;
    case LANG_FRENCH:     ws::g_lang = ws::Lang::FR; break;
    case LANG_GERMAN:     ws::g_lang = ws::Lang::DE; break;
    case LANG_CHINESE:    ws::g_lang = ws::Lang::ZH; break;
    case LANG_JAPANESE:   ws::g_lang = ws::Lang::JA; break;
    case LANG_RUSSIAN:    ws::g_lang = ws::Lang::RU; break;
    default:              ws::g_lang = ws::Lang::EN; break;
  }

  // "--simulado" abre o protótipo só com dados fictícios, sempre marcados.
  ws::Telemetry data(wcsstr(GetCommandLineW(), L"--simulado") != nullptr);
  g_data = &data;
  ws::UiMain ui(data);
  g_ui = &ui;
  ui.onToggleOsd = toggleOsd;
  ui.onLanguageChanged = setTrayTip;

  g_osd.create(inst, &data);
  g_osd.setOnClose([&ui] { ui.osdActive = false; });
  addTrayIcon(hwnd, inst);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
  io.IniFilename = nullptr;  // protótipo: não persiste layout
  ws::SetupThemeAndFonts();
  ImGui::GetStyle().ScaleAllSizes(dpi);
  io.FontGlobalScale = dpi;
  ImGui_ImplWin32_Init(hwnd);
  ImGui_ImplDX11_Init(g_dx.device(), g_dx.context());

  const float clear[4] = {0x12 / 255.0f, 0x14 / 255.0f, 0x17 / 255.0f, 1.0f};
  while (g_running) {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
      if (msg.message == WM_QUIT) g_running = false;
    }
    if (!g_running) break;

    data.update(io.DeltaTime > 0 ? io.DeltaTime : 1.0f / 60.0f);
    if (data.takeNewEventFlag()) {  // alertas do canal "bandeja" e bipe
      std::string dev;  // o mais novo que não é filtrado
      for (const auto& e : data.events)
        if (!e.ignored) { dev = e.device; break; }
      if (data.settings.trayBalloon)
        showBalloon(L"WheaSentinel", widen(ws::tr(ws::S::TrayNewEvent)) + L": " + widen(dev.c_str()));
      if (data.settings.beep) MessageBeep(MB_ICONWARNING);
    }

    if (g_hidden || IsIconic(hwnd)) { Sleep(100); continue; }  // sem custo de render na bandeja

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    ui.render(io.DeltaTime);
    ImGui::Render();
    g_dx.beginFrame(clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    if (!g_dx.present()) Sleep(50);
  }

  Shell_NotifyIconW(NIM_DELETE, &g_nid);
  g_osd.destroy();
  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImPlot::DestroyContext();
  ImGui::DestroyContext();
  g_dx.shutdown();
  DestroyWindow(hwnd);
  UnregisterClassW(wc.lpszClassName, inst);
  if (mtx) CloseHandle(mtx);
  return 0;
}
