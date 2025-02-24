#pragma once
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>
#include <memory>
#include <vulkan/vulkan.h>

namespace Vortex {
    class Image;

    struct BufferCreateInfo {
        VkDeviceSize size;
        VkBufferUsageFlags usage;
        VkMemoryPropertyFlags properties;
        bool mapMemory = false;
    };

    class Buffer {
    public:
        Buffer(VulkanContext* context,
               DeferredResourceManager* deferredResourceManager,
               const BufferCreateInfo& info);

        ~Buffer();

        VkDeviceSize GetSize() const { return m_Size; }
        const VkBuffer& GetVkBuffer() const { return m_Buffer; }

        VkDeviceMemory GetVkDeviceMemory() const { return m_BufferMemory; }

        void* GetMappedMemory() const { return m_MappedMemory; }

        void CopyToImage(std::shared_ptr<Image>& dst);

    private:
        VkDeviceSize m_Size;
        VkBuffer m_Buffer;
        VkDeviceMemory m_BufferMemory;
        void* m_MappedMemory;

        // For destruction
        DeferredResourceManager* m_DeferrendResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
