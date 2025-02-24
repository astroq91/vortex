#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/CommandBuffer.h>

namespace Vortex {
    CommandBuffer::CommandBuffer(VulkanContext* context)
    {
        VkCommandBufferAllocateInfo allocateInfo{
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = context->commandPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1,
        };

        if (vkAllocateCommandBuffers(context->device, &allocateInfo,
                                     &m_CommandBuffer) != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to allocate command buffer."});
        }
    }
} // namespace Vortex
