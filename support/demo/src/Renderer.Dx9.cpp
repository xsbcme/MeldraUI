#include "Renderer.h"
#include <d3d9.h>
#include <meldra/renderers/Dx9.h>
#include <wrl/client.h>
namespace meldra::demo
{
using Microsoft::WRL::ComPtr;
namespace
{
class Dx9 final : public Renderer
{
  public:
    ~Dx9() override
    {
        uiRenderer_.reset();
    }
    void Initialize(HWND window, bool software) override
    {
        if (software)
            throw std::runtime_error("DX9 has no WARP mode");
        api_.Attach(Direct3DCreate9(D3D_SDK_VERSION));
        if (!api_)
            throw std::runtime_error("Direct3D9 unavailable");
        params_.Windowed = TRUE;
        params_.SwapEffect = D3DSWAPEFFECT_DISCARD;
        params_.BackBufferFormat = D3DFMT_UNKNOWN;
        params_.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        HRESULT result = api_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                                            D3DCREATE_HARDWARE_VERTEXPROCESSING, &params_, &device_);
        if (FAILED(result))
            result = api_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                                        D3DCREATE_SOFTWARE_VERTEXPROCESSING, &params_, &device_);
        Check(result, "Create DX9 device");
        uiRenderer_ = std::make_unique<renderers::Dx9>(device_.Get());
    }
    void Resize(unsigned width, unsigned height) override
    {
        params_.BackBufferWidth = width;
        params_.BackBufferHeight = height;
        reset_ = true;
    }
    bool NewFrame() override
    {
        HRESULT cooperative = device_->TestCooperativeLevel();
        if (cooperative == D3DERR_DEVICELOST)
            return false;
        if (cooperative == D3DERR_DEVICENOTRESET || reset_)
        {
            uiRenderer_->Invalidate();
            HRESULT result = device_->Reset(&params_);
            if (result == D3DERR_DEVICELOST)
                return false;
            Check(result, "Reset DX9 device");
            uiRenderer_->Recreate();
            reset_ = false;
        }
        else
            Check(cooperative, "Check DX9 device");
        return true;
    }
    void Render(const graphics::RenderFrame &data) override
    {
        device_->SetRenderState(D3DRS_ZENABLE, FALSE);
        device_->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        device_->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        Check(device_->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_RGBA(6, 6, 9, 255), 1, 0), "Clear DX9");
        Check(device_->BeginScene(), "Begin DX9 scene");
        uiRenderer_->Render(data);
        device_->EndScene();
        HRESULT result = device_->Present(nullptr, nullptr, nullptr, nullptr);
        if (result == D3DERR_DEVICELOST)
            reset_ = true;
        else
            Check(result, "Present DX9");
    }

  private:
    ComPtr<IDirect3D9> api_;
    ComPtr<IDirect3DDevice9> device_;
    D3DPRESENT_PARAMETERS params_{};
    std::unique_ptr<renderers::Dx9> uiRenderer_;
    bool reset_ = false;
};
} // namespace
std::unique_ptr<Renderer> CreateRenderer()
{
    return std::make_unique<Dx9>();
}
} // namespace meldra::demo
