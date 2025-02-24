// Created by asto on 4/23/24.
#define STB_IMAGE_IMPLEMENTATION
#define GLFW_INCLUDE_VULKAN
#include <Vortex/Core/Logging.h>
#include <Vortex/Vortex.h>
#include <cstdio>
#include <cstring>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <stb_image.h>
#include <vulkan/vulkan.h>

constexpr uint32_t windowWidth = 1280;
constexpr uint32_t windowHeight = 720;

struct Vertex {
    alignas(16) glm::vec3 position;
    alignas(8) glm::vec2 texCoord;
};
struct Uniform {
    alignas(16) glm::vec4 color;
    alignas(16) glm::mat4 mvp;
};
struct WindowData {
    bool framebufferResized = false;
    int width;
    int height;
} windowData;

const std::vector<Vertex> vertices = {
    // Front
    {{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}}, // Bottom Left
    {{-0.5f, 0.5f, 0.5f}, {0.0f, 1.0f}},  // Top Left
    {{0.5f, 0.5f, 0.5f}, {1.0f, 1.0f}},   // Top Right
    {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},  // Bottom Right

    // Back
    {{0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},  // Bottom Left
    {{0.5f, 0.5f, -0.5f}, {0.0f, 1.0f}},   // Top Left
    {{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},  // Top Right
    {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // Bottom Right

    // Right
    {{0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},  // Bottom Left
    {{0.5f, 0.5f, 0.5f}, {0.0f, 1.0f}},   // Top Left
    {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},  // Top Right
    {{0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // Bottom Right

    // Left
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // Bottom Left
    {{-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f}},  // Top Left
    {{-0.5f, 0.5f, 0.5f}, {1.0f, 1.0f}},   // Top Right
    {{-0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},  // Bottom Right

    // Top
    {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f}},  // Bottom Left
    {{0.5f, 0.5f, 0.5f}, {0.0f, 1.0f}},   // Top Left
    {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},  // Top Right
    {{-0.5f, 0.5f, -0.5f}, {1.0f, 0.0f}}, // Bottom Right

    // Bottom
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // Bottom Left
    {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},  // Top Left
    {{0.5f, -0.5f, 0.5f}, {1.0f, 1.0f}},   // Top Right
    {{-0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},  // Bottom Right

};

const std::vector<uint32_t> indices = {
    // Front
    0, 2, 1, // First triangle
    0, 3, 2, // Second triangle

    // Back
    4, 6, 5, // First triangle
    4, 7, 6, // Second triangle

    // Right
    8, 10, 9,  // First triangle
    8, 11, 10, // Second triangle

    // Left
    12, 14, 13, // First triangle
    12, 15, 14, // Second triangle

    // Up
    16, 18, 17, // First triangle
    16, 19, 18, // Second triangle

    // Down
    20, 22, 21, // First triangle
    20, 23, 22, // Second triangle

};

void MessageCallback(const Vortex::Message& message);
void ErrorCallback(int error, const char* description);

void RecreateSwapChain(const std::unique_ptr<Vortex::Renderer>& renderer,
                       GLFWwindow* window);

std::shared_ptr<Vortex::Image>
CreateTexture(const std::unique_ptr<Vortex::Renderer>& renderer,
              const std::string& path);

int main()
{
    if (!glfwInit()) {
        std::cout << "Failed to init GLFW." << std::endl;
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
    Vortex::VulkanUtils::CreateInstance(true, {"Vortex", "Vortex"}, instance);

    VkSurfaceKHR surface;
    if (glfwCreateWindowSurface(instance, window, nullptr, &surface) !=
        VK_SUCCESS) {
        std::cout << "Failed to create window surface." << std::endl;
    }

    std::unique_ptr<Vortex::Renderer> renderer = Vortex::Renderer::Create({
        .instance = std::move(instance),
        .surface = std::move(surface),
        .messageCallback = MessageCallback,
        .maxFramesInFlight = 2,
        .width = windowWidth,
        .height = windowHeight,
    });

    std::shared_ptr<Vortex::Shader> vertexShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/spinning_cube.vert");

    std::shared_ptr<Vortex::Shader> fragmentShader =
        renderer->CreateShader(RESOURCES_PATH "shaders/bin/spinning_cube.frag");

    std::shared_ptr<Vortex::Image> texture =
        CreateTexture(renderer, RESOURCES_PATH "textures/container.jpg");

    std::shared_ptr<Vortex::Sampler> sampler = renderer->CreateSampler({});

    Vortex::VertexBufferDescription vbd(
        Vortex::VertexInputRate::Vertex, 0,
        {
            Vortex::VertexAttribute{
                .format = Vortex::VertexAttributeFormat::FLOAT3,
                .location = 0,
            },
            Vortex::VertexAttribute{
                .format = Vortex::VertexAttributeFormat::FLOAT2,
                .location = 1,
            },
        });

    // The layout for the desc set
    auto descriptorSetLayoutMvp = renderer->CreateDescriptorSetLayout({
        Vortex::DescriptorSetLayoutBinding{
            .binding = 0,
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .descriptorCount = 1,
        },
    });
    auto descriptorSetLayoutTexture = renderer->CreateDescriptorSetLayout({
        Vortex::DescriptorSetLayoutBinding{
            .binding = 0,
            .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .descriptorCount = 1,
        },
    });

    std::shared_ptr<Vortex::Pipeline> pipeline = renderer->CreatePipeline({
        .colorAttachmentFormat = VK_FORMAT_B8G8R8A8_SRGB,
        .vertexShader = vertexShader,
        .fragmentShader = fragmentShader,
        .vertexBufferDescriptions = {vbd},
        .descriptorSetLayouts = {descriptorSetLayoutMvp,
                                 descriptorSetLayoutTexture},
    });

    std::shared_ptr<Vortex::VertexBuffer> vertexBuffer =
        renderer->CreateVertexBuffer((void*)vertices.data(),
                                     vertices.size() * sizeof(Vertex));

    std::shared_ptr<Vortex::IndexBuffer> indexBuffer =
        renderer->CreateIndexBuffer((void*)indices.data(),
                                    indices.size() * sizeof(uint32_t),
                                    indices.size());

    // Create the buffer itself
    auto uniformBuffer = renderer->CreateBuffer({
        .size = sizeof(Uniform),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
                 VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        .mapMemory = true,
    });

    glm::mat4 model = glm::mat4(1.0f);

    glm::vec3 cameraPos(0.0f, 0.0f, 10.0f);   // Camera position in world space
    glm::vec3 cameraTarget(0.0f, 0.0f, 0.0f); // Where the camera is looking at
    glm::vec3 upDirection(0.0f, 1.0f, 0.0f);  // Up direction for the camera

    // Create the view matrix
    glm::mat4 viewMatrix = glm::lookAt(cameraPos, cameraTarget, upDirection);

    float fov = glm::radians(45.0f); // Field of view in radians
    float aspectRatio =
        (float)windowData.width /
        (float)windowData.height; // Aspect ratio (width / height)
    float nearPlane = 0.1f;       // Near clipping plane
    float farPlane = 100.0f;      // Far clipping plane

    // Create the projection matrix
    glm::mat4 projectionMatrix =
        glm::perspective(fov, aspectRatio, nearPlane, farPlane);

    // And copy the data into the buffer
    Uniform uniform = {.color = {1.0f, 0.0f, 0.0f, 1.0f},
                       .mvp = projectionMatrix * viewMatrix * model};
    std::memcpy(uniformBuffer->GetMappedMemory(), &uniform, sizeof(Uniform));

    // Create the pool used to allocate descriptor sets
    // Contains how many sets we can allocate, and how many of each descriptor
    // type we can allocate
    auto descriptorPool = renderer->CreateDescriptorPool(
        2, {
               VkDescriptorPoolSize{
                   .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                   .descriptorCount = 1,
               },
               VkDescriptorPoolSize{
                   .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                   .descriptorCount = 1,
               },
           });

    // Now create the descriptor set
    auto descriptorSetMvp = renderer->CreateDescriptorSet(
        descriptorPool, descriptorSetLayoutMvp,
        {
            Vortex::DescriptorInfo{
                .binding = 0,
                .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .classification = Vortex::DescriptorClass::Buffer,
                .buffer = uniformBuffer,
                .descriptorCount = 1,
            },
        });
    auto descriptorSetTexture = renderer->CreateDescriptorSet(
        descriptorPool, descriptorSetLayoutTexture,
        {
            Vortex::DescriptorInfo{
                .binding = 0,
                .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .classification = Vortex::DescriptorClass::Image,
                .imageView = texture->GetVkImageView(),
                .sampler = sampler->GetVkSampler(),
                .descriptorCount = 1,
            },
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

    float rotation = 0.02f;

    while (!glfwWindowShouldClose(window)) {
        // This also starts recording with a global command buffer.
        renderer->BeginFrame();
        {
            float fov = glm::radians(45.0f); // Field of view in radians
            float aspectRatio =
                (float)windowData.width /
                (float)windowData.height; // Aspect ratio (width / height)
            float nearPlane = 0.1f;       // Near clipping plane
            float farPlane = 100.0f;      // Far clipping plane

            glm::mat4 projectionMatrix =
                glm::perspective(fov, aspectRatio, nearPlane, farPlane);

            model = glm::rotate(model, glm::radians(rotation),
                                glm::vec3(0.0f, 1.0f, 0.0f));

            Uniform uniform = {.color = {1.0f, 0.0f, 0.0f, 1.0f},
                               .mvp = projectionMatrix * viewMatrix * model};
            std::memcpy(uniformBuffer->GetMappedMemory(), &uniform,
                        sizeof(Uniform));

            // This is uses dynamic rendering. Inside here you can give vk
            // commands.
            renderer->BeginRendering(
                {.colorLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                 .colorClearValue = {0, 1, 0, 1}});
            {
                vkCmdBindPipeline(
                    renderer->GetCommandBuffer()->GetCommandBuffer(),
                    VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->GetPipeline());

                VkDeviceSize offsets[] = {0};

                vkCmdBindVertexBuffers(
                    renderer->GetCommandBuffer()->GetCommandBuffer(), 0, 1,
                    &vertexBuffer->GetVkBuffer(), offsets);

                vkCmdBindIndexBuffer(
                    renderer->GetCommandBuffer()->GetCommandBuffer(),
                    indexBuffer->GetVkBuffer(), 0, VK_INDEX_TYPE_UINT32);

                VkDescriptorSet sets[2] = {
                    descriptorSetMvp->GetVkSet(),
                    descriptorSetTexture->GetVkSet(),
                };

                vkCmdBindDescriptorSets(
                    renderer->GetCommandBuffer()->GetCommandBuffer(),
                    VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->GetLayout(), 0,
                    2, sets, 0, nullptr);

                vkCmdDrawIndexed(
                    renderer->GetCommandBuffer()->GetCommandBuffer(),
                    static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
            }
            renderer->EndRendering();
        }
        // The command buffer stops recording, and is submitted to the graphics
        // queue. The swap chain image is then presented.
        renderer->EndFrame();

        glfwPollEvents();

        if (windowData.framebufferResized ||
            renderer->ShouldRecreateSwapChain()) {
            RecreateSwapChain(renderer, window);
        }
    }

    // This is needed to wait for the resources still in use by the command
    // buffers.
    renderer->WaitForDevice();

    return 0;
}

void MessageCallback(const Vortex::Message& message)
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
void RecreateSwapChain(const std::unique_ptr<Vortex::Renderer>& renderer,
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

std::shared_ptr<Vortex::Image>
CreateTexture(const std::unique_ptr<Vortex::Renderer>& renderer,
              const std::string& path)
{
    int width, height, channels;
    stbi_uc* pixels =
        stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);

    size_t size = width * height * 4;
    auto image = renderer->CreateImage({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
    });

    auto stagingBuffer = renderer->CreateBuffer({
        .size = static_cast<VkDeviceSize>(size),
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        .mapMemory = true,
    });
    memcpy(stagingBuffer->GetMappedMemory(), pixels, static_cast<size_t>(size));

    image->Transition(
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT);
    stagingBuffer->CopyToImage(image);
    image->Transition(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                      VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                      VK_PIPELINE_STAGE_TRANSFER_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

    return image;
}
