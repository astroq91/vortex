#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <optional>
#include <string>
#include <vector>

#include <Vortex/Core/Message.h>

#include <vulkan/vulkan.h>

struct QueueFamilyIndices;
struct SwapChainSupportDetails;

namespace Vortex {
    struct VulkanInstanceProps {
        VulkanInstanceProps(const std::string& appName,
                            const std::string& engineName)
            : appName(appName), engineName(engineName)
        {
        }

        std::string appName = "Vortex";
        std::string engineName = "Vortex";
    };

    struct SwapChainSupportDetails {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;

        bool isComplete()
        {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    struct TransitionImageLayoutSpec {
        VkImage image;
        VkFormat format;
        VkImageLayout oldLayout;
        VkImageLayout newLayout;

        VkAccessFlags srcAccessMask;
        VkAccessFlags dstAccessMask;

        VkPipelineStageFlags srcStageMask;
        VkPipelineStageFlags dstStageMask;

        VkCommandBuffer commandBuffer;
    };

    class VulkanUtils {
    public:
        /**
         * \brief Set the message callback
         * \param callback The callback
         */
        static void SetMessageCallback(const MessageCallback& callback);

        static void CreateInstance(bool useValidationLayers,
                                   const VulkanInstanceProps& props,
                                   VkInstance& instance);
        static void CreateSurface(VkInstance instance, VkSurfaceKHR& surface);
        static void
        CreateLogicalDevice(bool useValidationLayers, VkSurfaceKHR surface,
                            VkPhysicalDevice physicalDevice, VkDevice& device,
                            VkQueue& graphicsQueue, VkQueue& presentQueue);
        static void CreateCommandPool(VkDevice device,
                                      VkPhysicalDevice physicalDevice,
                                      VkSurfaceKHR surface,
                                      VkCommandPool& commandPool);

        static void CreateSemaphores(VkDevice device, size_t count,
                                     std::vector<VkSemaphore>& semaphores);
        static void CreateFences(VkDevice device, size_t count,
                                 std::vector<VkFence>& fences);

        /**
         * \brief Copy a src buffer to a dst buffer.
         * \param srcBuffer
         * \param dstBuffer
         * \param size
         * \param device
         * \param commandPool
         * \param queue
         * \param srcAccessMask
         * \param dstAccessMask
         * \param srcStageMask
         * \param dstStageMask
         * \param commandBuffer Optional command buffer. Use this if one is
         * already recording.
         */
        static void CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer,
                               VkDeviceSize size, VkDevice device,
                               VkCommandPool commandPool, VkQueue queue,
                               VkAccessFlags srcAccessMask,
                               VkAccessFlags dstAccessMask,
                               VkPipelineStageFlags srcStageMask,
                               VkPipelineStageFlags dstStageMask,
                               VkCommandBuffer commandBuffer = VK_NULL_HANDLE);

        static VkCommandBuffer
        BeginSingleTimeCommands(VkDevice device, VkCommandPool commandPool);
        static void EndSingleTimeCommands(VkCommandBuffer commandBuffer,
                                          VkDevice device,
                                          VkCommandPool commandPool,
                                          VkQueue queue);

        static uint32_t FindMemoryType(uint32_t typeFilter,
                                       VkMemoryPropertyFlags properties,
                                       VkPhysicalDevice physicalDevice);

        static std::vector<const char*>
        GetRequiredExtensions(bool useValidationLayers);
        static bool CheckValidationLayerSupport();
        static QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device,
                                                    VkSurfaceKHR surface);

        static void PickPhysicalDevice(VkInstance instance,
                                       VkSurfaceKHR surface,
                                       VkPhysicalDevice& physicalDevice);
        static bool IsDeviceSuitable(VkPhysicalDevice device,
                                     VkSurfaceKHR surface);
        static bool CheckDeviceExtensionSupport(VkPhysicalDevice device);

        static void
        SetupDebugMessenger(VkInstance instance,
                            VkDebugUtilsMessengerEXT& debugMessenger);
        static void PopulateDebugMessengerCreateInfo(
            VkDebugUtilsMessengerCreateInfoEXT& createInfo);
        static void
        DestroyDebugMessenger(VkInstance instance,
                              VkDebugUtilsMessengerEXT debugMessenger,
                              const VkAllocationCallbacks* pAllocator);

        static VkSurfaceFormatKHR ChooseSwapSurfaceFormat(
            const std::vector<VkSurfaceFormatKHR>& availableFormats);
        static VkPresentModeKHR ChooseSwapPresentMode(
            const std::vector<VkPresentModeKHR>& availablePresentModes);
        static VkExtent2D
        ChooseSwapExtent(uint32_t width, uint32_t height,
                         const VkSurfaceCapabilitiesKHR& capabilities);
        static SwapChainSupportDetails
        QuerySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);

        static VkFormat FindSupportedFormat(
            VkPhysicalDevice device, const std::vector<VkFormat>& candidates,
            VkImageTiling tiling, VkFormatFeatureFlags features);

        static VkFormat FindDepthFormat(VkPhysicalDevice device);
        static bool HasStencilComponent(VkFormat format);

        static void CopyBufferToImage(VkCommandBuffer commandBuffer,
                                      VkBuffer buffer, VkImage image,
                                      uint32_t width, uint32_t height);
        static void CopyImageToBuffer(VkCommandBuffer commandBuffer,
                                      VkImage image, uint32_t width,
                                      uint32_t height,
                                      VkImageLayout imageLayout,
                                      VkBuffer buffer);
        static void
        TransitionImageLayout(const TransitionImageLayoutSpec& spec);

        static void CmdBeginRenderingKHR(VkInstance instance,
                                         VkCommandBuffer commandBuffer,
                                         VkRenderingInfoKHR* renderInfo);
        static void CmdEndRenderingKHR(VkInstance instance,
                                       VkCommandBuffer commandBuffer);
    };
} // namespace Vortex
