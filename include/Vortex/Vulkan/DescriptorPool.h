#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {
    class DescriptorPool {
    public:
        DescriptorPool(VulkanContext* context,
                       DeferredResourceManager* defferedResourceManager,
                       uint32_t maxSets,
                       const std::vector<VkDescriptorPoolSize>& poolSizes,
                       VkDescriptorPoolCreateFlags flags = 0);

        ~DescriptorPool();

        VkDescriptorPool GetPool() const { return m_Pool; }

    private:
        VkDescriptorPool m_Pool;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
