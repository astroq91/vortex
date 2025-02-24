#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/SwapChain.h>

namespace Vortex {
    SwapChain::SwapChain(VulkanContext* context,
                         DeferredResourceManager* deferredResourceManager,
                         const SwapChainCreateInfo& info)
    {
        m_VulkanContext = context;
        m_DeferredDestructionManager = deferredResourceManager;
        m_IsInitialized = true;

        SwapChainSupportDetails swapChainSupport =
            VulkanUtils::QuerySwapChainSupport(context->physicalDevice,
                                               context->surface);

        m_SurfaceFormat =
            VulkanUtils::ChooseSwapSurfaceFormat(swapChainSupport.formats);
        m_PresentMode =
            VulkanUtils::ChooseSwapPresentMode(swapChainSupport.presentModes);
        VkExtent2D extent = VulkanUtils::ChooseSwapExtent(
            info.width, info.height, swapChainSupport.capabilities);

        uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
        if (swapChainSupport.capabilities.maxImageCount > 0 &&
            imageCount > swapChainSupport.capabilities.maxImageCount) {
            imageCount = swapChainSupport.capabilities.maxImageCount;
        }

        VkSwapchainCreateInfoKHR createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        createInfo.surface = context->surface;

        createInfo.minImageCount = imageCount;
        createInfo.imageFormat = m_SurfaceFormat.format;
        createInfo.imageColorSpace = m_SurfaceFormat.colorSpace;
        createInfo.imageExtent = extent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

        QueueFamilyIndices indices = VulkanUtils::FindQueueFamilies(
            context->physicalDevice, context->surface);
        uint32_t queueFamilyIndices[] = {indices.graphicsFamily.value(),
                                         indices.presentFamily.value()};

        if (indices.graphicsFamily != indices.presentFamily) {
            createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        }
        else {
            createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }

        createInfo.preTransform =
            swapChainSupport.capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = m_PresentMode;
        createInfo.clipped = VK_TRUE;

        createInfo.oldSwapchain = VK_FALSE;

        if (vkCreateSwapchainKHR(context->device, &createInfo, nullptr,
                                 &m_SwapChain) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create swap chain."});
        }

        // Get the images
        vkGetSwapchainImagesKHR(context->device, m_SwapChain, &imageCount,
                                nullptr);
        m_Images.resize(imageCount);
        vkGetSwapchainImagesKHR(context->device, m_SwapChain, &imageCount,
                                m_Images.data());

        m_ImageFormat = m_SurfaceFormat.format;
        m_Extent = extent;

        // Create the image views
        m_ImageViews.resize(m_Images.size());
        for (size_t i = 0; i < m_Images.size(); i++) {
            VkImageViewCreateInfo createInfo{
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .image = m_Images[i],
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = m_ImageFormat,
                .components =
                    {
                        VK_COMPONENT_SWIZZLE_IDENTITY,
                        VK_COMPONENT_SWIZZLE_IDENTITY,
                        VK_COMPONENT_SWIZZLE_IDENTITY,
                        VK_COMPONENT_SWIZZLE_IDENTITY,
                    },
                .subresourceRange =
                    {
                        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                        .baseMipLevel = 0,
                        .levelCount = 1,
                        .baseArrayLayer = 0,
                        .layerCount = 1,
                    },
            };

            if (vkCreateImageView(context->device, &createInfo, nullptr,
                                  &m_ImageViews[i]) != VK_SUCCESS) {

                SendMessageToCallback(
                    {.type = MessageType::Error,
                     .msg = "Failed to create swap chain image view."});
            }
        }
    }

    SwapChain::~SwapChain()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto imageViews = m_ImageViews;
            auto swapChain = m_SwapChain;

            m_DeferredDestructionManager->EnqueueDeferredDestruction([=]() {
                for (auto imageView : imageViews) {
                    vkDestroyImageView(device, imageView, nullptr);
                }

                vkDestroySwapchainKHR(device, swapChain, nullptr);
            });
        }
    }
} // namespace Vortex
