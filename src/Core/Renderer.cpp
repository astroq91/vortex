#include <Vortex/Core/Logging.h>
#include <Vortex/Core/Renderer.h>
namespace Vortex {
    void Renderer::Init(const RendererInfo& info)
    {
        m_MessageCallback = info.messageCallback;
        VulkanUtils::SetMessageCallback(info.messageCallback);

        m_MaxFramesInFlight = info.maxFramesInFlight;

        m_DeferredResourceManager.Init(info.maxFramesInFlight);

        Message msg = m_VulkanContext.Init(info.instance, info.surface);
        if (msg.type == MessageType::Error) {
            m_MessageCallback(msg);
        }

        m_SwapChain = std::make_shared<SwapChain>(&m_VulkanContext,
                                                  &m_DeferredResourceManager,
                                                  SwapChainCreateInfo{
                                                      .width = info.width,
                                                      .height = info.height,
                                                  });

        m_CommandBuffers.resize(m_MaxFramesInFlight);
        for (uint32_t i = 0; i < m_MaxFramesInFlight; i++) {
            m_CommandBuffers[i] =
                std::make_shared<CommandBuffer>(&m_VulkanContext);
        }

        VulkanUtils::CreateSemaphores(m_VulkanContext.device,
                                      m_MaxFramesInFlight,
                                      m_ImageAvailableSemaphores);
        VulkanUtils::CreateSemaphores(m_VulkanContext.device,
                                      m_MaxFramesInFlight,
                                      m_RenderAvailableSemaphores);
        VulkanUtils::CreateFences(m_VulkanContext.device, m_MaxFramesInFlight,
                                  m_Fences);

        CreateDepthImage();
    }

    Renderer::~Renderer()
    {
        vkDeviceWaitIdle(m_VulkanContext.device);

        for (uint32_t i = 0; i < m_MaxFramesInFlight; i++) {
            vkDestroySemaphore(m_VulkanContext.device,
                               m_RenderAvailableSemaphores[i], nullptr);
            vkDestroySemaphore(m_VulkanContext.device,
                               m_ImageAvailableSemaphores[i], nullptr);

            vkDestroyFence(m_VulkanContext.device, m_Fences[i], nullptr);
        }
    }

    void Renderer::BeginFrame()
    {
        // Wait for the current command buffer, if it is currently being used
        vkWaitForFences(m_VulkanContext.device, 1, &m_Fences[m_CurrentFrame],
                        VK_TRUE, UINT64_MAX);

        VkResult result = vkAcquireNextImageKHR(
            m_VulkanContext.device, m_SwapChain->GetSwapChain(), UINT64_MAX,
            m_ImageAvailableSemaphores[m_CurrentFrame], VK_NULL_HANDLE,
            &m_CurrentImageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            SendMessageToCallback({.type = MessageType::Warn,
                                   .msg = "Swap chain out of date. Please "
                                          "recreate the swap chain."});
            m_ShouldRecreateSwapChain = true;
            return;
        }
        else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to acquire the next swap chain image."});
        }

        vkResetFences(m_VulkanContext.device, 1, &m_Fences[m_CurrentFrame]);

        // Execute any deferred actions before we start recording
        m_DeferredResourceManager.Update(m_CurrentFrame);

