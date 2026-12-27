#pragma once
#include <Windows.h>
#include <dcomp.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

namespace meldra::hosting::detail
{
// Composition policy shared by both graphics backends. Device/queue and GPU synchronization stay there.
class CompositionSurface
{
  public:
    static constexpr DXGI_FORMAT Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    static constexpr UINT BufferCount = 2;
    void Create(HWND window, IDXGIFactory2 *factory, IUnknown *deviceOrQueue,
                IDCompositionDevice *composition, unsigned width, unsigned height, bool topMost);
    IDXGISwapChain1 *SwapChain() const noexcept
    {
        return swapChain_.Get();
    }
    void Resize(unsigned width, unsigned height);
    void Present();

  private:
    Microsoft::WRL::ComPtr<IDCompositionDevice> composition_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain_;
    Microsoft::WRL::ComPtr<IDCompositionTarget> target_;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual_;
};
} // namespace meldra::hosting::detail
