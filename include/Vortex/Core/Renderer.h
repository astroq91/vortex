#pragma once

#include <memory>

#include <GLFW/glfw3.h>

#include <Vortex/Core/Message.h>
#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>

#include <Vortex/Vulkan/Buffer.h>
#include <Vortex/Vulkan/CommandBuffer.h>
#include <Vortex/Vulkan/DescriptorSet.h>
#include <Vortex/Vulkan/Image.h>
#include <Vortex/Vulkan/IndexBuffer.h>
#include <Vortex/Vulkan/Pipeline.h>
#include <Vortex/Vulkan/Sampler.h>
#include <Vortex/Vulkan/Shader.h>
#include <Vortex/Vulkan/SwapChain.h>
#include <Vortex/Vulkan/VertexBuffer.h>

namespace Vortex {
    struct RendererInfo {
        VkInstance&& instance;
        VkSurfaceKHR&& surface;
        MessageCallback messageCallback;

        uint32_t maxFramesInFlight = 1;
        uint32_t width;
        uint32_t height;
    };

    struct BeginRenderingInfo {
        VkImageView colorImageView = VK_NULL_HANDLE;
        VkImageLayout colorImageLayout = VK_IMAGE_LAYOUT_GENERAL;
        VkAttachmentLoadOp colorLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        VkAttachmentStoreOp colorStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
        float colorClearValue[4] = {0, 0, 0, 1};

        VkImageView depthImageView = VK_NULL_HANDLE;
        VkAttachmentLoadOp depthLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        VkAttachmentStoreOp depthStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
        float depthClearValue = 0.0f;
        uint32_t stencilClearValue = 0;

        uint32_t width = 0;
        uint32_t height = 0;
    };

    class Renderer {
    public:
        Renderer() = default;

        ~Renderer();

        void BeginFrame();
        void EndFrame();

        void BeginRendering(const BeginRenderingInfo& info);
        void EndRendering();

        std::shared_ptr<CommandBuffer> GetCommandBuffer() const
        {
            return m_CommandBuffers[m_CurrentFrame];
        }

        bool ShouldRecreateSwapChain() const
        {
            return m_ShouldRecreateSwapChain;
        }
        void RecreateSwapChain(uint32_t width, uint32_t height);

        void WaitForDevice() const { vkDeviceWaitIdle(m_VulkanContext.device); }

        static std::unique_ptr<Renderer> Create(const RendererInfo& info)
        {
            std::unique_ptr<Renderer> renderer = std::make_unique<Renderer>();
            renderer->Init(info);
            return renderer;
        }

        std::shared_ptr<Buffer> CreateBuffer(const BufferCreateInfo& info)
        {
            return std::make_shared<Buffer>(&m_VulkanContext,
                                            &m_DeferredResourceManager, info);
        }

        std::shared_ptr<IndexBuffer> CreateIndexBuffer(void* data, size_t size,
                                                       uint32_t indexCount)
        {
            return std::make_shared<IndexBuffer>(&m_VulkanContext,
                                                 &m_DeferredResourceManager,
                                                 data, size, indexCount);
        }

        std::shared_ptr<VertexBuffer> CreateVertexBuffer(void* data,
                                                         size_t size)
        {
            return std::make_shared<VertexBuffer>(
                &m_VulkanContext, &m_DeferredResourceManager, data, size);
        }

        std::shared_ptr<Shader> CreateShader(const std::string& path)
        {
            return std::make_shared<Shader>(&m_VulkanContext,
                                            &m_DeferredResourceManager, path);
        }

        std::shared_ptr<Pipeline> CreatePipeline(const PipelineCreateInfo& info)
        {
            return std::make_shared<Pipeline>(&m_VulkanContext,
                                              &m_DeferredResourceManager, info);
        }

        std::shared_ptr<DescriptorSet> CreateDescriptorSet(
            const std::shared_ptr<DescriptorPool>& pool,
            const std::shared_ptr<DescriptorSetLayout>& setLayout,
            const std::vector<DescriptorInfo>& descriptorInfos = {})
        {
            return std::make_shared<DescriptorSet>(
                &m_VulkanContext, &m_DeferredResourceManager, pool, setLayout,
                descriptorInfos);
        }

        std::shared_ptr<DescriptorPool>
        CreateDescriptorPool(uint32_t maxSets,
                             const std::vector<VkDescriptorPoolSize>& poolSizes,
                             VkDescriptorPoolCreateFlags flags = 0)
        {
            return std::make_shared<DescriptorPool>(&m_VulkanContext,
                                                    &m_DeferredResourceManager,
                                                    maxSets, poolSizes, flags);
        }

        std::shared_ptr<DescriptorSetLayout> CreateDescriptorSetLayout(
            const std::vector<DescriptorSetLayoutBinding>& layoutBindings)
        {
            return std::make_shared<DescriptorSetLayout>(
                &m_VulkanContext, &m_DeferredResourceManager, layoutBindings);
        }

        std::shared_ptr<Image> CreateImage(const ImageCreateInfo& info)
        {
            return std::make_shared<Image>(&m_VulkanContext,
                                           &m_DeferredResourceManager, info);
        }

        std::shared_ptr<Sampler> CreateSampler(const SamplerCreateInfo& info)
        {
            return std::make_shared<Sampler>(&m_VulkanContext,
                                             &m_DeferredResourceManager, info);
        }

    private:
        void Init(const RendererInfo& info);

        void CreateDepthImage();

        void BeginRecording(bool clearAttachment = true);
        void EndRecording();

    private:
        VulkanContext m_VulkanContext;
        MessageCallback m_MessageCallback;
        DeferredResourceManager m_DeferredResourceManager;

        std::shared_ptr<Image> m_DepthImage;

        uint32_t m_MaxFramesInFlight = 1;
        uint32_t m_CurrentFrame = 0;
        uint32_t m_CurrentImageIndex = 0;
        bool m_ShouldRecreateSwapChain = false;

        std::shared_ptr<SwapChain> m_SwapChain;
        std::vector<std::shared_ptr<CommandBuffer>> m_CommandBuffers;

        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderAvailableSemaphores;
        std::vector<VkFence> m_Fences;
    };
} // namespace Vortex
