#pragma once
#include <meldra/graphics/RenderFrame.h>
#include <meldra/renderers/Dx11Options.h>
#include <memory>
namespace meldra::renderers
{
class Dx11
{
  public:
    static constexpr D3D_FEATURE_LEVEL MinimumFeatureLevel = D3D_FEATURE_LEVEL_10_0;
    explicit Dx11(ID3D11Device *device, ID3D11DeviceContext *commands);
    explicit Dx11(Dx11Options options);
    static Dx11Shaders BuiltinShaders();
    // GPU must have completed all UI submissions before recreation.
    void Recreate();
    ~Dx11();
    Dx11(const Dx11 &) = delete;
    Dx11 &operator=(const Dx11 &) = delete;
    void Render(const graphics::RenderFrame &frame);
    // Call only after this device has completed all UI submissions.
    void ResetResources();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::renderers
