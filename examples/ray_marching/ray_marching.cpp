#define GLFW_INCLUDE_VULKAN
#include <Vortex/Vortex.h>
#include <chrono>
#include <glm/glm.hpp>
#include <iostream>
#include <vulkan/vulkan.h>

using namespace Vortex;

constexpr uint32_t windowWidth = 1280;
constexpr uint32_t windowHeight = 720;

struct WindowData {
    bool framebufferResized = false;
    int width;
    int height;
} windowData;

struct PushConstant {
    alignas(8) glm::vec2 resolution;
    alignas(4) float time;
};

struct Vertex {
    alignas(8) glm::vec2 position;
};

const std::vector<Vertex> vertices = {
    {{-1.0f, -1.0f}}, {{1.0f, 1.0f}},  {{-1.0f, 1.0f}},
    {{-1.0f, -1.0f}}, {{1.0f, -1.0f}}, {{1.0f, 1.0f}},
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

    auto vertexShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/ray_marching.vert");
    auto fragmentShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/ray_marching.frag");

    VertexBufferDescription vbd(VertexInputRate::Vertex, 0,
                                {
                                    VertexAttribute{
                                        .format = VertexAttributeFormat::FLOAT2,
                                        .location = 0,
                                    },
                                });

    auto vertexBuffer = renderer->CreateVertexBuffer(
        (void*)vertices.data(), sizeof(Vertex) * vertices.size());

    auto pipeline = renderer->CreatePipeline({
        .colorAttachmentFormat = VK_FORMAT_B8G8R8A8_SRGB,
        .vertexShader = vertexShader,
        .fragmentShader = fragmentShader,
        .vertexBufferDescriptions = {vbd},
        .pushConstantRanges =
            {
                VkPushConstantRange{
                    .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                    .offset = 0,
                    .size = sizeof(PushConstant),
                },
            },
    });

    auto startTime = std::chrono::high_resolution_clock::now();

    while (!glfwWindowShouldClose(window)) {
        renderer->BeginFrame();
        {
            renderer->BeginRendering({
                .colorLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .colorStoreOp = VK_ATTACHMENT_STORE_OP_STORE,
            });
            vkCmdBindPipeline(renderer->GetCommandBuffer()->GetCommandBuffer(),
                              VK_PIPELINE_BIND_POINT_GRAPHICS,
                              pipeline->GetPipeline());
            VkDeviceSize offsets[] = {0};
            vkCmdBindVertexBuffers(
                renderer->GetCommandBuffer()->GetCommandBuffer(), 0, 1,
                &vertexBuffer->GetVkBuffer(), offsets);

            float timeSinceStart =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::high_resolution_clock::now() - startTime)
                    .count() /
                1000.f;

            PushConstant pushConstant{
                .resolution = {windowData.width, windowData.height},
                .time = timeSinceStart,
            };
            vkCmdPushConstants(renderer->GetCommandBuffer()->GetCommandBuffer(),
                               pipeline->GetLayout(),
                               VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                               sizeof(PushConstant), &pushConstant);

            vkCmdDraw(renderer->GetCommandBuffer()->GetCommandBuffer(),
                      static_cast<uint32_t>(vertices.size()), 1, 0, 0);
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