        BeginRecording();
    }

    void Renderer::EndFrame()
    {
        EndRecording();

        if (m_ShouldRecreateSwapChain) {
            return;
        }

        VkPipelineStageFlags waitStages[] = {
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

        VkSubmitInfo submitInfo{
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &m_ImageAvailableSemaphores[m_CurrentFrame],
            .pWaitDstStageMask = waitStages,
            .commandBufferCount = 1,
            .pCommandBuffers =
                &m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(),
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &m_RenderAvailableSemaphores[m_CurrentFrame],
        };

        if (vkQueueSubmit(m_VulkanContext.graphicsQueue, 1, &submitInfo,
                          m_Fences[m_CurrentFrame]) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to submit command buffer."});
        }

        VkPresentInfoKHR presentInfo{
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &m_RenderAvailableSemaphores[m_CurrentFrame],
            .swapchainCount = 1,
            .pSwapchains = &m_SwapChain->GetSwapChain(),
            .pImageIndices = &m_CurrentImageIndex,
        };

        VkResult result =
            vkQueuePresentKHR(m_VulkanContext.presentQueue, &presentInfo);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
            SendMessageToCallback({.type = MessageType::Info,
                                   .msg = "Swap chain out of date. Please "
                                          "recreate the swap chain."});
            m_ShouldRecreateSwapChain = true;
        }
        else if (result != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to present swap chain image."});
        }

        m_CurrentFrame = (m_CurrentFrame + 1) % m_MaxFramesInFlight;
    }

    void Renderer::BeginRendering(const BeginRenderingInfo& info)
    {
        uint32_t width =
            info.width == 0 ? m_SwapChain->GetExtent().width : info.width;

        uint32_t height =
            info.height == 0 ? m_SwapChain->GetExtent().height : info.height;

        VkRenderingAttachmentInfoKHR colorAttachment{};
        colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        colorAttachment.clearValue.color = {
            info.colorClearValue[0], info.colorClearValue[1],
            info.colorClearValue[2], info.colorClearValue[3]};
        colorAttachment.loadOp = info.colorLoadOp;
        colorAttachment.storeOp = info.colorStoreOp;
        colorAttachment.imageLayout = info.colorImageLayout;

        if (info.colorImageView == VK_NULL_HANDLE) {
            colorAttachment.imageView =
                m_SwapChain->GetVkImageView(m_CurrentImageIndex);
        }
        else {
            colorAttachment.imageView = info.colorImageView;
        }

        VkRenderingAttachmentInfoKHR depthAttachmentInfo{};
        depthAttachmentInfo.sType =
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        depthAttachmentInfo.loadOp = info.depthLoadOp;
        depthAttachmentInfo.storeOp = info.depthStoreOp;
        depthAttachmentInfo.imageLayout =
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depthAttachmentInfo.clearValue.depthStencil = {info.depthClearValue,
                                                       info.stencilClearValue};

        if (info.depthImageView == VK_NULL_HANDLE) {
            depthAttachmentInfo.imageView = m_DepthImage->GetVkImageView();
        }
        else {
            depthAttachmentInfo.imageView = info.depthImageView;
        }

        VkRenderingInfoKHR renderInfo{};
        renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR;
        renderInfo.renderArea =
            VkRect2D{VkOffset2D{}, VkExtent2D{width, height}};
        renderInfo.layerCount = 1;
        renderInfo.colorAttachmentCount = 1;
        renderInfo.pColorAttachments = &colorAttachment;
        renderInfo.pDepthAttachment = &depthAttachmentInfo;

        VulkanUtils::CmdBeginRenderingKHR(
            m_VulkanContext.instance,
            m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(), &renderInfo);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(width);
        viewport.height = static_cast<float>(height);
        viewport.minDepth = 1.0f;
        viewport.maxDepth = 0.0f;
        vkCmdSetViewport(m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(),
                         0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = VkExtent2D{width, height};
        vkCmdSetScissor(m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(), 0,
                        1, &scissor);
    }

    void Renderer::EndRendering()
    {
        VulkanUtils::CmdEndRenderingKHR(
            m_VulkanContext.instance,
            m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer());
    }

    void Renderer::BeginRecording(bool clearAttachment)
    {
        vkResetCommandBuffer(
            m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(), 0);

        VkCommandBufferBeginInfo beginInfo{
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        };

        if (vkBeginCommandBuffer(
                m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(),
                &beginInfo) != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to begin recording command buffer."});
        }

        m_VulkanContext.currentCommandBuffer =
            m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer();

        // Transition the image
        VulkanUtils::TransitionImageLayout({
            .image = m_SwapChain->GetImage(m_CurrentImageIndex),
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_GENERAL,
            .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            .commandBuffer =
                m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(),
        });

        BeginRendering({
            .colorImageLayout = VK_IMAGE_LAYOUT_GENERAL,
            .colorLoadOp = clearAttachment ? VK_ATTACHMENT_LOAD_OP_CLEAR
                                           : VK_ATTACHMENT_LOAD_OP_LOAD,
            .colorStoreOp = VK_ATTACHMENT_STORE_OP_STORE,
            .depthLoadOp = clearAttachment ? VK_ATTACHMENT_LOAD_OP_CLEAR
                                           : VK_ATTACHMENT_LOAD_OP_LOAD,
        });
        EndRendering();
    }
    void Renderer::EndRecording()
    {
        if (m_ShouldRecreateSwapChain) {
            return;
        }

        VulkanUtils::TransitionImageLayout({
            .image = m_SwapChain->GetImage(m_CurrentImageIndex),
            .oldLayout = VK_IMAGE_LAYOUT_GENERAL,
            .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            .commandBuffer =
                m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer(),
        });

        if (vkEndCommandBuffer(
                m_CommandBuffers[m_CurrentFrame]->GetCommandBuffer()) !=
            VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to end recording command buffer."});
        }

        m_VulkanContext.currentCommandBuffer = VK_NULL_HANDLE;
    }

    void Renderer::RecreateSwapChain(uint32_t width, uint32_t height)
    {
        vkDeviceWaitIdle(m_VulkanContext.device);

        m_SwapChain.reset();
        m_SwapChain = std::make_shared<SwapChain>(
            &m_VulkanContext, &m_DeferredResourceManager,
            SwapChainCreateInfo{.width = width, .height = height});

        m_DepthImage.reset();
        CreateDepthImage();

        m_ShouldRecreateSwapChain = false;
    }

    void Renderer::CreateDepthImage()
    {
        m_DepthImage = std::make_shared<Image>(
            &m_VulkanContext, &m_DeferredResourceManager,
            ImageCreateInfo{
                .width = m_SwapChain->GetExtent().width,
                .height = m_SwapChain->GetExtent().height,
                .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                .format = VulkanUtils::FindDepthFormat(
                    m_VulkanContext.physicalDevice),
                .aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT,
            });

        VkCommandBuffer commandBuffer = VulkanUtils::BeginSingleTimeCommands(
            m_VulkanContext.device, m_VulkanContext.commandPool);

        VulkanUtils::TransitionImageLayout({
            .image = m_DepthImage->GetVkImage(),
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            .srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            .commandBuffer = commandBuffer,
        });

        VulkanUtils::EndSingleTimeCommands(
            commandBuffer, m_VulkanContext.device, m_VulkanContext.commandPool,
            m_VulkanContext.graphicsQueue);
    }

} // namespace Vortex
