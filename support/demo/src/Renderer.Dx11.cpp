#include "Renderer.h"
#include <d3d11.h>
#include <meldra/renderers/Dx11.h>
#include <wrl/client.h>
namespace meldra::demo
{
using Microsoft::WRL::ComPtr;
namespace
{
class Dx11 final : public Renderer
{
  public:
    ~Dx11() override
    {
        uiRenderer_.reset();
    }
    void Initialize(HWND window, bool software) override
    {
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferCount = 2;
        desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.OutputWindow = window;
        desc.SampleDesc.Count = 1;
        desc.Windowed = TRUE;
        desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        const auto create = [&](D3D_DRIVER_TYPE type) {
            return D3D11CreateDeviceAndSwapChain(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                                                 &desc, swap_.ReleaseAndGetAddressOf(),
                                                 device_.ReleaseAndGetAddressOf(), nullptr,
                                                 commands_.ReleaseAndGetAddressOf());
        };
        HRESULT result = create(software ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE);
        if (FAILED(result) && !software)
            result = create(D3D_DRIVER_TYPE_WARP);
        Check(result, "Create DX11 device");
        CreateTarget();
        uiRenderer_ = std::make_unique<renderers::Dx11>(device_.Get(), commands_.Get());
    }
    void Resize(unsigned width, unsigned height) override
    {
        commands_->OMSetRenderTargets(0, nullptr, nullptr);
        target_.Reset();
        Check(swap_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0), "Resize DX11 swapchain");
        CreateTarget();
    }
    bool NewFrame() override
    {
        return true;
    }
    void Render(const graphics::RenderFrame &data) override
    {
        constexpr float clear[]{0.025f, 0.025f, 0.035f, 1};
        auto *target = target_.Get();
        commands_->OMSetRenderTargets(1, &target, nullptr);
        commands_->ClearRenderTargetView(target, clear);
        uiRenderer_->Render(data);
        Check(swap_->Present(1, 0), "Present DX11");
    }

  private:
    void CreateTarget()
    {
        ComPtr<ID3D11Texture2D> buffer;
        Check(swap_->GetBuffer(0, IID_PPV_ARGS(&buffer)), "Get DX11 buffer");
        Check(device_->CreateRenderTargetView(buffer.Get(), nullptr, &target_), "Create DX11 target");
    }
    std::unique_ptr<renderers::Dx11> uiRenderer_;
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> commands_;
    ComPtr<IDXGISwapChain> swap_;
    ComPtr<ID3D11RenderTargetView> target_;
};
} // namespace
std::unique_ptr<Renderer> CreateRenderer()
{
    return std::make_unique<Dx11>();
}
} // namespace meldra::demo
