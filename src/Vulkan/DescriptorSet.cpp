#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/DescriptorSet.h>

namespace Vortex {
    DescriptorSet::DescriptorSet(
        VulkanContext* context,
        DeferredResourceManager* deferredResourceManager,
        const std::shared_ptr<DescriptorPool>& pool,
        const std::shared_ptr<DescriptorSetLayout>& setLayout,
        const std::vector<DescriptorInfo>& descriptorInfos)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = deferredResourceManager;
        m_IsInitialized = true;

        VkDescriptorSetAllocateInfo allocInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = pool->GetPool(),
            .descriptorSetCount = 1,
            .pSetLayouts = &setLayout->GetLayout(),
        };

        if (vkAllocateDescriptorSets(context->device, &allocInfo,
                                     &m_DescriptorSet) != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to allocate descriptor set."});
        }

        UpdateDescriptorSet(descriptorInfos);
    }

    void DescriptorSet::UpdateDescriptorSet(
        const std::vector<DescriptorInfo>& descriptorInfos)
    {
        std::vector<VkWriteDescriptorSet> writeDescriptorSets(
            descriptorInfos.size());
        std::vector<VkDescriptorBufferInfo> bufferInfos(descriptorInfos.size());
        std::vector<VkDescriptorImageInfo> imageInfos(descriptorInfos.size());

        for (size_t i = 0; i < descriptorInfos.size(); i++) {
            writeDescriptorSets[i] = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = m_DescriptorSet,
                .dstBinding = descriptorInfos[i].binding,
                .dstArrayElement = descriptorInfos[i].dstArrayElement,
                .descriptorCount = descriptorInfos[i].descriptorCount,
                .descriptorType = descriptorInfos[i].type,
            };

            if (descriptorInfos[i].classification == DescriptorClass::Buffer) {
                bufferInfos[i] = {
                    .buffer = descriptorInfos[i].buffer->GetVkBuffer(),
                    .offset = 0,
                    .range = descriptorInfos[i].buffer->GetSize(),
                };

                writeDescriptorSets[i].pBufferInfo = &bufferInfos[i];
            }
            else if (descriptorInfos[i].classification ==
                     DescriptorClass::Image) {
                imageInfos[i] = {
                    .sampler = descriptorInfos[i].sampler,
                    .imageView = descriptorInfos[i].imageView,
                    .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                };

                writeDescriptorSets[i].pImageInfo = &imageInfos[i];
            }
        }

        vkUpdateDescriptorSets(m_VulkanContext->device,
                               static_cast<uint32_t>(descriptorInfos.size()),
                               writeDescriptorSets.data(), 0, nullptr);
    }
} // namespace Vortex
