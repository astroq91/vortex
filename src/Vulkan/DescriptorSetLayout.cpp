#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/DescriptorSetLayout.h>

namespace Vortex {
    DescriptorSetLayout::DescriptorSetLayout(
        VulkanContext* context,
        DeferredResourceManager* deferredResourceManager,
        const std::vector<DescriptorSetLayoutBinding>& layoutBindings)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = deferredResourceManager;
        m_IsInitialized = true;

        // Creating the layout...
        std::vector<VkDescriptorSetLayoutBinding> bindings(
            layoutBindings.size());
        for (size_t i = 0; i < layoutBindings.size(); i++) {
            bindings[i] = {
                .binding = layoutBindings[i].binding,
                .descriptorType = layoutBindings[i].type,
                .descriptorCount = layoutBindings[i].descriptorCount,
                .stageFlags = layoutBindings[i].stage,
                .pImmutableSamplers = nullptr,
            };
        }

        VkDescriptorSetLayoutCreateInfo layoutInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .bindingCount = static_cast<uint32_t>(bindings.size()),
            .pBindings = bindings.data(),
        };

        if (vkCreateDescriptorSetLayout(context->device, &layoutInfo, nullptr,
                                        &m_Layout) != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to create descriptor set layout."});
        }
    }

    DescriptorSetLayout::~DescriptorSetLayout()
    {
        if (m_IsInitialized) {
            auto layout = m_Layout;
            auto device = m_VulkanContext->device;

            m_DeferredResourceManager->EnqueueDeferredDestruction([=]() {
                vkDestroyDescriptorSetLayout(device, layout, nullptr);
            });
        }
    }
} // namespace Vortex
