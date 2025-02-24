#pragma once

#include <Vortex/Vulkan/Buffer.h>
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

#include <memory>

namespace Vortex {
    class VertexBuffer {
    public:
        VertexBuffer(VulkanContext* context,
                     DeferredResourceManager* deferredResourceManager,
                     void* data, size_t size);

        void InsertMemory(void* data, size_t size, uint32_t offset = 0);

        const VkBuffer& GetVkBuffer() const { return m_Buffer->GetVkBuffer(); }

    private:
        std::shared_ptr<Buffer> m_Buffer;

        VulkanContext* m_VulkanContext;
        DeferredResourceManager* m_DeferredResourceManager;
    };
} // namespace Vortex
