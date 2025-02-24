#include <GLFW/glfw3.h>

#include <Vortex/Vulkan/VulkanContext.h>

namespace Vortex {
    Message VulkanContext::Init(VkInstance instance, VkSurfaceKHR surface)
    {
        this->instance = instance;
        this->surface = surface;

        VulkanUtils::SetupDebugMessenger(instance, debugMessenger);
        VulkanUtils::PickPhysicalDevice(instance, surface, physicalDevice);
        VulkanUtils::CreateLogicalDevice(true, surface, physicalDevice, device,
                                         graphicsQueue, presentQueue);
        VulkanUtils::CreateCommandPool(device, physicalDevice, surface,
                                       commandPool);

        initialized = true;
        currentCommandBuffer = VK_NULL_HANDLE;

        return {.type = MessageType::Info, .msg = "Created vulkan context."};
    }
} // namespace Vortex
