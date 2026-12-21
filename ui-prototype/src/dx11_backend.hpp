// dx11_backend.hpp - Inicialização Direct3D 11 + DXGI swap chain para a janela principal.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

namespace ws {

class Dx11Backend {
 public:
  ~Dx11Backend() { shutdown(); }
  bool create(HWND hwnd);
  void shutdown();
  void resize(UINT w, UINT h);
  // Limpa o back buffer com a cor de fundo e o define como alvo de render.
  void beginFrame(const float rgba[4]);
  // Apresenta o frame (vsync). Retorna false se a janela está oclusa.
  bool present();

  ID3D11Device* device() const { return device_; }
  ID3D11DeviceContext* context() const { return ctx_; }

 private:
  void createTarget();
  void releaseTarget();
  ID3D11Device* device_ = nullptr;
  ID3D11DeviceContext* ctx_ = nullptr;
  IDXGISwapChain* swap_ = nullptr;
  ID3D11RenderTargetView* rtv_ = nullptr;
  bool occluded_ = false;
};

}  // namespace ws
