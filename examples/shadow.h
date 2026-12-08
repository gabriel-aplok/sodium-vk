#ifndef SODIUM_EXAMPLE_SHADOW_H
#define SODIUM_EXAMPLE_SHADOW_H

#include <sodium.h>

#include <stdio.h>
#include <string.h>

#define EXAMPLE_SHADOW_SOURCE_CAPACITY 8192
/* world-space depth tolerance, scaled into the projected depth range */
#define EXAMPLE_SHADOW_BIAS 0.15f

typedef struct ExampleShadowMap {
    SodiumRenderTarget target;
    SodiumTexture depth;
    SodiumShader shader;
    SodiumCamera3D lightCamera;
    SodiumMatrix lightViewProjection;
    float nearPlane;
    float farPlane;
    int size;
} ExampleShadowMap;

static const char* example_shadow_fragment_template =
    "#version 450\n"
    "layout(location = 0) in vec3 fragWorldPosition;\n"
    "layout(location = 1) in vec3 fragNormal;\n"
    "layout(location = 2) in vec2 fragTexCoord;\n"
    "layout(location = 3) in vec4 fragColor;\n"
    "layout(location = 4) in float fragUnlit;\n"
    "layout(location = 5) in vec4 fragTangent;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D texture0;\n"
    "layout(set = 2, binding = 0) uniform sampler2D shadowMap;\n"
    "layout(set = 1, binding = 0) uniform LightBlock {\n"
    "    vec4 direction;\n"
    "    vec4 ambient;\n"
    "} lightBlock;\n"
    "layout(push_constant) uniform Push {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "const mat4 lightVP = mat4(%s);\n"
    "float shadow_factor(vec3 world) {\n"
    "    vec4 projected = lightVP * vec4(world, 1.0);\n"
    "    /* xy maps to uv, z is already the stored window depth for this projection */\n"
    "    vec2 coord = projected.xy / projected.w * 0.5 + 0.5;\n"
    "    float depth = projected.z / projected.w;\n"
    "    if (coord.x <= 0.0 || coord.x >= 1.0 || coord.y <= 0.0 || coord.y >= 1.0 ||\n"
    "        depth <= 0.0 || depth >= 1.0) {\n"
    "        return 1.0;\n"
    "    }\n"
    "    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));\n"
    "    float lit = 0.0;\n"
    "    for (int y = -1; y <= 1; y++) {\n"
    "        for (int x = -1; x <= 1; x++) {\n"
    "            float closest = texture(shadowMap, coord.xy + vec2(x, y) * texel).r;\n"
    "            lit += depth - %s > closest ? 0.0 : 1.0;\n"
    "        }\n"
    "    }\n"
    "    return lit / 9.0;\n"
    "}\n"
    "void main() {\n"
    "    vec4 sampled = texture(texture0, fragTexCoord) * fragColor;\n"
    "    if (fragUnlit > 0.5 || lightBlock.direction.w < 0.5) {\n"
    "        outColor = sampled;\n"
    "        return;\n"
    "    }\n"
    "    vec3 normal = normalize(fragNormal + fragTangent.xyz * 0.0);\n"
    "    vec3 toLight = normalize(-lightBlock.direction.xyz);\n"
    "    vec3 view = normalize(push.cameraPosition.xyz - fragWorldPosition);\n"
    "    float lambert = max(dot(normal, toLight), 0.0);\n"
    "    float shade = shadow_factor(fragWorldPosition);\n"
    "    vec3 result = sampled.rgb * lightBlock.ambient.x;\n"
    "    result += sampled.rgb * lambert * shade;\n"
    "    if (lambert > 0.0) {\n"
    "        vec3 halfVector = normalize(toLight + view);\n"
    "        float specular = pow(max(dot(normal, halfVector), 0.0),\n"
    "                             max(push.params.x, 1.0));\n"
    "        result += push.specular.rgb * specular * shade;\n"
    "    }\n"
    "    outColor = vec4(result, sampled.a);\n"
    "}\n";

static inline int example_shadow_create(ExampleShadowMap* map, int size, SodiumVec3 lightPosition,
                                        SodiumVec3 target, float extent, float nearPlane,
                                        float farPlane) {
    memset(map, 0, sizeof *map);
    map->size = size;
    map->lightCamera.position = lightPosition;
    map->lightCamera.target = target;
    map->lightCamera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
    map->lightCamera.fovy = extent;
    map->lightCamera.projection = SODIUM_PROJECTION_ORTHOGRAPHIC;

    const SodiumMatrix view = SodiumMatrixLookAt(lightPosition, target, map->lightCamera.up);
    /* the library orthographic projection uses fovy as the full height and the pass aspect */
    const SodiumMatrix projection =
        SodiumMatrixOrthographic(extent, extent, nearPlane, farPlane);
    map->lightViewProjection = SodiumMatrixMultiply(projection, view);
    map->nearPlane = nearPlane;
    map->farPlane = farPlane;

    map->target = SodiumLoadRenderTargetDepth(size, size);
    map->depth = SodiumRenderTargetDepthTexture(map->target);
    if (map->target.id == 0 || map->depth.id == 0) {
        return 0;
    }

    const SodiumFloat16 values = SodiumMatrixToFloatV(map->lightViewProjection);
    char matrix[512];
    int written = 0;
    for (int index = 0; index < 16; index++) {
        const int count = snprintf(matrix + written, sizeof matrix - (size_t)written,
                                   "%s%.9g", index == 0 ? "" : ",", values.v[index]);
        if (count <= 0 || (size_t)count >= sizeof matrix - (size_t)written) {
            return 0;
        }
        written += count;
    }
    char source[EXAMPLE_SHADOW_SOURCE_CAPACITY];
    char bias[32];
    snprintf(bias, sizeof bias, "%.7g", EXAMPLE_SHADOW_BIAS / farPlane);
    const int length = snprintf(source, sizeof source, example_shadow_fragment_template,
                                matrix, bias);
    if (length <= 0 || (size_t)length >= sizeof source) {
        return 0;
    }
    map->shader = SodiumLoadShader3D(source, NULL);
    return map->shader.id != 0;
}

static inline void example_shadow_destroy(ExampleShadowMap* map) {
    if (map->shader.id != 0) {
        SodiumUnloadShader(map->shader);
    }
    if (map->target.id != 0) {
        SodiumUnloadRenderTarget(map->target);
    }
    memset(map, 0, sizeof *map);
}

static inline void example_shadow_begin(const ExampleShadowMap* map) {
    SodiumBeginRenderTargetEx(map->target, (SodiumPassOptions){1, {0, 0, 0, 255}, 1, 1.0f,
                                                              {0, 0, 0, 255}});
    SodiumBeginMode3DEx(map->lightCamera, map->nearPlane, map->farPlane);
    SodiumSetDepthTest3D(1);
    SodiumSetDepthWrite3D(1);
}

static inline void example_shadow_end(void) {
    SodiumEndMode3D();
    SodiumEndRenderTarget();
}

static inline void example_shadow_bind(const ExampleShadowMap* map) {
    SodiumBeginShaderMode3D(map->shader);
    SodiumSetShaderTexture(map->shader, 0, map->depth);
}

static inline void example_shadow_unbind(void) {
    SodiumEndShaderMode3D();
}

#endif
