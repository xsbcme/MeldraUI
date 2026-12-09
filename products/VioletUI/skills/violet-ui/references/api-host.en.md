# VioletUI 0.12.0 · Optional host integration

[中文](api-host.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Snapshot of optional manifest adapters, not mandatory product dependencies. Check targets and headers in the actual package first.

## meldra/execution/Executor.h

```cpp
#pragma once
#include <cstddef>
#include <exception>
#include <functional>
#include <memory>
namespace meldra::execution
{
// Accepted tasks execute exactly once, serially and in posting order. TryPost never runs the task inline.
// Rejection or an exception means the task was not accepted. The owner must keep the executor running.
class Executor
{
  public:
    using Task = std::function<void()>;
    // A retained cleanup runs on the owner after accepted work. Return true when released.
    // shutdown=true must release even a live session, before the executor thread exits.
    using Cleanup = std::function<bool(bool shutdown)>;
    Executor();
    virtual ~Executor();
    Executor(const Executor &) = delete;
    Executor &operator=(const Executor &) = delete;
    virtual bool IsCurrentThread() const noexcept = 0;
    virtual bool TryPost(Task task) = 0;
    virtual void ReportFailure(std::exception_ptr failure) noexcept = 0;
    void RegisterCleanup(Cleanup cleanup);
    // Custom executors must call this at idle boundaries and with true before stopping.
    // Requires the owner thread, no active transaction/frame, and no accepted tasks left.
    std::size_t DrainCleanups(bool shutdown = false);
    std::size_t PendingCleanups() const;

  protected:
    // A worker may retain this drainer until its thread exits, beyond the executor wrapper's lifetime.
    std::function<std::size_t(bool)> CleanupDrainer() const;

  private:
    struct CleanupState;
    std::shared_ptr<CleanupState> cleanups_;
};
} // namespace meldra::execution
```

## meldra/execution/HostQueue.h

```cpp
#pragma once
#include <meldra/execution/Executor.h>
#include <cstddef>
#include <memory>
namespace meldra::execution
{
// Construct, pump and destroy on the host UI thread. Close rejects new work and retains accepted
// work. The next idle pump closes all sessions; destruction closes and drains automatically.
class HostQueue final : public Executor
{
  public:
    using ErrorHandler = std::function<void(std::exception_ptr)>;
    explicit HostQueue(ErrorHandler errors = {});
    ~HostQueue() override;
    bool IsCurrentThread() const noexcept override;
    bool TryPost(Task task) override;
    void ReportFailure(std::exception_ptr failure) noexcept override;
    std::size_t Pump(std::size_t maximum);
    std::size_t Drain();
    void Close();
  private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
} // namespace meldra::execution
```

## meldra/execution/SerialWorker.h

```cpp
#pragma once
#include <meldra/execution/Executor.h>
#include <memory>
namespace meldra::execution
{
// Owns a worker. Shutdown rejects new tasks, drains accepted tasks and joins off-worker.
class SerialWorker final : public Executor
{
  public:
    using ErrorHandler = std::function<void(std::exception_ptr)>;
    explicit SerialWorker(ErrorHandler errors = {});
    ~SerialWorker() override;
    bool IsCurrentThread() const noexcept override;
    bool TryPost(Task task) override;
    void ReportFailure(std::exception_ptr failure) noexcept override;
    void Shutdown();
  private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
```

## meldra/execution/UiSession.h

```cpp
#pragma once
#include <meldra/execution/Executor.h>
#include <meldra/runtime/Runtime.h>
#include <future>
#include <memory>
namespace meldra::execution
{
// Create on the executor thread. Every transaction and Close completes on that thread.
// Keep the executor alive and pumping until Close completes successfully. Abandoned sessions are
// retained by the executor and cleaned at its next idle drain, including after a rejected close.
class UiSession
{
  public:
    using Transaction = std::function<void(Runtime &)>;
    explicit UiSession(std::shared_ptr<Executor> executor);
    ~UiSession();
    UiSession(const UiSession &) = delete;
    UiSession &operator=(const UiSession &) = delete;
    std::future<void> Submit(Transaction transaction);
    std::future<void> Close();
  private:
    struct State;
    std::shared_ptr<Executor> executor_;
    std::shared_ptr<State> state_;
};
} // namespace meldra::execution
```

## meldra/platforms/Win32.h

```cpp
#pragma once
#include <Windows.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace meldra::platforms
{
class Win32
{
  public:
    Win32(Runtime &runtime, HWND window);
    ~Win32();
    Win32(const Win32 &) = delete;
    Win32 &operator=(const Win32 &) = delete;
    static void EnableDpiAwareness();
    // Forward messages before applying application input policy. true handles only platform service messages.
    // UI input capture requests are frame snapshots; they do not replace forwarding release/focus events.
    bool ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam);
    FrameInfo Frame();
    void Apply(const input::HostEffects &effects);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::platforms
```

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

## meldra/renderers/Dx9.h

```cpp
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
```

## meldra/renderers/Vulkan.h

```cpp
#pragma once
#include <cstdint>
#include <functional>
#include <meldra/graphics/RenderFrame.h>
#include <memory>
#include <span>
#include <vulkan/vulkan.h>
namespace meldra::renderers
{
struct VulkanOptions
{
    static constexpr std::uint32_t ShaderContractVersion = 1;
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    unsigned queueFamily = 0;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    unsigned minimumImageCount = 2, imageCount = 2, descriptorPoolSize = 64;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    void (*checkResult)(VkResult) = nullptr;
    // When set, the host retains the pool with FREE_DESCRIPTOR_SET support until destruction.
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkPipelineCache pipelineCache = VK_NULL_HANDLE;
    std::uint32_t apiVersion = VK_API_VERSION_1_1;
    // Both empty select the default shaders. Supplied SPIR-V is copied by the renderer.
    std::span<const std::uint32_t> vertexShader;
    std::span<const std::uint32_t> fragmentShader;
    // Empty selects the system loader. The callback is used only during construction;
    // returned entry points and their modules/devices must remain valid through destruction.
    // Every renderer owns its function table; one instance cannot replace another's functions.
    std::function<PFN_vkVoidFunction(const char *name)> loadFunction;
    // Contract 1 fixes locations, descriptor set/binding and the 16-byte vertex push constants.
    std::uint32_t shaderContractVersion = ShaderContractVersion;
};
class Vulkan
{
  public:
    static constexpr std::uint32_t MinimumApiVersion = VK_API_VERSION_1_0;
    explicit Vulkan(const VulkanOptions &options);
    ~Vulkan();
    Vulkan(const Vulkan &) = delete;
    Vulkan &operator=(const Vulkan &) = delete;
    // Caller owns the active compatible render pass, command buffer and synchronization.
    void Render(const graphics::RenderFrame &frame, VkCommandBuffer commands);
    void SetMinimumImageCount(unsigned count);
    void ResetResources(); // GPU must be idle.
  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::renderers
```
