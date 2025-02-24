#pragma once

#include <Vortex/Vulkan/Buffer.h>
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

#include <memory>

namespace Vortex {
    class IndexBuffer {
    public:
        IndexBuffer(VulkanContext* context,
                    DeferredResourceManager* deferredResourceManager,
                    void* data, size_t size, uint32_t indexCount);

        const VkBuffer& GetVkBuffer() const { return m_Buffer->GetVkBuffer(); }

        uint32_t GetIndexCount() const { return m_IndexCount; }

    private:
        std::shared_ptr<Buffer> m_Buffer;
        uint32_t m_IndexCount;

        VulkanContext* m_VulkanContext;
        DeferredResourceManager* m_DeferredResourceManager;
    };
} // namespace Vortex
