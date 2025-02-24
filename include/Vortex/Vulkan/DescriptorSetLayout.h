#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {

    struct DescriptorSetLayoutBinding {
        uint32_t binding;
        VkDescriptorType type;
        VkShaderStageFlags stage;
        uint32_t descriptorCount;
    };

    class DescriptorSetLayout {
    public:
        DescriptorSetLayout(
            VulkanContext* context,
            DeferredResourceManager* deferredResourceManager,
            const std::vector<DescriptorSetLayoutBinding>& layoutBindings);

        ~DescriptorSetLayout();

        const VkDescriptorSetLayout& GetLayout() const { return m_Layout; }

    private:
        VkDescriptorSetLayout m_Layout;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
