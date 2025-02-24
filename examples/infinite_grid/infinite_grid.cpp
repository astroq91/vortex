#define GLFW_INCLUDE_VULKAN
#include "Vortex/Core/Renderer.h"
#include <Vortex/Vortex.h>
#include <cstring>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

using namespace Vortex;

constexpr uint32_t windowWidth = 1280;
constexpr uint32_t windowHeight = 720;

struct WindowData {
    bool framebufferResized = false;
    int width;
    int height;
} windowData;

struct Camera {
    alignas(16) glm::mat4 viewProj;
    alignas(16) glm::vec3 pos;
};

void MessageHandler(const Message& message);
void ErrorCallback(int error, const char* description);
void RecreateSwapChain(const std::unique_ptr<Renderer>& renderer,
                       GLFWwindow* window);

int main(void)
{
    // -------- SETUP -------- //

    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW." << std::endl;
    }

    glfwSetErrorCallback(ErrorCallback);

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    GLFWwindow* window =
        glfwCreateWindow(windowWidth, windowHeight, "Window", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        std::cerr << "Could not create GLFW window." << std::endl;
    }

    windowData.width = windowWidth;
    windowData.height = windowHeight;

    VkInstance instance;
    VulkanUtils::CreateInstance(true, {"Vortex", "Vortex"}, instance);

    VkSurfaceKHR surface;
    if (glfwCreateWindowSurface(instance, window, nullptr, &surface) !=
        VK_SUCCESS) {
        std::cerr << "Failed to create window surface." << std::endl;
    }

    std::unique_ptr<Renderer> renderer = Renderer::Create({
        .instance = std::move(instance),
        .surface = std::move(surface),
        .messageCallback = MessageHandler,
        .maxFramesInFlight = 2,
        .width = windowWidth,
        .height = windowHeight,
    });

    glfwSetWindowUserPointer(window, &windowData);

    glfwSetFramebufferSizeCallback(
        window, [](GLFWwindow* window, int width, int height) {
            WindowData* data =
                static_cast<WindowData*>(glfwGetWindowUserPointer(window));

            data->framebufferResized = true;
            data->width = width;
            data->height = height;
        });

    // ---------- LOGIC ---------- //
    auto uniformBuffer = renderer->CreateBuffer({
        .size = sizeof(Camera),
        .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        .mapMemory = true,
    });

    auto descriptorPool = renderer->CreateDescriptorPool(
        1, {
               VkDescriptorPoolSize{
                   .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                   .descriptorCount = 1,
               },
           });
    auto descriptorSetLayout = renderer->CreateDescriptorSetLayout({
        DescriptorSetLayoutBinding{
            .binding = 0,
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .descriptorCount = 1,
        },
    });
    auto descriptorSet = renderer->CreateDescriptorSet(
        descriptorPool, descriptorSetLayout,
        {
            DescriptorInfo{
                .binding = 0,
                .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .classification = DescriptorClass::Buffer,
                .buffer = uniformBuffer,
            },
        });

    auto vertexShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/infinite_grid.vert");
    auto fragmentShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/infinite_grid.frag");

    auto pipeline = renderer->CreatePipeline({
        .colorAttachmentFormat = VK_FORMAT_B8G8R8A8_SRGB,
        .vertexShader = vertexShader,
        .fragmentShader = fragmentShader,
        .descriptorSetLayouts = {descriptorSetLayout},
    });

    glm::vec3 cameraPos(0.0f, 0.5f, 0.0f);     // Camera position in world space
    glm::vec3 cameraTarget(0.0f, 0.0f, -2.0f); // Where the camera is looking at
    glm::vec3 upDirection(0.0f, 1.0f, 0.0f);   // Up direction for the camera

    // Create the view matrix
    glm::mat4 viewMatrix = glm::lookAt(cameraPos, cameraTarget, upDirection);

    float fov = glm::radians(90.0f); // Field of view in radians
    float aspectRatio =
        (float)windowData.width /
        (float)windowData.height; // Aspect ratio (width / height)
    float nearPlane = 0.1f;       // Near clipping plane
    float farPlane = 100.0f;      // Far clipping plane

    // Create the projection matrix
    glm::mat4 projectionMatrix =
        glm::perspective(fov, aspectRatio, nearPlane, farPlane);

    projectionMatrix[1][1] *= -1;

    Camera cam = {.viewProj = projectionMatrix * viewMatrix, .pos = cameraPos};

    std::memcpy(uniformBuffer->GetMappedMemory(), &cam, sizeof(Camera));

    while (!glfwWindowShouldClose(window)) {
        renderer->BeginFrame();
        {
            renderer->BeginRendering({
                .colorLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .colorStoreOp = VK_ATTACHMENT_STORE_OP_STORE,
                .colorClearValue = {1.0f, 1.0f, 1.0f, 1.0f},
            });
            vkCmdBindPipeline(renderer->GetCommandBuffer()->GetCommandBuffer(),
                              VK_PIPELINE_BIND_POINT_GRAPHICS,
                              pipeline->GetPipeline());

            vkCmdBindDescriptorSets(
                renderer->GetCommandBuffer()->GetCommandBuffer(),
                VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->GetLayout(), 0, 1,
                &descriptorSet->GetVkSet(), 0, nullptr);

            vkCmdDraw(renderer->GetCommandBuffer()->GetCommandBuffer(), 6, 1, 0,
                      0);
            renderer->EndRendering();
        }
        renderer->EndFrame();

        glfwPollEvents();

        if (windowData.framebufferResized ||
            renderer->ShouldRecreateSwapChain()) {
            RecreateSwapChain(renderer, window);
        }
    }
    renderer->WaitForDevice();
    return 0;
}

void MessageHandler(const Message& message)
{
    switch (message.type) {
    case Vortex::MessageType::Info:
        std::cout << "[Vortex Info] ";
        break;
    case Vortex::MessageType::Warn:
        std::cout << "[Vortex Warn] ";
        break;
    case Vortex::MessageType::Error:
        std::cerr << "[Vortex Error] ";
        break;
    default:
        std::cout << "[Vortex Info] ";
    }
    std::cout << message.msg << std::endl;
}

void ErrorCallback(int error, const char* description) {}
void RecreateSwapChain(const std::unique_ptr<Renderer>& renderer,
                       GLFWwindow* window)
{
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }

    renderer->RecreateSwapChain(width, height);

    windowData.framebufferResized = false;
}
