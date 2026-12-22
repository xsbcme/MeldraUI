#include "../../OverlayGraphicsBackend.h"
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_2.h>
#include <iomanip>
#include <meldra/renderers/Dx11.h>
#include <sstream>
#include <stdexcept>
#include <wrl/client.h>
namespace meldra::hosting::detail
{
using Microsoft::WRL::ComPtr;
namespace
{
[[noreturn]] void ThrowHresult(HRESULT result, const char *operation)
{
    std::ostringstream message;
    message << operation << " failed (HRESULT 0x" << std::hex << std::setw(8) << std::setfill('0')
            << static_cast<unsigned long>(result) << ')';
    throw std::runtime_error(message.str());
}
void Check(HRESULT result, const char *operation)
{
    if (FAILED(result))
        ThrowHresult(result, operation);
}
class D3D11OverlayBackend final : public OverlayGraphicsBackend
{
  public:
    D3D11OverlayBackend(HWND window, unsigned width, unsigned height, bool topMost)
        : window_(window), width_(width), height_(height)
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
        DXGI_SWAP_CHAIN_DESC1 description{};
        description.Width = width_;
        description.Height = height_;
        description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        description.SampleDesc.Count = 1;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.BufferCount = 2;
        description.Scaling = DXGI_SCALING_STRETCH;
        description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        Check(factory->CreateSwapChainForComposition(device_.Get(), &description, nullptr, &swapChain_),
              "CreateSwapChainForComposition");
        Check(DCompositionCreateDevice(dxgiDevice.Get(), IID_PPV_ARGS(&composition_)),
              "DCompositionCreateDevice");
        Check(composition_->CreateTargetForHwnd(window_, topMost ? TRUE : FALSE, &compositionTarget_),
              "IDCompositionDevice::CreateTargetForHwnd");
        Check(composition_->CreateVisual(&visual_), "IDCompositionDevice::CreateVisual");
        Check(visual_->SetContent(swapChain_.Get()), "IDCompositionVisual::SetContent");
        Check(compositionTarget_->SetRoot(visual_.Get()), "IDCompositionTarget::SetRoot");
        Check(composition_->Commit(), "IDCompositionDevice::Commit");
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
        visual_.Reset();
        compositionTarget_.Reset();
        composition_.Reset();
        swapChain_.Reset();
        context_.Reset();
        device_.Reset();
    }
    void Resize(unsigned width, unsigned height) override
    {
        if (width == 0 || height == 0 || (width == width_ && height == height_))
            return;
        ID3D11RenderTargetView *none = nullptr;
        context_->OMSetRenderTargets(1, &none, nullptr);
        context_->Flush();
        target_.Reset();
        Check(swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0),
              "IDXGISwapChain::ResizeBuffers");
        width_ = width;
        height_ = height;
        CreateTarget();
    }
    void Render(const graphics::RenderFrame &frame) override
    {
        ID3D11RenderTargetView *target = target_.Get();
        context_->OMSetRenderTargets(1, &target, nullptr);
        constexpr float transparent[4]{0, 0, 0, 0};
        context_->ClearRenderTargetView(target, transparent);
        renderer_->Render(frame);
        Check(swapChain_->Present(1, 0), "IDXGISwapChain::Present");
    }

  private:
    void CreateTarget()
    {
        ComPtr<ID3D11Texture2D> buffer;
        Check(swapChain_->GetBuffer(0, IID_PPV_ARGS(&buffer)), "IDXGISwapChain::GetBuffer");
        Check(device_->CreateRenderTargetView(buffer.Get(), nullptr, &target_),
              "ID3D11Device::CreateRenderTargetView");
    }
    HWND window_ = nullptr;
    unsigned width_ = 0;
    unsigned height_ = 0;
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain1> swapChain_;
    ComPtr<ID3D11RenderTargetView> target_;
    ComPtr<IDCompositionDevice> composition_;
    ComPtr<IDCompositionTarget> compositionTarget_;
    ComPtr<IDCompositionVisual> visual_;
    std::unique_ptr<renderers::Dx11> renderer_;
};
} // namespace
std::unique_ptr<OverlayGraphicsBackend> CreateOverlayGraphicsBackend(HWND window, unsigned width, unsigned height,
                                                                       bool topMost)
{
    return std::make_unique<D3D11OverlayBackend>(window, width, height, topMost);
}
} // namespace meldra::hosting::detail
