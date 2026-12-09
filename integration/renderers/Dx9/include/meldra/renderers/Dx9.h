#pragma once
#include <d3d9.h>
#include <meldra/graphics/RenderFrame.h>
#include <memory>
namespace meldra::renderers
{
class Dx9
{
  public:
    explicit Dx9(IDirect3DDevice9 *device);
    ~Dx9();
    Dx9(const Dx9 &) = delete;
    Dx9 &operator=(const Dx9 &) = delete;
    void Render(const graphics::RenderFrame &frame);
    // Call only after this device has completed all UI submissions.
    void ResetResources();
    void Invalidate();
    void Recreate();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::renderers
