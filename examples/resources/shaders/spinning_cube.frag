#version 450

layout (location = 0) out vec4 outColor;

layout (location = 1) in vec4 inColor;
layout (location = 2) in vec2 inTexCoord;

layout (set = 1, binding = 0) uniform sampler2D texSampler;

void main() {
    outColor = texture(texSampler, inTexCoord);
}
