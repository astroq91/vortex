#pragma once
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>
#include <vulkan/vulkan.h>

namespace Vortex {
    struct ImageCreateInfo {
        uint32_t width;
        uint32_t height;

        VkImageUsageFlags usage;
        VkMemoryPropertyFlags properties;

        VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;
        VkImageAspectFlags aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
        VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL;
    };

    class Image {
    public:
        Image(VulkanContext* context,
              DeferredResourceManager* deferredResourceManager,
              const ImageCreateInfo& info);

        ~Image();

        VkImage GetVkImage() const { return m_Image; }
        VkImageView GetVkImageView() const { return m_ImageView; }

        uint32_t GetWidth() const { return m_Width; }
        uint32_t GetHeight() const { return m_Height; }

        void Transition(VkImageLayout oldLayout, VkImageLayout newLayout,
                        VkAccessFlags srcAccessMask,
                        VkAccessFlags dstAccessMask,
                        VkPipelineStageFlags srcStageMask,
                        VkPipelineStageFlags dstStageMask);

    private:
        VkImage m_Image;
        VkDeviceMemory m_ImageMemory;

        VkImageView m_ImageView;

        uint32_t m_Width;
        uint32_t m_Height;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
