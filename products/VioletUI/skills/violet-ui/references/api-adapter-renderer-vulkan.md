# VioletUI 0.14.0 · Vulkan 提交器

**中文** | [English](api-adapter-renderer-vulkan.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- 借用客户实例、设备、队列、render pass 与命令缓冲；不作为 Windows 静态 SDK 的一部分。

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
