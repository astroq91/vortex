#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/Image.h>

namespace Vortex {
    Image::Image(VulkanContext* context,
                 DeferredResourceManager* deferredResourceManager,
                 const ImageCreateInfo& info)
        : m_VulkanContext(context),
          m_DeferredResourceManager(deferredResourceManager),
          m_IsInitialized(true), m_Width(info.width), m_Height(info.height)
    {
        VkImageCreateInfo imageInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .flags = 0,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = info.format,
            .extent = {info.width, info.height, 1},
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = info.tiling,
            .usage = info.usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };

        if (vkCreateImage(context->device, &imageInfo, nullptr, &m_Image) !=
            VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error, .msg = "Failed to create image."});
        }

        VkMemoryRequirements memRequirements;
        vkGetImageMemoryRequirements(context->device, m_Image,
                                     &memRequirements);

        VkMemoryAllocateInfo allocateInfo{
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = memRequirements.size,
            .memoryTypeIndex = VulkanUtils::FindMemoryType(
                memRequirements.memoryTypeBits, info.properties,
                context->physicalDevice),
        };

        if (vkAllocateMemory(context->device, &allocateInfo, nullptr,
                             &m_ImageMemory) != VK_SUCCESS) {

            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to allocate image memory."});
        }

        vkBindImageMemory(context->device, m_Image, m_ImageMemory, 0);

        VkImageViewCreateInfo viewInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = m_Image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = info.format,
            .subresourceRange =
                {
                    .aspectMask = info.aspectFlags,
                    .baseMipLevel = 0,
                    .levelCount = 1,
                    .baseArrayLayer = 0,
                    .layerCount = 1,
                },
        };

        if (vkCreateImageView(context->device, &viewInfo, nullptr,
                              &m_ImageView) != VK_SUCCESS) {

            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create image view."});
        }
    }

    void Image::Transition(VkImageLayout oldLayout, VkImageLayout newLayout,
                           VkAccessFlags srcAccessMask,
                           VkAccessFlags dstAccessMask,
                           VkPipelineStageFlags srcStageMask,
                           VkPipelineStageFlags dstStageMask)
    {
        VkCommandBuffer cmdBuf = m_VulkanContext->currentCommandBuffer;
        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            cmdBuf = VulkanUtils::BeginSingleTimeCommands(
                m_VulkanContext->device, m_VulkanContext->commandPool);
        }

        VulkanUtils::TransitionImageLayout({
            .image = m_Image,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcAccessMask = srcAccessMask,
            .dstAccessMask = dstAccessMask,
            .srcStageMask = srcStageMask,
            .dstStageMask = dstStageMask,
            .commandBuffer = cmdBuf,
        });

        if (m_VulkanContext->currentCommandBuffer == VK_NULL_HANDLE) {
            VulkanUtils::EndSingleTimeCommands(cmdBuf, m_VulkanContext->device,
                                               m_VulkanContext->commandPool,
                                               m_VulkanContext->graphicsQueue);
        }
    }

    Image::~Image()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto image = m_Image;
            auto imageView = m_ImageView;
            auto imageMemory = m_ImageMemory;

            m_DeferredResourceManager->EnqueueDeferredDestruction([=]() {
                vkDestroyImageView(device, imageView, nullptr);
                vkFreeMemory(device, imageMemory, nullptr);
                vkDestroyImage(device, image, nullptr);
            });
        }
    }
} // namespace Vortex
