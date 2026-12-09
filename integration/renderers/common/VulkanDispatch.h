#pragma once
struct MeldraVulkanDispatch;
MeldraVulkanDispatch *Meldra_Vulkan_CreateDispatch();
void Meldra_Vulkan_DestroyDispatch(MeldraVulkanDispatch *dispatch);
MeldraVulkanDispatch *Meldra_Vulkan_ExchangeDispatch(MeldraVulkanDispatch *dispatch);
class MeldraVulkanDispatchScope
{
  public:
    explicit MeldraVulkanDispatchScope(MeldraVulkanDispatch *dispatch)
        : previous_(Meldra_Vulkan_ExchangeDispatch(dispatch))
    {
    }
    ~MeldraVulkanDispatchScope()
    {
        Meldra_Vulkan_ExchangeDispatch(previous_);
    }
    MeldraVulkanDispatchScope(const MeldraVulkanDispatchScope &) = delete;
    MeldraVulkanDispatchScope &operator=(const MeldraVulkanDispatchScope &) = delete;

  private:
    MeldraVulkanDispatch *previous_;
};
