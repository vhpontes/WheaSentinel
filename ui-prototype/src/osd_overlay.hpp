// osd_overlay.hpp - Janela secundária flutuante, translúcida e sempre no topo (Modo OSD).
// Implementada com uma janela Win32 em camadas (WS_EX_LAYERED) desenhada via GDI: leve,
// independente do ImGui, não rouba o foco e pode ser arrastada com o mouse.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <functional>

#include "telemetry_mock.hpp"

namespace ws {

class OsdOverlay {
 public:
  bool create(HINSTANCE inst, const TelemetryMock* data);
  void destroy();
  void setVisible(bool v);
  bool visible() const { return visible_; }
  void toggle() { setVisible(!visible_); }
  void setOnClose(std::function<void()> cb) { onClose_ = std::move(cb); }

 private:
  static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
  LRESULT handle(HWND, UINT, WPARAM, LPARAM);
  void paint(HDC dc, int w, int h);
  void makeFonts();  // recria as fontes GDI com a face do idioma atual (YaHei UI / Yu Gothic UI para ZH / JA)

  HWND hwnd_ = nullptr;
  HFONT fontUi_ = nullptr, fontMono_ = nullptr, fontBold_ = nullptr;
  int fontLang_ = -1;
  const TelemetryMock* data_ = nullptr;
  bool visible_ = false;
  std::function<void()> onClose_;
};

}  // namespace ws
