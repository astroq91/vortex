#pragma once

#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {
    struct SwapChainCreateInfo {
        uint32_t width;
        uint32_t height;
    };

    class SwapChain {
    public:
        SwapChain(VulkanContext* context,
                  DeferredResourceManager* deferredResourceManager,
                  const SwapChainCreateInfo& info);

        ~SwapChain();

        const VkSwapchainKHR& GetSwapChain() const { return m_SwapChain; }

        VkExtent2D GetExtent() const { return m_Extent; }

        VkImage GetImage(uint32_t index) const { return m_Images[index]; }
        VkImageView GetVkImageView(uint32_t index) const
        {
            return m_ImageViews[index];
        }

    private:
    private:
        VkSwapchainKHR m_SwapChain;
        VkSurfaceFormatKHR m_SurfaceFormat;
        VkPresentModeKHR m_PresentMode;

        std::vector<VkImage> m_Images;
        std::vector<VkImageView> m_ImageViews;

        VkFormat m_ImageFormat;
        VkExtent2D m_Extent;

        // For destruction
        DeferredResourceManager* m_DeferredDestructionManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
