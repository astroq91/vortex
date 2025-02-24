#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/Buffer.h>
#include <Vortex/Vulkan/Image.h>

namespace Vortex {
    Buffer::Buffer(VulkanContext* context,
                   DeferredResourceManager* deferredResourceManager,
                   const BufferCreateInfo& info)
    {
        m_VulkanContext = context;
        m_DeferrendResourceManager = deferredResourceManager;
        m_IsInitialized = true;

        m_Size = info.size;
        VkBufferCreateInfo bufferInfo{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = info.size,
            .usage = info.usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };

        if (vkCreateBuffer(context->device, &bufferInfo, nullptr, &m_Buffer) !=
            VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create buffer."});
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(context->device, m_Buffer,
                                      &memRequirements);

        VkMemoryAllocateInfo allocateInfo{
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = memRequirements.size,
            .memoryTypeIndex = VulkanUtils::FindMemoryType(
                memRequirements.memoryTypeBits, info.properties,
                context->physicalDevice),
        };

        if (vkAllocateMemory(context->device, &allocateInfo, nullptr,
                             &m_BufferMemory) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to allocate buffer memory."});
        }

        vkBindBufferMemory(context->device, m_Buffer, m_BufferMemory, 0);

        if (info.mapMemory) {
            vkMapMemory(context->device, m_BufferMemory, 0, info.size, 0,
                        &m_MappedMemory);
        }
    }

    void Buffer::CopyToImage(std::shared_ptr<Image>& dst)
    {
        VkCommandBuffer cmdBuf = m_VulkanContext->currentCommandBuffer;
        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            cmdBuf = VulkanUtils::BeginSingleTimeCommands(
                m_VulkanContext->device, m_VulkanContext->commandPool);
        }
        VulkanUtils::CopyBufferToImage(cmdBuf, m_Buffer, dst->GetVkImage(),
                                       dst->GetWidth(), dst->GetHeight());

        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            VulkanUtils::EndSingleTimeCommands(cmdBuf, m_VulkanContext->device,
                                               m_VulkanContext->commandPool,
                                               m_VulkanContext->graphicsQueue);
        }
    }

    Buffer::~Buffer()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto buffer = m_Buffer;
            auto bufferMemory = m_BufferMemory;

            m_DeferrendResourceManager->EnqueueDeferredDestruction([=]() {
                vkDestroyBuffer(device, buffer, nullptr);
                vkFreeMemory(device, bufferMemory, nullptr);
            });
        }
    }
} // namespace Vortex
