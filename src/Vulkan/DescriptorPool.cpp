#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/DescriptorPool.h>

namespace Vortex {

    DescriptorPool::DescriptorPool(
        VulkanContext* context,
        DeferredResourceManager* defferedResourceManager, uint32_t maxSets,
        const std::vector<VkDescriptorPoolSize>& poolSizes,
        VkDescriptorPoolCreateFlags flags)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = defferedResourceManager;
        m_IsInitialized = true;

        VkDescriptorPoolCreateInfo poolInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = flags,
            .maxSets = maxSets,
            .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
            .pPoolSizes = poolSizes.data(),
        };

        if (vkCreateDescriptorPool(context->device, &poolInfo, nullptr,
                                   &m_Pool) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create descriptor pool."});
        }
    }

    DescriptorPool::~DescriptorPool()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto pool = m_Pool;

            m_DeferredResourceManager->EnqueueDeferredDestruction(
                [=]() { vkDestroyDescriptorPool(device, pool, nullptr); });
        }
    }
} // namespace Vortex
