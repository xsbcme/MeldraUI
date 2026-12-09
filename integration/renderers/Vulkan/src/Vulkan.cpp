#include <NativeFrame.h>
#include <SpirvContract.h>
#include <VulkanDispatch.h>
#include <Windows.h>
#include <imgui_impl_vulkan.h>
#include <meldra/renderers/Vulkan.h>
#include <string>
#include <vector>
namespace meldra::renderers
{
namespace
{
struct ResultPolicy
{
    void (*callback)(VkResult) = nullptr;
    bool canThrow = true;
};
thread_local ResultPolicy currentResults;
struct ResultScope
{
    ResultPolicy previous = currentResults;
    ResultScope(void (*callback)(VkResult), bool canThrow)
    {
        currentResults = {callback, canThrow};
    }
    ~ResultScope()
    {
        currentResults = previous;
    }
};
void CheckResult(VkResult result)
{
    if (currentResults.callback)
    {
        if (currentResults.canThrow)
            currentResults.callback(result);
        else
        {
            try
            {
                currentResults.callback(result);
            }
            catch (...)
            {
            }
        }
    }
    if (result < VK_SUCCESS && currentResults.canThrow)
        throw std::runtime_error("Vulkan operation failed, VkResult " + std::to_string(result));
}
} // namespace
struct Vulkan::Impl
{
    integration::detail::NativeFrame frame;
    std::unique_ptr<MeldraVulkanDispatch, decltype(&Meldra_Vulkan_DestroyDispatch)> dispatch{
        Meldra_Vulkan_CreateDispatch(), Meldra_Vulkan_DestroyDispatch};
    HMODULE module = nullptr;
    void (*checkResult)(VkResult) = nullptr;
    std::vector<std::uint32_t> vertexShader;
    std::vector<std::uint32_t> fragmentShader;
    struct Scope
    {
        integration::detail::NativeScope native;
        MeldraVulkanDispatchScope functions;
        ResultScope results;
        Scope(Impl &impl, bool canThrow = true)
            : native(impl.frame.Context()), functions(impl.dispatch.get()),
              results(impl.checkResult, canThrow)
        {
        }
    };
    ~Impl()
    {
        Scope scope(*this, false);
        // Init may fail after installing backend state. Release that partial state as well.
        if (ImGui::GetIO().BackendRendererUserData)
        {
            frame.Reset(ImGui_ImplVulkan_UpdateTexture);
            ImGui_ImplVulkan_Shutdown();
        }
        if (module)
            FreeLibrary(module);
    }
};
Vulkan::Vulkan(const VulkanOptions &o) : impl_(std::make_unique<Impl>())
{
    if (o.shaderContractVersion != VulkanOptions::ShaderContractVersion)
        throw std::invalid_argument("Unsupported Vulkan UI shader contract version");
    if (VK_API_VERSION_VARIANT(o.apiVersion) != 0 || VK_API_VERSION_MAJOR(o.apiVersion) != 1)
        throw std::invalid_argument("Vulkan UI requires core Vulkan 1.0 or later");
    if (!o.instance || !o.physicalDevice || !o.device || !o.queue || !o.renderPass ||
        o.minimumImageCount < 2 || o.imageCount < o.minimumImageCount ||
        (!o.descriptorPool && o.descriptorPoolSize == 0) ||
        (o.vertexShader.empty() != o.fragmentShader.empty()) ||
        (!o.vertexShader.empty() &&
         (o.vertexShader.size() < 5 || o.fragmentShader.size() < 5 || o.vertexShader.front() != 0x07230203 ||
          o.fragmentShader.front() != 0x07230203)))
        throw std::invalid_argument("Invalid Vulkan renderer configuration");
    impl_->checkResult = o.checkResult;
    Impl::Scope scope(*impl_);
    auto loader = o.loadFunction;
    if (!loader)
    {
        impl_->module = LoadLibraryW(L"vulkan-1.dll");
        if (!impl_->module)
            throw std::runtime_error("Cannot load the system Vulkan loader");
        auto instanceProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            GetProcAddress(impl_->module, "vkGetInstanceProcAddr"));
        if (!instanceProc)
            throw std::runtime_error("Cannot resolve vkGetInstanceProcAddr");
        auto deviceProc =
            reinterpret_cast<PFN_vkGetDeviceProcAddr>(instanceProc(o.instance, "vkGetDeviceProcAddr"));
        loader = [instanceProc, deviceProc, instance = o.instance, device = o.device](const char *name) {
            auto function = deviceProc ? deviceProc(device, name) : nullptr;
            return function ? function : instanceProc(instance, name);
        };
    }
    const auto propertiesFunction =
        reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(loader("vkGetPhysicalDeviceProperties"));
    if (!propertiesFunction)
        throw std::runtime_error("Vulkan function loader did not provide vkGetPhysicalDeviceProperties");
    VkPhysicalDeviceProperties properties{};
    propertiesFunction(o.physicalDevice, &properties);
    // apiVersion is the host-enabled instance/device baseline, not the installed SDK version.
    const auto requested = o.apiVersion & ~0xfffu;
    if (requested > (properties.apiVersion & ~0xfffu))
        throw std::invalid_argument("Vulkan selected API version exceeds the physical device version");
    if (properties.limits.maxPushConstantsSize < 16 || properties.limits.maxVertexInputAttributes < 3 ||
        !properties.limits.maxPerStageDescriptorSamplers ||
        !properties.limits.maxPerStageDescriptorSampledImages || !o.samples ||
        (o.samples & (o.samples - 1)) || !(properties.limits.framebufferColorSampleCounts & o.samples))
        throw std::invalid_argument("Vulkan device limits do not support the UI pipeline configuration");
    if (!o.vertexShader.empty())
    {
        detail::ValidateSpirvContract(o.vertexShader, o.apiVersion, true);
        detail::ValidateSpirvContract(o.fragmentShader, o.apiVersion, false);
    }
    if (!ImGui_ImplVulkan_LoadFunctions(
            o.apiVersion,
            [](const char *name, void *user) { return (*static_cast<decltype(loader) *>(user))(name); },
            &loader))
        throw std::runtime_error("Vulkan function loader did not provide a required entry point");
    ImGui_ImplVulkan_InitInfo info{};
    impl_->vertexShader.assign(o.vertexShader.begin(), o.vertexShader.end());
    impl_->fragmentShader.assign(o.fragmentShader.begin(), o.fragmentShader.end());
    info.ApiVersion = o.apiVersion;
    info.Instance = o.instance;
    info.PhysicalDevice = o.physicalDevice;
    info.Device = o.device;
    info.Queue = o.queue;
    info.QueueFamily = o.queueFamily;
    info.MinImageCount = o.minimumImageCount;
    info.ImageCount = o.imageCount;
    info.DescriptorPool = o.descriptorPool;
    info.DescriptorPoolSize = o.descriptorPool ? 0 : o.descriptorPoolSize;
    info.PipelineCache = o.pipelineCache;
    if (!impl_->vertexShader.empty())
    {
        info.CustomShaderVertCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        info.CustomShaderVertCreateInfo.codeSize = impl_->vertexShader.size() * sizeof(std::uint32_t);
        info.CustomShaderVertCreateInfo.pCode = impl_->vertexShader.data();
        info.CustomShaderFragCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        info.CustomShaderFragCreateInfo.codeSize = impl_->fragmentShader.size() * sizeof(std::uint32_t);
        info.CustomShaderFragCreateInfo.pCode = impl_->fragmentShader.data();
    }
    info.PipelineInfoMain.RenderPass = o.renderPass;
    info.PipelineInfoMain.MSAASamples = o.samples;
    info.CheckVkResultFn = CheckResult;
    if (!ImGui_ImplVulkan_Init(&info))
        throw std::runtime_error("Cannot initialize Vulkan renderer");
}
Vulkan::~Vulkan() = default;
void Vulkan::Render(const graphics::RenderFrame &frame, VkCommandBuffer commands)
{
    if (!commands)
        throw std::invalid_argument("Vulkan command buffer is null");
    Impl::Scope scope(*impl_);
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplVulkan_RenderDrawData(impl_->frame.Prepare(frame, ImGui_ImplVulkan_UpdateTexture), commands);
}
void Vulkan::SetMinimumImageCount(unsigned count)
{
    if (count < 2)
        throw std::invalid_argument("Vulkan minimum image count must be at least two");
    Impl::Scope scope(*impl_);
    ImGui_ImplVulkan_SetMinImageCount(count);
}
void Vulkan::ResetResources()
{
    Impl::Scope scope(*impl_);
    impl_->frame.Reset(ImGui_ImplVulkan_UpdateTexture);
}
} // namespace meldra::renderers
