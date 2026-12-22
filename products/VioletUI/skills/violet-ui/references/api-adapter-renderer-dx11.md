# VioletUI 0.14.0 · DX11 提交器

**中文** | [English](api-adapter-renderer-dx11.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- 借用客户设备与立即上下文；当前 Windows 静态 SDK 只带这一图形提交器。

## meldra/renderers/Dx11.h

```cpp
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
```

## meldra/renderers/Dx11Options.h

```cpp
#pragma once
#include <d3d11.h>
#include <meldra/renderers/Dx11Shaders.h>
namespace meldra::renderers {
struct Dx11Options {
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *commands = nullptr;
    Dx11Shaders shaders;
};
}
```

## meldra/renderers/Dx11Shaders.h

```cpp
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
namespace meldra::renderers
{
// Version 1 uses the standard UI vertex layout, projection buffer b0 and texture t0/sampler s0.
// Both empty spans select the built-in program. The renderer copies provided bytecode.
struct Dx11Shaders
{
    static constexpr std::uint32_t ContractVersion = 1;
    static constexpr std::string_view VertexProfile = "vs_4_0", PixelProfile = "ps_4_0";
    // Contract 1 accepts these exact baseline profiles with ISGN/OSGN/RDEF metadata retained.
    // Different layouts, bindings, optional capabilities or stripped reflection are rejected.
    std::uint32_t contractVersion = ContractVersion;
    std::span<const std::byte> vertex;
    std::span<const std::byte> pixel;
};
} // namespace meldra::renderers
```
