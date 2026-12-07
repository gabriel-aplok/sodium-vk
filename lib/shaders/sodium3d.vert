#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inColor;
layout(location = 4) in vec4 inTangent;

layout(location = 0) out vec3 fragWorldPosition;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) out vec4 fragColor;
layout(location = 4) out float fragUnlit;
layout(location = 5) out vec4 fragTangent;

layout(push_constant) uniform Push {
    mat4 viewProjection;
    vec4 cameraPosition;
    vec4 specular;
    vec4 params;
    vec4 values;
} push;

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
    vec4 world = instance.transform * vec4(inPosition, 1.0);
    gl_Position = push.viewProjection * world;
    fragWorldPosition = world.xyz;
    mat3 rotation = mat3(instance.transform);
    fragNormal = instance.params.x * (rotation * inNormal.xyz);
    fragTexCoord = inTexCoord;
    fragColor = inColor * instance.color;
    fragUnlit = inNormal.w;
    fragTangent = vec4(rotation * inTangent.xyz, inTangent.w * instance.params.x);
}
