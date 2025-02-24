#include <Vortex/Vulkan/VulkanUtils.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <optional>
#include <set>
#include <vector>

static Vortex::MessageCallback s_MessageCallback;

const std::vector<const char*> validationLayers{"VK_LAYER_KHRONOS_validation"};

const std::vector<const char*> instanceExtensions{"VK_KHR_xcb_surface"};

const std::vector<const char*> deviceExtensions{
    VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
    VK_KHR_DEPTH_STENCIL_RESOLVE_EXTENSION_NAME,
    VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME,
    VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME};

VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData)
{
    switch (messageSeverity) {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        s_MessageCallback({.type = Vortex::MessageType::Info,
                           .msg = pCallbackData->pMessage});
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        s_MessageCallback({.type = Vortex::MessageType::Warn,
                           .msg = pCallbackData->pMessage});
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        s_MessageCallback({.type = Vortex::MessageType::Error,
                           .msg = pCallbackData->pMessage});
        break;
    default:
        s_MessageCallback({.type = Vortex::MessageType::Info,
                           .msg = pCallbackData->pMessage});
    }

    return VK_FALSE;
}

VkResult CreateDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger)
{
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) {
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    }
    else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

namespace Vortex {

    void VulkanUtils::SetMessageCallback(const MessageCallback& callback)
    {
        s_MessageCallback = callback;
    }

    void VulkanUtils::CreateInstance(bool useValidationLayers,
                                     const VulkanInstanceProps& props,
                                     VkInstance& instance)
    {
        if (useValidationLayers && !CheckValidationLayerSupport()) {
            s_MessageCallback(
                {.type = MessageType::Error,
                 .msg = "Validation layers requested, but not available!"});
            // Print error
        }

        VkApplicationInfo appInfo{
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = props.appName.c_str(),
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName = props.engineName.c_str(),
            .engineVersion = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion = VK_API_VERSION_1_2,
        };

        auto extensions = GetRequiredExtensions(useValidationLayers);

        VkInstanceCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pApplicationInfo = &appInfo,
            .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
            .ppEnabledExtensionNames = extensions.data(),
        };

        VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
        if (useValidationLayers) {
            createInfo.enabledLayerCount =
                static_cast<uint32_t>(validationLayers.size());
            createInfo.ppEnabledLayerNames = validationLayers.data();
        }
        else {
            createInfo.enabledLayerCount = 0;
            createInfo.pNext = nullptr;
        }

