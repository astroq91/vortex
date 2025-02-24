#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/DescriptorSetLayout.h>
#include <Vortex/Vulkan/Pipeline.h>
#include <Vortex/Vulkan/Shader.h>
#include <Vortex/Vulkan/VertexBufferDescription.h>

namespace Vortex {
    Pipeline::Pipeline(VulkanContext* context,
                       DeferredResourceManager* deferredResourceManager,
                       const PipelineCreateInfo& info)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = deferredResourceManager;
        m_IsInitialized = true;

        std::vector<VkDescriptorSetLayout> descriptorSetLayouts(
            info.descriptorSetLayouts.size());
        for (size_t i = 0; i < info.descriptorSetLayouts.size(); i++) {
            descriptorSetLayouts[i] = info.descriptorSetLayouts[i]->GetLayout();
        }

        VkPipelineLayoutCreateInfo layoutInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount =
                static_cast<uint32_t>(descriptorSetLayouts.size()),
            .pSetLayouts = descriptorSetLayouts.data(),
            .pushConstantRangeCount =
                static_cast<uint32_t>(info.pushConstantRanges.size()),
            .pPushConstantRanges = info.pushConstantRanges.data(),
        };

        if (vkCreatePipelineLayout(context->device, &layoutInfo, nullptr,
                                   &m_PipelineLayout) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create pipeline layout."});
        }

        VkPipelineShaderStageCreateInfo vertexStage{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = info.vertexShader->GetShaderModule(),
            .pName = "main",
        };

        VkPipelineShaderStageCreateInfo fragmentStage{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = info.fragmentShader->GetShaderModule(),
            .pName = "main",
        };

        std::vector<VkPipelineShaderStageCreateInfo> shaderStages = {
            vertexStage, fragmentStage};

        std::vector<VkVertexInputBindingDescription> bindingDescriptions;
        std::vector<VkVertexInputAttributeDescription> attributeDescriptions;

        for (size_t i = 0; i < info.vertexBufferDescriptions.size(); i++) {
            bindingDescriptions.push_back(
                info.vertexBufferDescriptions[i].GetBindingDescription());

            attributeDescriptions.insert(attributeDescriptions.end(),
                                         info.vertexBufferDescriptions[i]
                                             .GetAttributeDescriptions()
                                             .begin(),
                                         info.vertexBufferDescriptions[i]
                                             .GetAttributeDescriptions()
                                             .end());
        }

        VkPipelineVertexInputStateCreateInfo vertexInputState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount =
                static_cast<uint32_t>(bindingDescriptions.size()),
            .pVertexBindingDescriptions = bindingDescriptions.data(),
            .vertexAttributeDescriptionCount =
                static_cast<uint32_t>(attributeDescriptions.size()),
            .pVertexAttributeDescriptions = attributeDescriptions.data(),
        };

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{
            .sType =
                VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = info.topology,
            .primitiveRestartEnable = VK_FALSE,
        };

        VkPipelineViewportStateCreateInfo viewportState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .scissorCount = 1,
        };

        VkPipelineRasterizationStateCreateInfo rasterizer{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .depthClampEnable = VK_FALSE,
            .rasterizerDiscardEnable = VK_FALSE,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = VK_CULL_MODE_NONE,
            .frontFace = VK_FRONT_FACE_CLOCKWISE,
            .depthBiasEnable = VK_FALSE,
            .lineWidth = 1.0f,
        };

        VkPipelineMultisampleStateCreateInfo multisampling{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
            .sampleShadingEnable = VK_FALSE,
        };

        VkPipelineColorBlendAttachmentState colorBlendAttachment{
            .blendEnable = VK_TRUE, // Enable blending
            .srcColorBlendFactor =
                VK_BLEND_FACTOR_SRC_ALPHA, // Source blend factor
            .dstColorBlendFactor =
                VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, // Destination blend factor
            .colorBlendOp =
                VK_BLEND_OP_ADD, // Blend operation (equivalent to addition)
            .srcAlphaBlendFactor =
                VK_BLEND_FACTOR_SRC_ALPHA, // Alpha source blend factor
            .dstAlphaBlendFactor =
                VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, // Alpha destination blend
                                                     // factor
            .alphaBlendOp = VK_BLEND_OP_ADD,         // Alpha blend operation
            .colorWriteMask =
                VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                VK_COLOR_COMPONENT_B_BIT |
                VK_COLOR_COMPONENT_A_BIT, // Write all RGBA components
        };

        VkPipelineColorBlendStateCreateInfo colorBlending{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .logicOpEnable = VK_FALSE,
            .logicOp = VK_LOGIC_OP_COPY,
            .attachmentCount = 1,
            .pAttachments = &colorBlendAttachment,
            .blendConstants = {0.0f, 0.0f, 0.0f, 0.0f},
        };

        std::vector<VkDynamicState> dynamicStates = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR,
        };

        VkPipelineDynamicStateCreateInfo dynamicState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
            .pDynamicStates = dynamicStates.data(),
        };

        VkPipelineRenderingCreateInfoKHR dynamicInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
            .colorAttachmentCount = 1,
            .pColorAttachmentFormats = &info.colorAttachmentFormat,
        };

        dynamicInfo.depthAttachmentFormat =
            VulkanUtils::FindDepthFormat(context->physicalDevice);

        VkPipelineDepthStencilStateCreateInfo depthStencil{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
            .depthTestEnable = VK_TRUE,
            .depthWriteEnable = VK_TRUE,
            .depthCompareOp = VK_COMPARE_OP_GREATER,
            .depthBoundsTestEnable = VK_FALSE,
            .stencilTestEnable = VK_FALSE,
        };

        VkGraphicsPipelineCreateInfo pipelineInfo{
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = &dynamicInfo,
            .stageCount = static_cast<uint32_t>(shaderStages.size()),
            .pStages = shaderStages.data(),
            .pVertexInputState = &vertexInputState,
            .pInputAssemblyState = &inputAssembly,
            .pViewportState = &viewportState,
            .pRasterizationState = &rasterizer,
            .pMultisampleState = &multisampling,
            .pDepthStencilState = &depthStencil,
            .pColorBlendState = &colorBlending,
            .pDynamicState = &dynamicState,
            .layout = m_PipelineLayout,
            .renderPass = VK_NULL_HANDLE,
            .subpass = 0,
            .basePipelineHandle = VK_NULL_HANDLE,
        };

        if (vkCreateGraphicsPipelines(context->device, VK_NULL_HANDLE, 1,
                                      &pipelineInfo, nullptr,
                                      &m_Pipeline) != VK_SUCCESS) {
            SendMessageToCallback({.type = MessageType::Error,
                                   .msg = "Failed to create pipeline."});
        }
    }

    Pipeline::~Pipeline()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto pipelineLayout = m_PipelineLayout;
            auto pipeline = m_Pipeline;

            m_DeferredResourceManager->EnqueueDeferredDestruction([=]() {
                vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
                vkDestroyPipeline(device, pipeline, nullptr);
            });
        }
    }
} // namespace Vortex
