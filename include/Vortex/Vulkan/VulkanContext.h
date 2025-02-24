#pragma once

#include <Vortex/Vulkan/VulkanUtils.h>
#include <vulkan/vulkan.h>

namespace Vortex {

    struct VulkanContext {
        VkInstance instance;
        VkDevice device;
        VkPhysicalDevice physicalDevice;
        VkSurfaceKHR surface;

        VkDebugUtilsMessengerEXT debugMessenger;

        VkQueue graphicsQueue;
        VkQueue presentQueue;

        VkCommandPool commandPool;
        VkCommandBuffer currentCommandBuffer;

        Message Init(VkInstance instance, VkSurfaceKHR surface);

        ~VulkanContext()
        {
            if (initialized) {
                VulkanUtils::DestroyDebugMessenger(instance, debugMessenger,
                                                   nullptr);

                vkDestroyCommandPool(device, commandPool, nullptr);
                vkDestroySurfaceKHR(instance, surface, nullptr);
                vkDestroyDevice(device, nullptr);
                vkDestroyInstance(instance, nullptr);
            }
        }

    private:
        bool initialized = false;
    };
} // namespace Vortex