        if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to create instance."});
        }
    }

    void VulkanUtils::PopulateDebugMessengerCreateInfo(
        VkDebugUtilsMessengerCreateInfoEXT& createInfo)
    {
        createInfo = {
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
            .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
            .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,
            .pfnUserCallback = DebugCallback,
        };
    }

    void
    VulkanUtils::DestroyDebugMessenger(VkInstance instance,
                                       VkDebugUtilsMessengerEXT debugMessenger,
                                       const VkAllocationCallbacks* pAllocator)
    {
        auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func) {
            func(instance, debugMessenger, pAllocator);
        }
    }

    void
    VulkanUtils::SetupDebugMessenger(VkInstance instance,
                                     VkDebugUtilsMessengerEXT& debugMessenger)
    {
        VkDebugUtilsMessengerCreateInfoEXT createInfo;
        PopulateDebugMessengerCreateInfo(createInfo);

        if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr,
                                         &debugMessenger) != VK_SUCCESS) {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to create debug messenger."});
        }
    }

    void VulkanUtils::PickPhysicalDevice(VkInstance instance,
                                         VkSurfaceKHR surface,
                                         VkPhysicalDevice& physicalDevice)
    {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

        if (deviceCount == 0) {
            s_MessageCallback(
                {.type = MessageType::Error,
                 .msg = "Failed to find GPUs with Vulkan support."});
        }

        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

        for (const auto& device : devices) {
            if (IsDeviceSuitable(device, surface)) {
                physicalDevice = device;
                break;
            }
        }

        if (physicalDevice == VK_NULL_HANDLE) {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to find suitable GPU."});
        }
    }

    void VulkanUtils::CreateLogicalDevice(bool useValidationLayers,
                                          VkSurfaceKHR surface,
                                          VkPhysicalDevice physicalDevice,
                                          VkDevice& device,
                                          VkQueue& graphicsQueue,
                                          VkQueue& presentQueue)
    {

        QueueFamilyIndices indices = FindQueueFamilies(physicalDevice, surface);

        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        std::set<uint32_t> uniqueQueueFamilies = {
            indices.graphicsFamily.value(), indices.presentFamily.value()};

        float queuePriority = 1.0f;
        for (uint32_t queueFamily : uniqueQueueFamilies) {
            VkDeviceQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo.queueFamilyIndex = queueFamily;
            queueCreateInfo.queueCount = 1;
            queueCreateInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(queueCreateInfo);
        }

        // Vulkan 1.2 features

        VkPhysicalDeviceVulkan12Features vulkan12Features{};
        vulkan12Features.sType =
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        vulkan12Features.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
        vulkan12Features.descriptorIndexing = VK_TRUE;

        // Dynamic rendering
        VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRendering{};
        dynamicRendering.sType =
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
        dynamicRendering.pNext = &vulkan12Features;
        dynamicRendering.dynamicRendering = VK_TRUE;

        // Features
        VkPhysicalDeviceFeatures2 deviceFeatures2{};
        deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        deviceFeatures2.pNext = &dynamicRendering;
        deviceFeatures2.features.samplerAnisotropy = VK_TRUE;
        deviceFeatures2.features.shaderSampledImageArrayDynamicIndexing =
            VK_TRUE;

        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.pNext = &deviceFeatures2;

        createInfo.queueCreateInfoCount =
            static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();

        createInfo.pEnabledFeatures = nullptr;

        createInfo.enabledExtensionCount =
            static_cast<uint32_t>(deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();

        if (useValidationLayers) {
            createInfo.enabledLayerCount =
                static_cast<uint32_t>(validationLayers.size());
            createInfo.ppEnabledLayerNames = validationLayers.data();
        }
        else {
            createInfo.enabledLayerCount = 0;
        }

        if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &device) !=
            VK_SUCCESS) {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Faild to create logical device."});
        }

        vkGetDeviceQueue(device, indices.graphicsFamily.value(), 0,
                         &graphicsQueue);
        vkGetDeviceQueue(device, indices.presentFamily.value(), 0,
                         &presentQueue);
    }
    VkSurfaceFormatKHR VulkanUtils::ChooseSwapSurfaceFormat(
        const std::vector<VkSurfaceFormatKHR>& availableFormats)
    {
        for (const auto& availableFormat : availableFormats) {
            if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
                availableFormat.colorSpace ==
                    VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                return availableFormat;
            }
        }

        s_MessageCallback(
            {.type = MessageType::Warn,
             .msg = "Surface is not compatible with VK_FORMAT_B8G8R8A8_SRGB. "
                    "Picking the first available option."});

        return availableFormats[0];
    }

    VkPresentModeKHR VulkanUtils::ChooseSwapPresentMode(
        const std::vector<VkPresentModeKHR>& availablePresentModes)
    {
        for (const auto& availablePresentMode : availablePresentModes) {
            if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
                return availablePresentMode;
            }
        }

        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D
    VulkanUtils::ChooseSwapExtent(uint32_t width, uint32_t height,
                                  const VkSurfaceCapabilitiesKHR& capabilities)
    {
        if (capabilities.currentExtent.width !=
            std::numeric_limits<uint32_t>::max()) {
            return capabilities.currentExtent;
        }
        else {
            VkExtent2D actualExtent = {static_cast<uint32_t>(width),
                                       static_cast<uint32_t>(height)};

            actualExtent.width = std::clamp(actualExtent.width,
                                            capabilities.minImageExtent.width,
                                            capabilities.maxImageExtent.width);
            actualExtent.height = std::clamp(
                actualExtent.height, capabilities.minImageExtent.height,
                capabilities.maxImageExtent.height);

            return actualExtent;
        }
    }

    SwapChainSupportDetails
    VulkanUtils::QuerySwapChainSupport(VkPhysicalDevice device,
                                       VkSurfaceKHR surface)
    {
        SwapChainSupportDetails details;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                                  &details.capabilities);

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount,
                                             nullptr);

        if (formatCount != 0) {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount,
                                                 details.formats.data());
        }

        uint32_t presentModeCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                                  &presentModeCount, nullptr);

        if (presentModeCount != 0) {
            details.presentModes.resize(presentModeCount);
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                device, surface, &presentModeCount,
                details.presentModes.data());
        }

        return details;
    }

    VkFormat VulkanUtils::FindSupportedFormat(
        VkPhysicalDevice device, const std::vector<VkFormat>& candidates,
        VkImageTiling tiling, VkFormatFeatureFlags features)
    {
        for (VkFormat format : candidates) {
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(device, format, &props);

            if (tiling == VK_IMAGE_TILING_LINEAR &&
                (props.linearTilingFeatures & features) == features) {
                return format;
            }
            else if (tiling == VK_IMAGE_TILING_OPTIMAL &&
                     (props.optimalTilingFeatures & features) == features) {
                return format;
            }
        }
        s_MessageCallback({.type = MessageType::Error,
                           .msg = "Failed to find supported format."});
        return VK_FORMAT_R8_SINT;
    }

    VkFormat VulkanUtils::FindDepthFormat(VkPhysicalDevice device)
    {
        return FindSupportedFormat(
            device,
            {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT,
             VK_FORMAT_D24_UNORM_S8_UINT},
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
    }

    bool VulkanUtils::HasStencilComponent(VkFormat format)
    {
        return format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
               format == VK_FORMAT_D24_UNORM_S8_UINT;
    }

    bool VulkanUtils::IsDeviceSuitable(VkPhysicalDevice device,
                                       VkSurfaceKHR surface)
    {
        QueueFamilyIndices indices = FindQueueFamilies(device, surface);

        bool extensionsSupported = CheckDeviceExtensionSupport(device);

        bool swapChainAdequate = false;
        if (extensionsSupported) {
            SwapChainSupportDetails swapChainSupport =
                QuerySwapChainSupport(device, surface);
            swapChainAdequate = !swapChainSupport.formats.empty() &&
                                !swapChainSupport.presentModes.empty();
        }

        VkPhysicalDeviceFeatures supportedFeatures;
        vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

        VkPhysicalDeviceFeatures2 supportedFeatures2{};
        supportedFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        vkGetPhysicalDeviceFeatures2(device, &supportedFeatures2);

        return indices.isComplete() && extensionsSupported &&
               swapChainAdequate && supportedFeatures.samplerAnisotropy &&
               supportedFeatures2.features
                   .shaderSampledImageArrayDynamicIndexing;
    }

    bool VulkanUtils::CheckDeviceExtensionSupport(VkPhysicalDevice device)
    {
        uint32_t extensionCount;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                             nullptr);

        std::vector<VkExtensionProperties> availableExtensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                             availableExtensions.data());

        std::set<std::string> requiredExtensions(deviceExtensions.begin(),
                                                 deviceExtensions.end());

        for (const auto& extension : availableExtensions) {
            requiredExtensions.erase(extension.extensionName);
        }

        return requiredExtensions.empty();
    }

    QueueFamilyIndices VulkanUtils::FindQueueFamilies(VkPhysicalDevice device,
                                                      VkSurfaceKHR surface)
    {
        QueueFamilyIndices indices;

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                                 nullptr);

        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                                 queueFamilies.data());

        int i = 0;
        for (const auto& queueFamily : queueFamilies) {
            if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                indices.graphicsFamily = i;
            }

            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface,
                                                 &presentSupport);

            if (presentSupport) {
                indices.presentFamily = i;
            }

            if (indices.isComplete()) {
                break;
            }

            i++;
        }

        return indices;
    }

    std::vector<const char*>
    VulkanUtils::GetRequiredExtensions(bool useValidationLayers)
    {
        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions;
        glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        std::vector<const char*> extensions(
            glfwExtensions, glfwExtensions + glfwExtensionCount);

        if (useValidationLayers) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        extensions.insert(extensions.end(), instanceExtensions.begin(),
                          instanceExtensions.end());

        return extensions;
    }

    bool VulkanUtils::CheckValidationLayerSupport()
    {
        uint32_t layerCount;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

        std::vector<VkLayerProperties> availableLayers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

        for (const char* layerName : validationLayers) {
            bool layerFound = false;

            for (const auto& layerProperties : availableLayers) {
                if (strcmp(layerName, layerProperties.layerName) == 0) {
                    layerFound = true;
                    break;
                }
            }

            if (!layerFound) {
                return false;
            }
        }

        return true;
    }

    void VulkanUtils::CreateCommandPool(VkDevice device,
                                        VkPhysicalDevice physicalDevice,
                                        VkSurfaceKHR surface,
                                        VkCommandPool& commandPool)
    {
        QueueFamilyIndices queueFamilyIndices =
            FindQueueFamilies(physicalDevice, surface);

        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

        if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) !=
            VK_SUCCESS) {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to create command pool."});
        }
    }

    void VulkanUtils::CreateSemaphores(VkDevice device, size_t count,
                                       std::vector<VkSemaphore>& semaphores)
    {
        semaphores.resize(count);

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        for (size_t i = 0; i < count; i++) {
            /*
            if (vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr,
            &m_ImageAvailableSemaphores[i]) != VK_SUCCESS ||
                    vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr,
            &m_RenderFinishedSemaphores[i]) != VK_SUCCESS ||
                    vkCreateFence(m_Device, &fenceInfo, nullptr,
            &m_InFlightFences[i]) != VK_SUCCESS)
            {
                    HL_ERROR("Failed to create synchronization objects for a
            frame!");
            }
            */

            if (vkCreateSemaphore(device, &semaphoreInfo, nullptr,
                                  &semaphores[i]) != VK_SUCCESS) {
                s_MessageCallback({.type = MessageType::Error,
                                   .msg = "Failed to create semaphore."});
            }
        }
    }

    void VulkanUtils::CreateFences(VkDevice device, size_t count,
                                   std::vector<VkFence>& fences)
    {
        fences.resize(count);

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        for (size_t i = 0; i < count; i++) {
            if (vkCreateFence(device, &fenceInfo, nullptr, &fences[i]) !=
                VK_SUCCESS) {
                s_MessageCallback({.type = MessageType::Error,
                                   .msg = "Failed to create fence."});
            }
        }
    }

    void VulkanUtils::CopyBufferToImage(VkCommandBuffer commandBuffer,
                                        VkBuffer buffer, VkImage image,
                                        uint32_t width, uint32_t height)
    {
        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;

        region.imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };

        region.imageOffset = {0, 0, 0};
        region.imageExtent = {
            width,
            height,
            1,
        };

        vkCmdCopyBufferToImage(commandBuffer, buffer, image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                               &region);
    }

    void VulkanUtils::CopyImageToBuffer(VkCommandBuffer commandBuffer,
                                        VkImage image, uint32_t width,
                                        uint32_t height,
                                        VkImageLayout imageLayout,
                                        VkBuffer buffer)
    {
        VkBufferImageCopy region{};

        region.imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };

        region.imageOffset = {0, 0, 0};
        region.imageExtent = {.width = width, .height = height, .depth = 1};

        vkCmdCopyImageToBuffer(commandBuffer, image, imageLayout, buffer, 1,
                               &region);
    }

    void
    VulkanUtils::TransitionImageLayout(const TransitionImageLayoutSpec& spec)
    {
        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = spec.oldLayout;
        barrier.newLayout = spec.newLayout;

        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

        barrier.image = spec.image;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;

        if (spec.newLayout ==
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
            barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;

            if (VulkanUtils::HasStencilComponent(spec.format)) {
                barrier.subresourceRange.aspectMask |=
                    VK_IMAGE_ASPECT_STENCIL_BIT;
            }
        }
        else {
            barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        }

        barrier.srcAccessMask = spec.srcAccessMask;
        barrier.dstAccessMask = spec.dstAccessMask;

        vkCmdPipelineBarrier(spec.commandBuffer, spec.srcStageMask,
                             spec.dstStageMask, 0, 0, nullptr, 0, nullptr, 1,
                             &barrier);
    }

    VkCommandBuffer
    VulkanUtils::BeginSingleTimeCommands(VkDevice device,
                                         VkCommandPool commandPool)
    {
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandPool = commandPool;
        allocInfo.commandBufferCount = 1;

        VkCommandBuffer commandBuffer;
        vkAllocateCommandBuffers(device, &allocInfo,
                                 &commandBuffer); // Handle bad result?

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(commandBuffer, &beginInfo);

        return commandBuffer;
    }

    void VulkanUtils::EndSingleTimeCommands(VkCommandBuffer commandBuffer,
                                            VkDevice device,
                                            VkCommandPool commandPool,
                                            VkQueue queue) // Use graphics queue
    {
        vkEndCommandBuffer(commandBuffer);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;

        vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(queue);

        vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
    }

    void VulkanUtils::CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer,
                                 VkDeviceSize size, VkDevice device,
                                 VkCommandPool commandPool, VkQueue queue,
                                 VkAccessFlags srcAccessMask,
                                 VkAccessFlags dstAccessMask,
                                 VkPipelineStageFlags srcStageMask,
                                 VkPipelineStageFlags dstStageMask,
                                 VkCommandBuffer commandBuffer)
    {
        VkBufferCopy copyRegion{};
        copyRegion.size = size;

        vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

        VkBufferMemoryBarrier bufferMemoryBarrier = {};
        bufferMemoryBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        bufferMemoryBarrier.srcAccessMask = srcAccessMask;
        bufferMemoryBarrier.dstAccessMask = dstAccessMask;
        bufferMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        bufferMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        bufferMemoryBarrier.buffer = dstBuffer;
        // The buffer being accessed
        bufferMemoryBarrier.offset = 0; // Offset within the buffer
        bufferMemoryBarrier.size = copyRegion.size;
        // Size of the memory range within the buffer, VK_WHOLE_SIZE means the
        // entire buffer

        // Insert the barrier into the command buffer
        vkCmdPipelineBarrier(
            commandBuffer,
            srcStageMask, // Pipeline stages the operations occur in before the
                          // barrier
            dstStageMask, // Pipeline stages the operations will wait on this
                          // barrier
            0,            // Dependency flags
            0, nullptr,   // No memory barriers
            1, &bufferMemoryBarrier, // Buffer memory barrier count and pointer
            0, nullptr               // No image memory barriers
        );
    }

    uint32_t VulkanUtils::FindMemoryType(uint32_t typeFilter,
                                         VkMemoryPropertyFlags properties,
                                         VkPhysicalDevice physicalDevice)
    {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if (typeFilter & (1 << i) &&
                (memProperties.memoryTypes[i].propertyFlags & properties) ==
                    properties) {
                return i;
            }
        }
        s_MessageCallback({.type = MessageType::Error,
                           .msg = "Failed to find suitable memory type."});

        return 0;
    }

    void VulkanUtils::CmdBeginRenderingKHR(VkInstance instance,
                                           VkCommandBuffer commandBuffer,
                                           VkRenderingInfoKHR* renderInfo)
    {
        auto func = (PFN_vkCmdBeginRenderingKHR)vkGetInstanceProcAddr(
            instance, "vkCmdBeginRenderingKHR");
        if (func != nullptr) {
            func(commandBuffer, renderInfo);
        }
        else {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to load vkCmdBeginRenderingKHR"});
        }
    }

    void VulkanUtils::CmdEndRenderingKHR(VkInstance instance,
                                         VkCommandBuffer commandBuffer)
    {
        auto func = (PFN_vkCmdEndRenderingKHR)vkGetInstanceProcAddr(
            instance, "vkCmdEndRenderingKHR");
        if (func != nullptr) {
            func(commandBuffer);
        }
        else {
            s_MessageCallback({.type = MessageType::Error,
                               .msg = "Failed to load vkCmdEndRenderingKHR"});
        }
    }

    std::vector<char> ReadFile(const std::string& filename)
    {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            s_MessageCallback(
                {.type = MessageType::Error, .msg = "Failed to open file."});
        }

        size_t fileSize = (size_t)file.tellg();
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);

        file.close();

        return buffer;
    }

} // namespace Vortex
