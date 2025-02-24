#include <Vortex/Vulkan/Buffer.h>
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/DescriptorPool.h>
#include <Vortex/Vulkan/DescriptorSetLayout.h>
#include <Vortex/Vulkan/VulkanContext.h>

#include <memory>

namespace Vortex {
    enum class DescriptorClass {
        Buffer,
        Image,
    };

    struct DescriptorInfo {
        uint32_t binding;
        VkDescriptorType type;
        DescriptorClass classification;
        std::shared_ptr<Buffer> buffer;
        VkImageView imageView = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        uint32_t descriptorCount = 1;
        uint32_t dstArrayElement = 0;
    };

    class DescriptorSet {
    public:
        DescriptorSet(VulkanContext* context,
                      DeferredResourceManager* deferredResourceManager,
                      const std::shared_ptr<DescriptorPool>& pool,
                      const std::shared_ptr<DescriptorSetLayout>& setLayout,
                      const std::vector<DescriptorInfo>& descriptorInfos = {});

        void
        UpdateDescriptorSet(const std::vector<DescriptorInfo>& descriptorInfos);

        const VkDescriptorSet& GetVkSet() const { return m_DescriptorSet; }

    private:
        VkDescriptorSet m_DescriptorSet;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
