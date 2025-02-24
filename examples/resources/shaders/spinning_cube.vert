#version 450

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec2 inTexCoord;

layout (set = 0, binding = 0) uniform Uniform {
    vec4 color;
    mat4 mvp;
} uUniform;

layout (location = 1) out vec4 outColor;
layout (location = 2) out vec2 outTexCoord;

void main() 
{
    outColor = uUniform.color;
    outTexCoord = inTexCoord;
    gl_Position = uUniform.mvp * vec4(inPosition, 1.0);
}
