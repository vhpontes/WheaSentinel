#include "dx11_backend.hpp"

namespace ws {

bool Dx11Backend::create(HWND hwnd) {
  DXGI_SWAP_CHAIN_DESC sd{};
  sd.BufferCount = 2;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferDesc.RefreshRate = {60, 1};
  sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = hwnd;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
  D3D_FEATURE_LEVEL got;
  HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                             D3D11_SDK_VERSION, &sd, &swap_, &device_, &got, &ctx_);
  if (FAILED(hr))  // fallback para o rasterizador WARP (VMs sem GPU)
    hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                       &sd, &swap_, &device_, &got, &ctx_);
  if (FAILED(hr)) return false;
  createTarget();
  return true;
}

void Dx11Backend::createTarget() {
  ID3D11Texture2D* back = nullptr;
  swap_->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back));
  if (back) {
    device_->CreateRenderTargetView(back, nullptr, &rtv_);
    back->Release();
  }
}

void Dx11Backend::releaseTarget() {
  if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
}

void Dx11Backend::resize(UINT w, UINT h) {
  if (!swap_ || w == 0 || h == 0) return;
  releaseTarget();
  swap_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
  createTarget();
}

void Dx11Backend::beginFrame(const float rgba[4]) {
  ctx_->OMSetRenderTargets(1, &rtv_, nullptr);
  ctx_->ClearRenderTargetView(rtv_, rgba);
}

bool Dx11Backend::present() {
  HRESULT hr = swap_->Present(1, occluded_ ? DXGI_PRESENT_TEST : 0);
  occluded_ = (hr == DXGI_STATUS_OCCLUDED);
  return !occluded_;
}

void Dx11Backend::shutdown() {
  releaseTarget();
  if (swap_) { swap_->Release(); swap_ = nullptr; }
  if (ctx_) { ctx_->Release(); ctx_ = nullptr; }
  if (device_) { device_->Release(); device_ = nullptr; }
}

}  // namespace ws
