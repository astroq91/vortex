#pragma once

#include <vector>
#include <vulkan/vulkan.h>

namespace Vortex {
    enum class VertexAttributeFormat {
        FLOAT = VK_FORMAT_R32_SFLOAT,
        FLOAT2 = VK_FORMAT_R32G32_SFLOAT,
        FLOAT3 = VK_FORMAT_R32G32B32_SFLOAT,
        FLOAT4 = VK_FORMAT_R32G32B32A32_SFLOAT,
        INT32 = VK_FORMAT_R32_SINT,
        UINT32 = VK_FORMAT_R32_UINT,
    };

    struct VertexAttribute {
        VertexAttributeFormat format;
        uint32_t location;
    };

    enum class VertexInputRate {
        Vertex = VK_VERTEX_INPUT_RATE_VERTEX,
        Instance = VK_VERTEX_INPUT_RATE_INSTANCE,
    };

    inline uint32_t GetAttributeSize(const VertexAttribute& attribute)
    {
        switch (attribute.format) {
        case VertexAttributeFormat::FLOAT:
            return sizeof(float);
        case VertexAttributeFormat::FLOAT2:
            return 2 * sizeof(float);
        case VertexAttributeFormat::FLOAT3:
            return 3 * sizeof(float);
        case VertexAttributeFormat::FLOAT4:
            return 4 * sizeof(float);
        case VertexAttributeFormat::INT32:
            return sizeof(int32_t);
        case VertexAttributeFormat::UINT32:
            return sizeof(uint32_t);
        }

        return 0;
    }

    inline uint32_t GetAttributeAlignment(const VertexAttribute& attribute)
    {
        switch (attribute.format) {
        case VertexAttributeFormat::FLOAT:
            return 4;
        case VertexAttributeFormat::FLOAT2:
            return 8;
        case VertexAttributeFormat::FLOAT3:
            return 16;
        case VertexAttributeFormat::FLOAT4:
            return 16;
        case VertexAttributeFormat::INT32:
        case VertexAttributeFormat::UINT32:
            return 4;
        default:
            return 1;
        }
    }

    class VertexBufferDescription {
    public:
        VertexBufferDescription(VertexInputRate inputRate, uint32_t binding,
                                const std::vector<VertexAttribute>& attributes)
        {
            m_AttributeDescriptions.resize(attributes.size());

            uint32_t offset = 0;
            uint32_t maxAlignment = 0;

            for (size_t i = 0; i < attributes.size(); i++) {
                uint32_t attributeSize = GetAttributeSize(attributes[i]);
                uint32_t alignment = GetAttributeAlignment(attributes[i]);

                offset = (offset + alignment - 1) & ~(alignment - 1);

                m_AttributeDescriptions[i].binding = binding;
                m_AttributeDescriptions[i].location = attributes[i].location;
                m_AttributeDescriptions[i].format =
                    static_cast<VkFormat>(attributes[i].format);
                m_AttributeDescriptions[i].offset = offset;

                offset += attributeSize;
                maxAlignment = std::max(maxAlignment, alignment);
            }

            uint32_t stride = (offset + maxAlignment - 1) & ~(maxAlignment - 1);

            m_BindingDescription.binding = binding;
            m_BindingDescription.stride = stride;
            m_BindingDescription.inputRate =
                static_cast<VkVertexInputRate>(inputRate);
        }

        const VkVertexInputBindingDescription& GetBindingDescription() const
        {
            return m_BindingDescription;
        }

        const std::vector<VkVertexInputAttributeDescription>&
        GetAttributeDescriptions() const
        {
            return m_AttributeDescriptions;
        }

    private:
        VkVertexInputBindingDescription m_BindingDescription;
        std::vector<VkVertexInputAttributeDescription> m_AttributeDescriptions;
    };
} // namespace Vortex
