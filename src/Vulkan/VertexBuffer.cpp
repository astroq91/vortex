#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/VertexBuffer.h>

#include <cstring>

namespace Vortex {

    void VertexBuffer::InsertMemory(void* data, size_t size, uint32_t offset)
    {

        auto stagingBuffer = std::make_shared<Buffer>(
            m_VulkanContext, m_DeferredResourceManager,
            BufferCreateInfo{
                .size = size,
                .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            });

        void* dataMap;
        vkMapMemory(m_VulkanContext->device, stagingBuffer->GetVkDeviceMemory(),
                    0, size, 0, &dataMap);
        std::memcpy(dataMap, data, size);
        vkUnmapMemory(m_VulkanContext->device,
                      stagingBuffer->GetVkDeviceMemory());

        VkCommandBuffer cmdBuf = m_VulkanContext->currentCommandBuffer;
        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            cmdBuf = VulkanUtils::BeginSingleTimeCommands(
                m_VulkanContext->device, m_VulkanContext->commandPool);
        }

        VulkanUtils::CopyBuffer(
            stagingBuffer->GetVkBuffer(), m_Buffer->GetVkBuffer(), size,
            m_VulkanContext->device, m_VulkanContext->commandPool,
            m_VulkanContext->graphicsQueue, VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, cmdBuf);

        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            VulkanUtils::EndSingleTimeCommands(cmdBuf, m_VulkanContext->device,
                                               m_VulkanContext->commandPool,
                                               m_VulkanContext->graphicsQueue);
        }
    }

    VertexBuffer::VertexBuffer(VulkanContext* context,
                               DeferredResourceManager* deferredResourceManager,
                               void* data, size_t size)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = deferredResourceManager;

        m_Buffer = std::make_shared<Buffer>(
            context, deferredResourceManager,
            BufferCreateInfo{
                .size = size,
                .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                         VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            });

        if (data) {
            InsertMemory(data, size);
        }
    }
} // namespace Vortex
