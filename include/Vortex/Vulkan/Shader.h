#pragma once

#include <Vortex/Vulkan/DeferredResourceManager.h>
#include <Vortex/Vulkan/VulkanContext.h>
#include <string>
#include <vulkan/vulkan.h>

namespace Vortex {
    class Shader {
    public:
        Shader(VulkanContext* context,
               DeferredResourceManager* deferredResourceManager,
               const std::string& path);

        ~Shader();

        const VkShaderModule& GetShaderModule() const { return m_ShaderModule; }

    private:
    private:
        VkShaderModule m_ShaderModule;

        // For destruction
        DeferredResourceManager* m_DeferredResourceManager;
        VulkanContext* m_VulkanContext;
        bool m_IsInitialized = false;
    };
} // namespace Vortex
