#pragma once

#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>
#include <memory>

namespace Vortex {
    struct Shader;
    struct VertexBufferDescription;
    struct DescriptorSetLayout;

    struct PipelineCreateInfo {
        VkFormat colorAttachmentFormat;
        std::shared_ptr<Shader> vertexShader;
        std::shared_ptr<Shader> fragmentShader;
        std::vector<VertexBufferDescription> vertexBufferDescriptions;
        std::vector<std::shared_ptr<DescriptorSetLayout>> descriptorSetLayouts;
        std::vector<VkPushConstantRange> pushConstantRanges;

        VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    };

    class Pipeline {
    public:
        Pipeline(VulkanContext* context,
                 DeferredResourceManager* deferredResourceManager,
                 const PipelineCreateInfo& info);

        ~Pipeline();

        VkPipeline GetPipeline() const { return m_Pipeline; }
        VkPipelineLayout GetLayout() const { return m_PipelineLayout; }

    private:
        VkPipeline m_Pipeline;
        VkPipelineLayout m_PipelineLayout;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
