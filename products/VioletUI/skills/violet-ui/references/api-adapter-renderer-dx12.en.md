# VioletUI 0.14.0 · DX12 renderer

[中文](api-adapter-renderer-dx12.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Borrows the customer device, queue, descriptor allocation and command list; templates provide source integration only.

## meldra/renderers/Dx12.h

```cpp
#pragma once
#include <d3d12.h>
#include <functional>
#include <meldra/graphics/RenderFrame.h>
#include <meldra/renderers/Dx12Shaders.h>
#include <memory>
namespace meldra::renderers
{
struct Dx12Options
{
    ID3D12Device *device = nullptr;
    ID3D12CommandQueue *queue = nullptr;
    ID3D12DescriptorHeap *srvHeap = nullptr;
    int framesInFlight = 2;
    DXGI_FORMAT targetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    std::function<void(D3D12_CPU_DESCRIPTOR_HANDLE &, D3D12_GPU_DESCRIPTOR_HANDLE &)> allocate;
    std::function<void(D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE)> release;
    Dx12Shaders shaders;
};
class Dx12
{
  public:
    static constexpr D3D_FEATURE_LEVEL MinimumFeatureLevel = D3D_FEATURE_LEVEL_11_0;
    explicit Dx12(Dx12Options options);
    static Dx12Shaders BuiltinShaders();
    // GPU must be idle before recreation.
    void Recreate();
    ~Dx12();
    Dx12(const Dx12 &) = delete;
    Dx12 &operator=(const Dx12 &) = delete;
    // Caller owns render target, barriers, descriptor heap binding, submission, fences and Present.
    void Render(const graphics::RenderFrame &frame, ID3D12GraphicsCommandList *commands);
    void ResetResources(); // GPU must be idle.
  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::renderers
```

## meldra/renderers/Dx12Shaders.h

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
struct Dx12Shaders
{
    static constexpr std::uint32_t ContractVersion = 1;
    static constexpr std::string_view VertexProfile = "vs_5_0", PixelProfile = "ps_5_0";
    // Contract 1 accepts these exact baseline profiles with ISGN/OSGN/RDEF metadata retained.
    // Different layouts, bindings, optional capabilities or stripped reflection are rejected.
    std::uint32_t contractVersion = ContractVersion;
    std::span<const std::byte> vertex;
    std::span<const std::byte> pixel;
};
} // namespace meldra::renderers
```
