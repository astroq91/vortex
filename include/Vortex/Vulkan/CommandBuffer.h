#pragma once

#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {
    class CommandBuffer {
    public:
        CommandBuffer(VulkanContext* context);

        const VkCommandBuffer& GetCommandBuffer() const
        {
            return m_CommandBuffer;
        }

    private:
    private:
        VkCommandBuffer m_CommandBuffer;
    };
} // namespace Vortex
