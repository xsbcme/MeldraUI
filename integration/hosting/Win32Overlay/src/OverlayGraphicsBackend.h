#pragma once
#include <Windows.h>
#include <memory>
#include <meldra/graphics/RenderFrame.h>
namespace meldra::hosting::detail
{
class OverlayGraphicsBackend
{
  public:
    virtual ~OverlayGraphicsBackend() = default;
    OverlayGraphicsBackend(const OverlayGraphicsBackend &) = delete;
    OverlayGraphicsBackend &operator=(const OverlayGraphicsBackend &) = delete;
    virtual void Resize(unsigned width, unsigned height) = 0;
    virtual void Render(const graphics::RenderFrame &frame) = 0;

  protected:
    OverlayGraphicsBackend() = default;
};
std::unique_ptr<OverlayGraphicsBackend> CreateOverlayGraphicsBackend(HWND window, unsigned width, unsigned height,
                                                                       bool topMost);
} // namespace meldra::hosting::detail
