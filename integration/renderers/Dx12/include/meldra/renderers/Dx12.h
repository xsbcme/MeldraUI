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
