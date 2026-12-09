#include <array>
#include <cstring>
#include <iostream>
#include <meldra/renderers/Vulkan.h>
#include <stdexcept>
#include <vector>
#include <volk.h>

namespace
{
int waitsA = 0, waitsB = 0, borrowedDestroyed = 0, ownedDestroyed = 0;
VkDescriptorPool borrowedPool = VK_NULL_HANDLE;
std::vector<std::vector<std::uint32_t>> capturedShaders;
int allocations = 0, propertiesMode = 0;
VKAPI_ATTR VkResult VKAPI_CALL CountSampler(VkDevice device, const VkSamplerCreateInfo *info,
                                            const VkAllocationCallbacks *allocator, VkSampler *sampler)
{
    ++allocations;
    return vkCreateSampler(device, info, allocator, sampler);
}
VKAPI_ATTR void VKAPI_CALL LimitedProperties(VkPhysicalDevice physical,
                                             VkPhysicalDeviceProperties *properties)
{
    vkGetPhysicalDeviceProperties(physical, properties);
    if (propertiesMode == 1)
        properties->apiVersion = VK_API_VERSION_1_0;
    if (propertiesMode == 2)
        properties->limits.maxPushConstantsSize = 8;
}
VKAPI_ATTR VkResult VKAPI_CALL CaptureShader(VkDevice device, const VkShaderModuleCreateInfo *info,
                                             const VkAllocationCallbacks *allocator, VkShaderModule *shader)
{
    ++allocations;
    capturedShaders.emplace_back(info->pCode, info->pCode + info->codeSize / sizeof(std::uint32_t));
    return vkCreateShaderModule(device, info, allocator, shader);
}
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
void Check(VkResult result)
{
    Require(result == VK_SUCCESS, "Vulkan fixture operation failed");
}
void ChangeInstruction(std::vector<std::uint32_t> &code, unsigned opcode, unsigned operand, unsigned value,
                       unsigned discriminator = ~0u)
{
    for (std::size_t offset = 5; offset < code.size(); offset += code[offset] >> 16)
    {
        if ((code[offset] & 0xffff) == opcode &&
            (discriminator == ~0u || code[offset + operand - 1] == discriminator))
        {
            code.at(offset + operand) = value;
            return;
        }
    }
    throw std::runtime_error("SPIR-V mutation fixture instruction is missing");
}
VKAPI_ATTR VkResult VKAPI_CALL WaitA(VkDevice device)
{
    ++waitsA;
    return vkDeviceWaitIdle(device);
}
VKAPI_ATTR VkResult VKAPI_CALL WaitB(VkDevice device)
{
    ++waitsB;
    return vkDeviceWaitIdle(device);
}
VKAPI_ATTR void VKAPI_CALL DestroyPool(VkDevice device, VkDescriptorPool pool,
                                       const VkAllocationCallbacks *allocator)
{
    if (pool == borrowedPool)
        ++borrowedDestroyed;
    else
        ++ownedDestroyed;
    vkDestroyDescriptorPool(device, pool, allocator);
}
VKAPI_ATTR VkResult VKAPI_CALL FailSampler(VkDevice, const VkSamplerCreateInfo *,
                                           const VkAllocationCallbacks *, VkSampler *)
{
    return VK_ERROR_OUT_OF_HOST_MEMORY;
}
struct Fixture
{
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    std::uint32_t family = 0;
    Fixture()
    {
        Check(volkInitialize());
        VkApplicationInfo application{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        application.apiVersion = VK_API_VERSION_1_1;
        const char *extensions[]{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        info.pApplicationInfo = &application;
        info.enabledExtensionCount = 2;
        info.ppEnabledExtensionNames = extensions;
        Check(vkCreateInstance(&info, nullptr, &instance));
        volkLoadInstance(instance);
        std::uint32_t count = 0;
        Check(vkEnumeratePhysicalDevices(instance, &count, nullptr));
        Require(count != 0, "No Vulkan physical device");
        std::vector<VkPhysicalDevice> devices(count);
        Check(vkEnumeratePhysicalDevices(instance, &count, devices.data()));
        physical = devices.front();
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
        for (; family < count && !(families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT); ++family)
        {
        }
        Require(family < count, "No Vulkan graphics queue");
        float priority = 1;
        VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queueInfo.queueFamilyIndex = family;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;
        const char *deviceExtensions[]{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkDeviceCreateInfo deviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.enabledExtensionCount = 1;
        deviceInfo.ppEnabledExtensionNames = deviceExtensions;
        Check(vkCreateDevice(physical, &deviceInfo, nullptr, &device));
        volkLoadDevice(device);
        vkGetDeviceQueue(device, family, 0, &queue);
        VkAttachmentDescription attachment{};
        attachment.format = VK_FORMAT_R8G8B8A8_UNORM;
        attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        attachment.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &reference;
        VkRenderPassCreateInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        pass.attachmentCount = 1;
        pass.pAttachments = &attachment;
        pass.subpassCount = 1;
        pass.pSubpasses = &subpass;
        Check(vkCreateRenderPass(device, &pass, nullptr, &renderPass));
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 128};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = 128;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &size;
        Check(vkCreateDescriptorPool(device, &poolInfo, nullptr, &pool));
        borrowedPool = pool;
    }
    ~Fixture()
    {
        if (device)
        {
            vkDeviceWaitIdle(device);
            if (pool)
                vkDestroyDescriptorPool(device, pool, nullptr);
            if (renderPass)
                vkDestroyRenderPass(device, renderPass, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (instance)
            vkDestroyInstance(instance, nullptr);
    }
    PFN_vkVoidFunction Resolve(const char *name)
    {
        auto function = vkGetDeviceProcAddr(device, name);
        return function ? function : vkGetInstanceProcAddr(instance, name);
    }
    meldra::renderers::VulkanOptions Options()
    {
        meldra::renderers::VulkanOptions options;
        options.instance = instance;
        options.physicalDevice = physical;
        options.device = device;
        options.queue = queue;
        options.queueFamily = family;
        options.renderPass = renderPass;
        options.descriptorPool = pool;
        options.imageCount = 3;
        return options;
    }
};
void Tests()
{
    Fixture fixture;
    auto options = fixture.Options();
    {
        meldra::renderers::Vulkan renderer(options);
        renderer.ResetResources();
    }
    int lookupsA = 0, lookupsB = 0;
    auto source = [&](const char *name, bool a) {
        if (!std::strcmp(name, "vkDeviceWaitIdle"))
            return reinterpret_cast<PFN_vkVoidFunction>(a ? WaitA : WaitB);
        if (!std::strcmp(name, "vkDestroyDescriptorPool"))
            return reinterpret_cast<PFN_vkVoidFunction>(DestroyPool);
        return fixture.Resolve(name);
    };
    options.loadFunction = [&](const char *name) {
        ++lookupsA;
        return source(name, true);
    };
    {
        meldra::renderers::Vulkan first(options);
        options.loadFunction = [&](const char *name) {
            ++lookupsB;
            return source(name, false);
        };
        meldra::renderers::Vulkan second(options);
        const int loads = lookupsA + lookupsB;
        first.SetMinimumImageCount(3);
        second.SetMinimumImageCount(3);
        first.SetMinimumImageCount(2);
        Require(waitsA == 2 && waitsB == 1, "Vulkan instances replaced each other's dispatch table");
        Require(lookupsA + lookupsB == loads, "Loader was retained or called after construction");
        bool rejected = false;
        try
        {
            first.SetMinimumImageCount(1);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Invalid image count reached the backend assertion");
    }
    Require(!borrowedDestroyed, "Renderer destroyed a host descriptor pool");
    options.descriptorPool = VK_NULL_HANDLE;
    {
        meldra::renderers::Vulkan owned(options);
    }
    Require(ownedDestroyed == 1, "Owned descriptor pool was not released exactly once");
    options = fixture.Options();
    options.loadFunction = [](const char *) -> PFN_vkVoidFunction { return nullptr; };
    bool missing = false;
    try
    {
        meldra::renderers::Vulkan invalid(options);
    }
    catch (const std::runtime_error &)
    {
        missing = true;
    }
    Require(missing, "Missing function entry point was accepted");
    options.loadFunction = [&](const char *name) {
        if (!std::strcmp(name, "vkCreateSampler"))
            return reinterpret_cast<PFN_vkVoidFunction>(FailSampler);
        return fixture.Resolve(name);
    };
    bool failed = false;
    try
    {
        meldra::renderers::Vulkan invalid(options);
    }
    catch (const std::runtime_error &)
    {
        failed = true;
    }
    Require(failed, "Vulkan initialization error was not propagated");
    options.loadFunction = {};
    {
        meldra::renderers::Vulkan recovered(options);
    }
    options.loadFunction = [&](const char *name) {
        if (!std::strcmp(name, "vkCreateShaderModule"))
            return reinterpret_cast<PFN_vkVoidFunction>(CaptureShader);
        return fixture.Resolve(name);
    };
    {
        meldra::renderers::Vulkan defaults(options);
    }
    Require(capturedShaders.size() == 2, "Default shaders did not reach the supplied function source");
    auto vertex = capturedShaders[0], fragment = capturedShaders[1];
    capturedShaders.clear();
    options.vertexShader = vertex;
    options.fragmentShader = fragment;
    {
        meldra::renderers::Vulkan custom(options);
        Require(capturedShaders.size() == 2 && capturedShaders[0] == vertex && capturedShaders[1] == fragment,
                "Supplied SPIR-V was not passed to shader module creation");
        vertex.clear();
        fragment.clear();
        custom.SetMinimumImageCount(3);
    }
    const auto validVertex = capturedShaders[0], validFragment = capturedShaders[1];
    auto incompatible = [&](const std::vector<std::uint32_t> &v, const std::vector<std::uint32_t> &f,
                            const char *message, unsigned api = VK_API_VERSION_1_1, unsigned contract = 1) {
        auto invalid = fixture.Options();
        invalid.apiVersion = api;
        invalid.shaderContractVersion = contract;
        invalid.vertexShader = v;
        invalid.fragmentShader = f;
        invalid.loadFunction = [&](const char *name) {
            if (!std::strcmp(name, "vkGetPhysicalDeviceProperties"))
                return reinterpret_cast<PFN_vkVoidFunction>(LimitedProperties);
            if (!std::strcmp(name, "vkCreateSampler"))
                return reinterpret_cast<PFN_vkVoidFunction>(CountSampler);
            if (!std::strcmp(name, "vkCreateShaderModule"))
                return reinterpret_cast<PFN_vkVoidFunction>(CaptureShader);
            return fixture.Resolve(name);
        };
        const auto before = allocations;
        bool rejected = false;
        try
        {
            meldra::renderers::Vulkan renderer(invalid);
        }
        catch (const std::invalid_argument &error)
        {
            Require(std::string(error.what()).find(message) != std::string::npos, error.what());
            rejected = true;
        }
        Require(rejected, "Incompatible Vulkan shader/device was accepted");
        Require(allocations == before, "Rejected Vulkan input allocated GPU resources");
    };
    auto changed = validVertex;
    ChangeInstruction(changed, 71, 3, 7, 30); // Location
    incompatible(changed, validFragment, "interface mismatch");
    changed = validFragment;
    ChangeInstruction(changed, 71, 3, 1, 33); // Binding
    incompatible(validVertex, changed, "interface mismatch");
    changed = validFragment;
    ChangeInstruction(changed, 71, 3, 1, 34); // DescriptorSet
    incompatible(validVertex, changed, "interface mismatch");
    changed = validVertex;
    ChangeInstruction(changed, 72, 4, 4, 35); // Push-constant member Offset
    incompatible(changed, validFragment, "interface mismatch");
    incompatible(validFragment, validVertex, "entry point");
    changed = validVertex;
    ChangeInstruction(changed, 15, 3, 0x00646162); // "bad" entry point
    incompatible(changed, validFragment, "entry point");
    changed = validVertex;
    changed.back() = (2u << 16) | 56u; // Truncated OpFunctionEnd
    incompatible(changed, validFragment, "truncated");
    changed = validVertex;
    ChangeInstruction(changed, 17, 1, 10); // Float64 optional capability
    incompatible(changed, validFragment, "optional capabilities");
    changed = validVertex;
    changed[1] = 0x00010400;
    incompatible(changed, validFragment, "version exceeds");
    incompatible(validVertex, validFragment, "contract version", VK_API_VERSION_1_1, 2);
    propertiesMode = 1;
    incompatible(validVertex, validFragment, "physical device version");
    propertiesMode = 2;
    incompatible(validVertex, validFragment, "device limits");
    propertiesMode = 0;
    options = fixture.Options();
    options.apiVersion = VK_API_VERSION_1_0;
    options.vertexShader = validVertex;
    options.fragmentShader = validFragment;
    {
        meldra::renderers::Vulkan recovered(options);
    }
    options = fixture.Options();
    std::array<std::uint32_t, 5> invalidCode{};
    options.vertexShader = invalidCode;
    options.fragmentShader = invalidCode;
    bool malformed = false;
    try
    {
        meldra::renderers::Vulkan invalid(options);
    }
    catch (const std::invalid_argument &)
    {
        malformed = true;
    }
    Require(malformed, "Malformed SPIR-V header was accepted");
}
} // namespace
int main()
{
    try
    {
        Tests();
        std::cout << "Vulkan function sources and ownership passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
