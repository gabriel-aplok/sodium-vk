#version 450

layout(location = 0) in vec3 fragWorldPosition;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) in vec4 fragColor;
layout(location = 4) in float fragUnlit;
layout(location = 5) in vec4 fragTangent;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D texture0;
layout(set = 2, binding = 0) uniform sampler2D normalTexture;

layout(set = 1, binding = 0) uniform LightBlock {
    vec4 direction;
    vec4 ambient;
} lightBlock;

layout(push_constant) uniform Push {
    mat4 viewProjection;
    vec4 cameraPosition;
    vec4 specular;
    vec4 params;
    vec4 values;
} push;

void main() {
    vec4 sampled = texture(texture0, fragTexCoord) * fragColor;
    if (fragUnlit > 0.5 || lightBlock.direction.w < 0.5) {
        outColor = sampled;
        return;
    }

    vec3 normal = normalize(fragNormal);
    if (push.params.z > 0.0) {
        vec3 tangent = vec3(0.0);
        vec3 bitangent = vec3(0.0);
        if (dot(fragTangent.xyz, fragTangent.xyz) > 1e-6) {
            tangent = normalize(fragTangent.xyz);
            float handedness = fragTangent.w < 0.0 ? -1.0 : 1.0;
            bitangent = cross(normal, tangent) * handedness;
        } else {
            vec3 dp1 = dFdx(fragWorldPosition);
            vec3 dp2 = dFdy(fragWorldPosition);
            vec2 duv1 = dFdx(fragTexCoord);
            vec2 duv2 = dFdy(fragTexCoord);
            vec3 dp2perp = cross(dp2, normal);
            vec3 dp1perp = cross(normal, dp1);
            tangent = dp2perp * duv1.x + dp1perp * duv2.x;
            bitangent = dp2perp * duv1.y + dp1perp * duv2.y;
        }
        vec3 mapped = texture(normalTexture, fragTexCoord).xyz * 2.0 - 1.0;
        mapped.xy *= push.params.z;
        float scale = max(dot(tangent, tangent), dot(bitangent, bitangent));
        if (scale > 1e-12) {
            float inverse = inversesqrt(scale);
            normal = normalize(mat3(tangent * inverse, bitangent * inverse, normal) * mapped);
        }
    }

    vec3 view = normalize(push.cameraPosition.xyz - fragWorldPosition);
    vec3 toLight = normalize(-lightBlock.direction.xyz);
    float lambert = max(dot(normal, toLight), 0.0);
    vec3 result = sampled.rgb * lightBlock.ambient.x + sampled.rgb * lambert;
    float shininess = max(push.params.x, 1.0);
    if (lambert > 0.0) {
        vec3 halfVector = normalize(toLight + view);
        float specular = pow(max(dot(normal, halfVector), 0.0), shininess);
        result += push.specular.rgb * specular;
    }
    outColor = vec4(result, sampled.a);
}
