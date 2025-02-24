#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/Sampler.h>
#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {
    Sampler::Sampler(VulkanContext* context,
                     DeferredResourceManager* deferredResourceManager,
                     const SamplerCreateInfo& info)
        : m_VulkanContext(context),
          m_DeferredResourceManager(deferredResourceManager),
          m_IsInitialized(true)
    {
        VkSamplerCreateInfo createInfo = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .flags = 0,
            .magFilter = info.magFilter,
            .minFilter = info.minFilter,
            .mipmapMode = info.mipmapMode,
            .addressModeU = info.addressModeU,
            .addressModeV = info.addressModeV,
            .addressModeW = info.addressModeW,
            .mipLodBias = info.mipLodBias,
            .anisotropyEnable = info.anisotropyEnable,
            .compareEnable = info.compareEnable,
            .compareOp = info.compareOp,
            .minLod = info.minLod,
            .maxLod = info.maxLod,
            .borderColor = info.borderColor,
            .unnormalizedCoordinates = info.unnormalizedCoordinates,
        };

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(m_VulkanContext->physicalDevice, &props);
        createInfo.maxAnisotropy = props.limits.maxSamplerAnisotropy;

        if (vkCreateSampler(m_VulkanContext->device, &createInfo, nullptr,
                            &m_Sampler) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create sampler."});
        }
    }

    Sampler::~Sampler()
    {
        auto device = m_VulkanContext->device;
        auto sampler = m_Sampler;
        m_DeferredResourceManager->EnqueueDeferredDestruction(
            [=]() { vkDestroySampler(device, sampler, nullptr); });
    }
} // namespace Vortex
