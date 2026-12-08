#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec4 inColor;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec4 fragColor;

layout(push_constant) uniform Screen {
    vec2 size;
} screen;

struct InstanceData {
    mat4 transform;
    vec4 color;
    vec4 params;
};

layout(set = 3, binding = 0) readonly buffer InstanceBlock {
    InstanceData instances[];
} instanceBlock;

void main() {
    InstanceData instance = instanceBlock.instances[gl_InstanceIndex];
    vec2 position = (instance.transform * vec4(inPosition, 0.0, 1.0)).xy;
    vec2 ndc = position / screen.size * 2.0 - 1.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    fragTexCoord = inTexCoord;
    fragColor = inColor * instance.color;
}
