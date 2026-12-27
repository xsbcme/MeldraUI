#include "../../CompositionSurface.h"
#include "../../OverlayGraphicsBackend.h"
#include "../../Win32Support.h"
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_2.h>
#include <meldra/renderers/Dx11.h>
#include <stdexcept>
#include <wrl/client.h>
namespace meldra::hosting::detail
{
using Microsoft::WRL::ComPtr;
namespace
{
class D3D11OverlayBackend final : public OverlayGraphicsBackend
{
  public:
    D3D11OverlayBackend(HWND window, unsigned width, unsigned height, bool topMost)
        : width_(width), height_(height)
    {
        constexpr UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_1_0_CORE;
        Check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, nullptr, 0,
                                D3D11_SDK_VERSION, &device_, &level, &context_),
              "D3D11CreateDevice");
        if (level < D3D_FEATURE_LEVEL_10_0)
            throw std::runtime_error("Overlay requires Direct3D feature level 10_0 or later");
        ComPtr<IDXGIDevice> dxgiDevice;
        Check(device_.As(&dxgiDevice), "QueryInterface IDXGIDevice");
        ComPtr<IDXGIAdapter> adapter;
        Check(dxgiDevice->GetAdapter(&adapter), "IDXGIDevice::GetAdapter");
        ComPtr<IDXGIFactory2> factory;
        Check(adapter->GetParent(IID_PPV_ARGS(&factory)), "IDXGIAdapter::GetParent");
        ComPtr<IDCompositionDevice> composition;
        Check(DCompositionCreateDevice(dxgiDevice.Get(), IID_PPV_ARGS(&composition)),
              "DCompositionCreateDevice");
        surface_.Create(window, factory.Get(), device_.Get(), composition.Get(), width_, height_, topMost);
        CreateTarget();
        renderer_ = std::make_unique<renderers::Dx11>(device_.Get(), context_.Get());
    }
    ~D3D11OverlayBackend() override
    {
        renderer_.reset();
        if (context_)
        {
            ID3D11RenderTargetView *none = nullptr;
            context_->OMSetRenderTargets(1, &none, nullptr);
            context_->Flush();
        }
        target_.Reset();
    }
    void Resize(unsigned width, unsigned height) override
    {
        if (width == 0 || height == 0 || (width == width_ && height == height_))
            return;
        ID3D11RenderTargetView *none = nullptr;
        context_->OMSetRenderTargets(1, &none, nullptr);
        context_->Flush();
        target_.Reset();
        width_ = height_ = 0;
        surface_.Resize(width, height);
        CreateTarget();
        width_ = width;
        height_ = height;
    }
    void Render(const graphics::RenderFrame &frame) override
    {
        ID3D11RenderTargetView *target = target_.Get();
        context_->OMSetRenderTargets(1, &target, nullptr);
        constexpr float transparent[4]{0, 0, 0, 0};
        context_->ClearRenderTargetView(target, transparent);
        renderer_->Render(frame);
        surface_.Present();
    }

  private:
    void CreateTarget()
    {
        ComPtr<ID3D11Texture2D> buffer;
        Check(surface_.SwapChain()->GetBuffer(0, IID_PPV_ARGS(&buffer)), "IDXGISwapChain::GetBuffer");
        Check(device_->CreateRenderTargetView(buffer.Get(), nullptr, &target_),
              "ID3D11Device::CreateRenderTargetView");
    }
    unsigned width_ = 0;
    unsigned height_ = 0;
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    CompositionSurface surface_;
    ComPtr<ID3D11RenderTargetView> target_;
    std::unique_ptr<renderers::Dx11> renderer_;
};
} // namespace
std::unique_ptr<OverlayGraphicsBackend> CreateOverlayGraphicsBackend(HWND window, unsigned width,
                                                                     unsigned height, bool topMost)
{
    return std::make_unique<D3D11OverlayBackend>(window, width, height, topMost);
}
} // namespace meldra::hosting::detail
