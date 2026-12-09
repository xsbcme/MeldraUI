#include "Renderer.h"
#include <VulkanDispatch.h>
#include <imgui_impl_vulkan.h>
#include <limits>
#include <meldra/renderers/Vulkan.h>
#include <vector>
#include <volk.h>
namespace meldra::demo
{
namespace
{
void CheckVk(VkResult result)
{
    if (result < 0)
        throw std::runtime_error("Vulkan error " + std::to_string(result));
}
class Vulkan final : public Renderer
{
  public:
    ~Vulkan() override
    {
        MeldraVulkanDispatchScope dispatch(helperDispatch_.get());
        if (device_)
        {
            vkDeviceWaitIdle(device_);
            uiRenderer_.reset();
            if (helperLoaded_)
                ImGui_ImplVulkanH_DestroyWindow(instance_, device_, &window_, nullptr);
            else if (window_.Surface)
                vkDestroySurfaceKHR(instance_, window_.Surface, nullptr);
            vkDestroyDevice(device_, nullptr);
        }
        else if (window_.Surface)
            vkDestroySurfaceKHR(instance_, window_.Surface, nullptr);
        if (instance_)
            vkDestroyInstance(instance_, nullptr);
    }
    void Initialize(HWND handle, bool software) override
    {
        MeldraVulkanDispatchScope dispatch(helperDispatch_.get());
        if (software)
            throw std::runtime_error("Vulkan does not use DX WARP");
        CheckVk(volkInitialize());
        const char *extensions[]{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "MeldraUI VioletUI";
        app.apiVersion = VK_API_VERSION_1_1;
        VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        instanceInfo.pApplicationInfo = &app;
        instanceInfo.enabledExtensionCount = 2;
        instanceInfo.ppEnabledExtensionNames = extensions;
        CheckVk(vkCreateInstance(&instanceInfo, nullptr, &instance_));
        volkLoadInstance(instance_);
        VkWin32SurfaceCreateInfoKHR surfaceInfo{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
        surfaceInfo.hinstance = GetModuleHandleW(nullptr);
        surfaceInfo.hwnd = handle;
        CheckVk(vkCreateWin32SurfaceKHR(instance_, &surfaceInfo, nullptr, &window_.Surface));
        uint32_t count = 0;
        CheckVk(vkEnumeratePhysicalDevices(instance_, &count, nullptr));
        std::vector<VkPhysicalDevice> devices(count);
        CheckVk(vkEnumeratePhysicalDevices(instance_, &count, devices.data()));
        for (auto candidate : devices)
        {
            uint32_t familyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, nullptr);
            std::vector<VkQueueFamilyProperties> families(familyCount);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, families.data());
            for (uint32_t family = 0; family < familyCount; ++family)
            {
                VkBool32 present = VK_FALSE;
                CheckVk(vkGetPhysicalDeviceSurfaceSupportKHR(candidate, family, window_.Surface, &present));
                if ((families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present)
                {
                    physical_ = candidate;
                    family_ = family;
                    break;
                }
            }
            if (physical_)
                break;
        }
        if (!physical_)
            throw std::runtime_error("No Vulkan graphics/presentation queue available");
        float priority = 1;
        VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queueInfo.queueFamilyIndex = family_;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;
        const char *deviceExtensions[]{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkDeviceCreateInfo deviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.enabledExtensionCount = 1;
        deviceInfo.ppEnabledExtensionNames = deviceExtensions;
        CheckVk(vkCreateDevice(physical_, &deviceInfo, nullptr, &device_));
        volkLoadDevice(device_);
        vkGetDeviceQueue(device_, family_, 0, &queue_);
        if (!ImGui_ImplVulkan_LoadFunctions(
                app.apiVersion,
                [](const char *name, void *user) {
                    auto &self = *static_cast<Vulkan *>(user);
                    auto function = vkGetDeviceProcAddr(self.device_, name);
                    return function ? function : vkGetInstanceProcAddr(self.instance_, name);
                },
                this))
            throw std::runtime_error("Cannot load Vulkan demo helper functions");
        helperLoaded_ = true;
        const VkFormat formats[]{VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_UNORM};
        window_.SurfaceFormat = ImGui_ImplVulkanH_SelectSurfaceFormat(physical_, window_.Surface, formats, 2,
                                                                      VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
        const VkPresentModeKHR modes[]{VK_PRESENT_MODE_FIFO_KHR};
        window_.PresentMode = ImGui_ImplVulkanH_SelectPresentMode(physical_, window_.Surface, modes, 1);
        RECT client{};
        GetClientRect(handle, &client);
        width_ = static_cast<unsigned>(client.right);
        height_ = static_cast<unsigned>(client.bottom);
        Recreate();
    }
    void Resize(unsigned width, unsigned height) override
    {
        width_ = width;
        height_ = height;
        rebuild_ = true;
    }
    bool NewFrame() override
    {
        if (rebuild_)
            Recreate();
        return true;
    }
    void Render(const graphics::RenderFrame &data) override
    {
        auto &semaphores = window_.FrameSemaphores[window_.SemaphoreIndex];
        VkResult acquired =
            vkAcquireNextImageKHR(device_, window_.Swapchain, UINT64_MAX, semaphores.ImageAcquiredSemaphore,
                                  VK_NULL_HANDLE, &window_.FrameIndex);
        if (acquired == VK_ERROR_OUT_OF_DATE_KHR)
        {
            rebuild_ = true;
            return;
        }
        if (acquired == VK_SUBOPTIMAL_KHR)
            rebuild_ = true;
        else
            CheckVk(acquired);
        auto &frame = window_.Frames[window_.FrameIndex];
        CheckVk(vkWaitForFences(device_, 1, &frame.Fence, VK_TRUE, UINT64_MAX));
        CheckVk(vkResetFences(device_, 1, &frame.Fence));
        CheckVk(vkResetCommandPool(device_, frame.CommandPool, 0));
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        CheckVk(vkBeginCommandBuffer(frame.CommandBuffer, &begin));
        VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        pass.renderPass = window_.RenderPass;
        pass.framebuffer = frame.Framebuffer;
        pass.renderArea.extent = {static_cast<uint32_t>(window_.Width),
                                  static_cast<uint32_t>(window_.Height)};
        pass.clearValueCount = 1;
        pass.pClearValues = &window_.ClearValue;
        vkCmdBeginRenderPass(frame.CommandBuffer, &pass, VK_SUBPASS_CONTENTS_INLINE);
        uiRenderer_->Render(data, frame.CommandBuffer);
        vkCmdEndRenderPass(frame.CommandBuffer);
        CheckVk(vkEndCommandBuffer(frame.CommandBuffer));
        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &semaphores.ImageAcquiredSemaphore;
        submit.pWaitDstStageMask = &waitStage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &frame.CommandBuffer;
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &semaphores.RenderCompleteSemaphore;
        CheckVk(vkQueueSubmit(queue_, 1, &submit, frame.Fence));
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &semaphores.RenderCompleteSemaphore;
        present.swapchainCount = 1;
        present.pSwapchains = &window_.Swapchain;
        present.pImageIndices = &window_.FrameIndex;
        VkResult result = vkQueuePresentKHR(queue_, &present);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
            rebuild_ = true;
        else
            CheckVk(result);
        // Comparison demo favors simple lifetime guarantees over throughput.
        CheckVk(vkQueueWaitIdle(queue_));
        window_.SemaphoreIndex = (window_.SemaphoreIndex + 1) % window_.SemaphoreCount;
    }

  private:
    void Recreate()
    {
        MeldraVulkanDispatchScope dispatch(helperDispatch_.get());
        CheckVk(vkDeviceWaitIdle(device_));
        ImGui_ImplVulkanH_CreateOrResizeWindow(instance_, physical_, device_, &window_, family_, nullptr,
                                               static_cast<int>(width_), static_cast<int>(height_), 2, 0);
        window_.FrameIndex = window_.SemaphoreIndex = 0;
        window_.ClearValue.color = {{0.025f, 0.025f, 0.035f, 1}};
        if (initialized_)
        {
            // Fixed format/sample count keeps recreated render passes compatible with the adapter.
            uiRenderer_->SetMinimumImageCount(2);
            rebuild_ = false;
            return;
        }
        renderers::VulkanOptions info;
        info.instance = instance_;
        info.physicalDevice = physical_;
        info.device = device_;
        info.queueFamily = family_;
        info.queue = queue_;
        info.minimumImageCount = 2;
        info.imageCount = window_.ImageCount;
        info.renderPass = window_.RenderPass;
        info.checkResult = CheckVk;
        uiRenderer_ = std::make_unique<renderers::Vulkan>(info);
        initialized_ = true;
        rebuild_ = false;
    }
    std::unique_ptr<renderers::Vulkan> uiRenderer_;
    std::unique_ptr<MeldraVulkanDispatch, decltype(&Meldra_Vulkan_DestroyDispatch)> helperDispatch_{
        Meldra_Vulkan_CreateDispatch(), Meldra_Vulkan_DestroyDispatch};
    VkInstance instance_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;
    uint32_t family_ = 0;
    ImGui_ImplVulkanH_Window window_;
    unsigned width_ = 0, height_ = 0;
    bool initialized_ = false, rebuild_ = false, helperLoaded_ = false;
};
} // namespace
std::unique_ptr<Renderer> CreateRenderer()
{
    return std::make_unique<Vulkan>();
}
} // namespace meldra::demo
