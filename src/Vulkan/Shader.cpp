#include <Vortex/Core/Logging.h>
#include <Vortex/Vulkan/Shader.h>
#include <format>
#include <fstream>

namespace Vortex {
    Shader::Shader(VulkanContext* context,
                   DeferredResourceManager* deferredResourceManager,
                   const std::string& path)
    {
        m_VulkanContext = context;
        m_DeferredResourceManager = deferredResourceManager;
        m_IsInitialized = true;

        std::ifstream file(path, std::ios::ate | std::ios::binary);

        if (file.fail()) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = std::format("Shader: Failed to open file {}", path)});
        }

        size_t fileSize = (size_t)file.tellg();
        std::vector<char> src(fileSize);

        file.seekg(0);
        file.read(src.data(), fileSize);

        file.close();

        VkShaderModuleCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = fileSize,
            .pCode = reinterpret_cast<const uint32_t*>(src.data()),
        };

        if (vkCreateShaderModule(context->device, &createInfo, nullptr,
                                 &m_ShaderModule) != VK_SUCCESS) {
            SendMessageToCallback(
                {.type = MessageType::Error,
                 .msg = std::format(
                     "Shader: Failed to create shader module for file [{}].",
                     path)});
        }
    }

    Shader::~Shader()
    {
        if (m_IsInitialized) {
            auto device = m_VulkanContext->device;
            auto shaderModule = m_ShaderModule;

            m_DeferredResourceManager->EnqueueDeferredDestruction([=]() {
                vkDestroyShaderModule(device, shaderModule, nullptr);
            });
        }
    }
} // namespace Vortex
