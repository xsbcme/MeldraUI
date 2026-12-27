#include "CompositionSurface.h"
#include "Win32Support.h"

namespace meldra::hosting::detail
{
void CompositionSurface::Create(HWND window, IDXGIFactory2 *factory, IUnknown *deviceOrQueue,
                                IDCompositionDevice *composition, unsigned width, unsigned height,
                                bool topMost)
{
    DXGI_SWAP_CHAIN_DESC1 description{};
    description.Width = width;
    description.Height = height;
    description.Format = Format;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = BufferCount;
    description.Scaling = DXGI_SCALING_STRETCH;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    Check(factory->CreateSwapChainForComposition(deviceOrQueue, &description, nullptr, &swapChain_),
          "CreateSwapChainForComposition");
    composition_ = composition;
    Check(composition_->CreateTargetForHwnd(window, topMost ? TRUE : FALSE, &target_),
          "IDCompositionDevice::CreateTargetForHwnd");
    Check(composition_->CreateVisual(&visual_), "IDCompositionDevice::CreateVisual");
    Check(visual_->SetContent(swapChain_.Get()), "IDCompositionVisual::SetContent");
    Check(target_->SetRoot(visual_.Get()), "IDCompositionTarget::SetRoot");
    Check(composition_->Commit(), "IDCompositionDevice::Commit");
}
void CompositionSurface::Resize(unsigned width, unsigned height)
{
    Check(swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0),
          "IDXGISwapChain::ResizeBuffers");
}
void CompositionSurface::Present()
{
    Check(swapChain_->Present(1, 0), "IDXGISwapChain::Present");
}
} // namespace meldra::hosting::detail
