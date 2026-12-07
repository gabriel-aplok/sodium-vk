#include <sodium.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define SCREENSHOT_FILE "space.png"

#define AU_SCALE 28.0f
#define SUN_RADIUS 3.6f
#define MOON_RADIUS 0.27f
#define MOON_ORBIT 3.1f
#define STAR_COUNT 2600
#define STAR_DISTANCE 900.0f
#define STAR_SIZE_MIN 1.1f
#define STAR_SIZE_MAX 3.2f

#define ASTEROID_COUNT 5000
#define BELT_INNER_AU 2.15f
#define BELT_OUTER_AU 3.25f
#define ASTEROID_SIZE_MIN 0.02f
#define ASTEROID_SIZE_MAX 0.4f
#define J2000 2451545.0
#define SECONDS_PER_DAY 86400.0
#define TIME_SCALE_DEFAULT (1.0 / SECONDS_PER_DAY)
#define TIME_SCALE_MIN ((1.0 / SECONDS_PER_DAY) / 1024.0)
#define TIME_SCALE_MAX 100000.0
#define MAX_FRAME_DELTA 0.1
#define DEGREES_TO_RADIANS 0.017453292519943295
#define TWO_PI 6.283185307179586

typedef enum TextureKind {
    TEX_MERCURY = 0,
    TEX_VENUS,
    TEX_EARTH,
    TEX_MARS,
    TEX_JUPITER,
    TEX_SATURN,
    TEX_URANUS,
    TEX_NEPTUNE,
    TEX_MOON,
    TEX_ASTEROID
} TextureKind;

typedef struct OrbitDef {
    double semiMajor;
    double eccentricity;
    double inclination;
    double node;
    double perihelion;
    double meanAnomaly;
    double periodDays;
} OrbitDef;

typedef struct PlanetDef {
    const char* name;
    OrbitDef orbit;
    float radius;
    float rotationHours;
    float tilt;
    TextureKind texture;
    int rings;
} PlanetDef;

static const PlanetDef kPlanets[] = {
    {"Mercury",
     {0.38710, 0.20563, 7.005, 48.331, 29.124, 174.796, 87.969},
     0.32f, 1407.6f, 0.03f, TEX_MERCURY, 0},
    {"Venus",
     {0.72333, 0.00677, 3.395, 76.680, 54.884, 50.115, 224.701},
     0.78f, -5832.5f, 177.4f, TEX_VENUS, 0},
    {"Earth",
     {1.00000, 0.01671, 0.000, 0.000, 102.937, 357.529, 365.256},
     1.00f, 23.934f, 23.44f, TEX_EARTH, 0},
    {"Mars",
     {1.52371, 0.09339, 1.850, 49.558, 286.502, 19.373, 686.980},
     0.48f, 24.623f, 25.19f, TEX_MARS, 0},
    {"Jupiter",
     {5.20289, 0.04839, 1.304, 100.464, 273.867, 20.020, 4332.589},
     2.40f, 9.925f, 3.13f, TEX_JUPITER, 0},
    {"Saturn",
     {9.53667, 0.05386, 2.486, 113.665, 339.392, 317.020, 10759.22},
     2.05f, 10.55f, 26.73f, TEX_SATURN, 1},
    {"Uranus",
     {19.18916, 0.04726, 0.773, 74.006, 96.999, 142.239, 30688.5},
     1.35f, -17.24f, 97.77f, TEX_URANUS, 0},
    {"Neptune",
     {30.06992, 0.00859, 1.770, 131.784, 276.336, 256.228, 60182.0},
     1.30f, 16.11f, 28.32f, TEX_NEPTUNE, 0},
};

#define PLANET_COUNT ((int)(sizeof kPlanets / sizeof kPlanets[0]))
#define FOCUS_SUN PLANET_COUNT
#define FOCUS_MOON (PLANET_COUNT + 1)
#define FOCUS_COUNT (PLANET_COUNT + 2)

typedef struct CometDef {
    const char* name;
    OrbitDef orbit;
    float nucleusRadius;
    float tailLength;
    SodiumColor tailColor;
} CometDef;

static const CometDef kComets[] = {
    {"Comet One", {2.70000, 0.820, 17.0, 58.0, 112.0, 334.8, 1620.0}, 0.05f, 46.0f,
     {150, 195, 255, 255}},
    {"Comet Two", {1.90000, 0.700, 24.0, 0.0, 0.0, 272.5, 960.0}, 0.04f, 34.0f,
     {185, 210, 255, 255}},
};

#define COMET_COUNT ((int)(sizeof kComets / sizeof kComets[0]))
#define COMET_TAIL_PARTICLES 500
#define COMET_TAIL_WIDTH 0.14f

static const char* kUnlitShader =
    "#version 450\n"
    "layout(location = 2) in vec2 fragTexCoord;\n"
    "layout(location = 3) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D texture0;\n"
    "void main() {\n"
    "    outColor = texture(texture0, fragTexCoord) * fragColor;\n"
    "}\n";

static const char* kPlanetShader =
    "#version 450\n"
    "layout(location = 0) in vec3 fragWorldPosition;\n"
    "layout(location = 1) in vec3 fragNormal;\n"
    "layout(location = 2) in vec2 fragTexCoord;\n"
    "layout(location = 3) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D albedoTexture;\n"
    "layout(push_constant) uniform Push {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "void main() {\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    vec3 viewDir = normalize(push.cameraPosition.xyz - fragWorldPosition);\n"
    "    vec3 toLight = normalize(push.values.xyz - fragWorldPosition);\n"
    "    float ndl = dot(normal, toLight);\n"
    "    float day = smoothstep(-0.16, 0.30, ndl);\n"
    "    vec3 albedo = texture(albedoTexture, fragTexCoord).rgb * fragColor.rgb;\n"
    "    vec3 color = albedo * (0.035 + day * 1.0);\n"
    "    float twilight = pow(clamp(1.0 - abs(ndl), 0.0, 1.0), 8.0) *\n"
    "                     smoothstep(-0.2, 0.1, ndl);\n"
    "    color += albedo * vec3(0.35, 0.15, 0.05) * twilight;\n"
    "    float fresnel = pow(1.0 - abs(dot(normal, viewDir)), 4.0);\n"
    "    color += albedo * vec3(0.12, 0.28, 0.52) * fresnel * (0.1 + day * 0.5);\n"
    "    float polar = smoothstep(0.90, 1.0, abs(normal.y));\n"
    "    color *= 1.0 - polar * 0.18;\n"
    "    outColor = vec4(color, 1.0);\n"
    "}\n";

static const char* kEarthShader =
    "#version 450\n"
    "layout(location = 0) in vec3 fragWorldPosition;\n"
    "layout(location = 1) in vec3 fragNormal;\n"
    "layout(location = 2) in vec2 fragTexCoord;\n"
    "layout(location = 3) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D albedoTexture;\n"
    "layout(set = 2, binding = 0) uniform sampler2D cloudTexture;\n"
    "layout(push_constant) uniform Push {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "void main() {\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    vec3 viewDir = normalize(push.cameraPosition.xyz - fragWorldPosition);\n"
    "    vec3 toLight = normalize(push.values.xyz - fragWorldPosition);\n"
    "    float ndl = dot(normal, toLight);\n"
    "    float day = smoothstep(-0.16, 0.32, ndl);\n"
    "    float twilight = pow(clamp(1.0 - abs(ndl), 0.0, 1.0), 8.0) *\n"
    "                     smoothstep(-0.2, 0.1, ndl);\n"
    "    vec3 albedo = texture(albedoTexture, fragTexCoord).rgb;\n"
    "    vec3 color = albedo * (0.035 + day * 1.0);\n"
    "    color += albedo * vec3(0.55, 0.22, 0.08) * twilight * 0.22;\n"
    "    float ocean = smoothstep(0.02, 0.28, albedo.b - albedo.r);\n"
    "    vec3 halfVector = normalize(toLight + viewDir);\n"
    "    float specular = pow(max(dot(normal, halfVector), 0.0), 72.0) * ocean * day;\n"
    "    color += vec3(0.24, 0.44, 0.68) * specular;\n"
    "    vec2 cloudUv = vec2(fragTexCoord.x + push.values.w, fragTexCoord.y);\n"
    "    vec4 clouds = texture(cloudTexture, cloudUv);\n"
    "    float cloudAlpha = clouds.a;\n"
    "    vec3 cloudColor = vec3(0.92, 0.95, 1.0) * (0.035 + day * 0.8);\n"
    "    color = mix(color, cloudColor, cloudAlpha);\n"
    "    float fresnel = pow(1.0 - abs(dot(normal, viewDir)), 4.0);\n"
    "    color += vec3(0.12, 0.30, 0.65) * fresnel * (0.15 + day * 0.85) * 0.55;\n"
    "    outColor = vec4(color, 1.0);\n"
    "}\n";

static SodiumVec3 vec3(float x, float y, float z) {
    const SodiumVec3 value = {x, y, z};
    return value;
}

static SodiumVec3 vec3_add(SodiumVec3 a, SodiumVec3 b) {
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static SodiumVec3 vec3_sub(SodiumVec3 a, SodiumVec3 b) {
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static SodiumColor color(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    const SodiumColor value = {r, g, b, a};
    return value;
}

static SodiumColor color_lerp(SodiumColor from, SodiumColor to, float amount) {
    return SodiumColorLerp(from, to, amount);
}

static void set_pixel(SodiumImage* image, int x, int y, SodiumColor value) {
    const size_t index = ((size_t)y * (size_t)image->width + (size_t)x) * 4u;
    image->pixels[index + 0u] = value.r;
    image->pixels[index + 1u] = value.g;
    image->pixels[index + 2u] = value.b;
    image->pixels[index + 3u] = value.a;
}

static float clamp01(float value) {
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

static SodiumImage make_rock_texture(int width, int height, TextureKind kind) {
    SodiumImage image = SodiumGenImageColor(width, height, color(0, 0, 0, 255));
    SodiumImage low = SodiumGenImagePerlinNoise(width, height, 11, 37, 20.0f);
    SodiumImage fine = SodiumGenImagePerlinNoise(width, height, 223, 101, 5.0f);
    if (!image.pixels || !low.pixels || !fine.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&low);
        SodiumUnloadImage(&fine);
        return image;
    }
    SodiumColor colorA = color(92, 88, 82, 255);
    SodiumColor colorB = color(186, 180, 170, 255);
    SodiumColor cap = color(240, 245, 250, 255);
    int polarCaps = 0;
    if (kind == TEX_MARS) {
        colorA = color(96, 42, 27, 255);
        colorB = color(212, 126, 75, 255);
        cap = color(236, 236, 228, 255);
        polarCaps = 1;
    } else if (kind == TEX_MOON) {
        colorA = color(76, 74, 72, 255);
        colorB = color(196, 192, 186, 255);
    } else if (kind == TEX_ASTEROID) {
        colorA = color(56, 54, 52, 255);
        colorB = color(126, 122, 116, 255);
    }
    for (int y = 0; y < height; y++) {
        const float v = (float)y / (float)(height - 1);
        const float latitude = fabsf(v * 2.0f - 1.0f);
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width + (size_t)x) * 4u;
            const float coarse = (float)low.pixels[index] / 255.0f;
            const float detail = (float)fine.pixels[index] / 255.0f;
            float amount = coarse * 0.72f + detail * 0.28f;
            SodiumColor value = color_lerp(colorA, colorB, amount);
            if (kind == TEX_MARS) {
                const float dark = (low.pixels[index] < 95u) ? 0.45f : 0.0f;
                value = color_lerp(value, color(62, 34, 26, 255), dark);
            }
            if (polarCaps && latitude > 0.88f) {
                const float ice = (latitude - 0.88f) / 0.12f;
                value = color_lerp(value, cap, clamp01(ice) * 0.9f);
            }
            set_pixel(&image, x, y, value);
        }
    }
    SodiumUnloadImage(&low);
    SodiumUnloadImage(&fine);
    return image;
}

static SodiumImage make_earth_texture(int width, int height) {
    SodiumImage image = SodiumGenImageColor(width, height, color(0, 0, 0, 255));
    SodiumImage low = SodiumGenImagePerlinNoise(width, height, 0, 0, 44.0f);
    SodiumImage medium = SodiumGenImagePerlinNoise(width, height, 73, 19, 15.0f);
    SodiumImage detail = SodiumGenImagePerlinNoise(width, height, 211, 97, 5.0f);
    if (!image.pixels || !low.pixels || !medium.pixels || !detail.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&low);
        SodiumUnloadImage(&medium);
        SodiumUnloadImage(&detail);
        return image;
    }
    const SodiumColor deepOcean = color(4, 16, 46, 255);
    const SodiumColor shallowOcean = color(20, 78, 142, 255);
    const SodiumColor lowLand = color(62, 112, 54, 255);
    const SodiumColor highLand = color(146, 128, 82, 255);
    const SodiumColor rock = color(125, 120, 112, 255);
    const SodiumColor ice = color(238, 246, 252, 255);
    for (int y = 0; y < height; y++) {
        const float v = (float)y / (float)(height - 1);
        const float latitude = fabsf(v * 2.0f - 1.0f);
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width + (size_t)x) * 4u;
            const float baseNoise =
                (float)low.pixels[index] * 0.55f + (float)medium.pixels[index] * 0.30f +
                (float)detail.pixels[index] * 0.15f;
            const float value = baseNoise / 255.0f;
            SodiumColor pixel;
            if (value < 0.50f) {
                pixel = color_lerp(deepOcean, shallowOcean, value / 0.50f);
            } else if (value < 0.58f) {
                pixel = color_lerp(shallowOcean, lowLand, (value - 0.50f) / 0.08f);
            } else {
                pixel = color_lerp(lowLand, highLand, (value - 0.58f) / 0.42f);
                if (value > 0.82f) {
                    pixel = color_lerp(pixel, rock, (value - 0.82f) / 0.18f);
                }
            }
            if (latitude > 0.78f) {
                pixel = color_lerp(pixel, ice, (latitude - 0.78f) / 0.22f);
            }
            if (v < 0.045f || v > 0.955f) {
                pixel = ice;
            }
            set_pixel(&image, x, y, pixel);
        }
    }
    SodiumUnloadImage(&low);
    SodiumUnloadImage(&medium);
    SodiumUnloadImage(&detail);
    return image;
}

static SodiumImage make_gas_texture(int width, int height, TextureKind kind) {
    SodiumImage image = SodiumGenImageColor(width, height, color(0, 0, 0, 255));
    SodiumImage broad = SodiumGenImagePerlinNoise(width, height, 17, 71, 13.0f);
    SodiumImage detail = SodiumGenImagePerlinNoise(width, height, 307, 149, 4.0f);
    if (!image.pixels || !broad.pixels || !detail.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&broad);
        SodiumUnloadImage(&detail);
        return image;
    }
    SodiumColor colorA = color(160, 130, 92, 255);
    SodiumColor colorB = color(238, 220, 180, 255);
    SodiumColor spot = color(165, 70, 46, 255);
    int bands = 12;
    float spotU = 0.72f;
    float spotV = 0.62f;
    float spotW = 0.10f;
    float spotH = 0.045f;
    int hasSpot = 1;
    if (kind == TEX_VENUS) {
        colorA = color(188, 158, 94, 255);
        colorB = color(248, 232, 188, 255);
        bands = 5;
        hasSpot = 0;
    } else if (kind == TEX_SATURN) {
        colorA = color(172, 152, 104, 255);
        colorB = color(244, 232, 196, 255);
        bands = 10;
        hasSpot = 0;
    } else if (kind == TEX_URANUS) {
        colorA = color(72, 174, 190, 255);
        colorB = color(178, 232, 236, 255);
        bands = 4;
        hasSpot = 0;
    } else if (kind == TEX_NEPTUNE) {
        colorA = color(26, 54, 148, 255);
        colorB = color(72, 132, 226, 255);
        bands = 7;
        spot = color(18, 28, 82, 255);
        spotU = 0.32f;
        spotV = 0.56f;
        spotW = 0.075f;
        spotH = 0.038f;
    }
    for (int y = 0; y < height; y++) {
        const float v = (float)y / (float)(height - 1);
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width + (size_t)x) * 4u;
            const float u = (float)x / (float)(width - 1);
            const float turbulence = ((float)broad.pixels[index] / 255.0f - 0.5f) * 2.0f;
            const float fine = (float)detail.pixels[index] / 255.0f;
            const float wave = sinf((v - 0.5f) * (float)bands * (float)TWO_PI + turbulence * 2.3f);
            float amount = clamp01(wave * 0.5f + 0.5f);
            amount = clamp01(amount * 0.8f + fine * 0.2f);
            SodiumColor value = color_lerp(colorA, colorB, amount);
            if (kind == TEX_NEPTUNE) {
                value = color_lerp(value, colorA, 0.25f);
            }
            if (hasSpot) {
                const float du = (u - spotU) / spotW;
                const float dv = (v - spotV) / spotH;
                const float distance = sqrtf(du * du + dv * dv);
                if (distance < 1.0f) {
                    value = color_lerp(value, spot, (1.0f - distance) * 0.85f);
                }
            }
            if (v < 0.035f || v > 0.965f) {
                value = color_lerp(colorA, colorB, 0.5f);
            }
            set_pixel(&image, x, y, value);
        }
    }
    SodiumUnloadImage(&broad);
    SodiumUnloadImage(&detail);
    return image;
}

static SodiumImage make_cloud_texture(int width, int height) {
    SodiumImage image = SodiumGenImageColor(width, height, color(255, 255, 255, 0));
    SodiumImage broad = SodiumGenImagePerlinNoise(width, height, 31, 57, 12.0f);
    SodiumImage fine = SodiumGenImagePerlinNoise(width, height, 401, 233, 4.5f);
    if (!image.pixels || !broad.pixels || !fine.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&broad);
        SodiumUnloadImage(&fine);
        return image;
    }
    for (int y = 0; y < height; y++) {
        const float v = (float)y / (float)(height - 1);
        const float latitude = fabsf(v * 2.0f - 1.0f);
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width + (size_t)x) * 4u;
            const float value = ((float)broad.pixels[index] * 0.65f +
                                 (float)fine.pixels[index] * 0.35f) /
                                255.0f;
            const float alpha = clamp01((value - 0.54f) / 0.25f) *
                                (1.0f - latitude * 0.25f);
            set_pixel(&image, x, y,
                      color(255, 255, 255, (unsigned char)(alpha * 235.0f)));
        }
    }
    SodiumUnloadImage(&broad);
    SodiumUnloadImage(&fine);
    return image;
}

static SodiumImage make_ring_texture(int width, int height) {
    SodiumImage image = SodiumGenImageColor(width, height, color(0, 0, 0, 0));
    SodiumImage noise = SodiumGenImagePerlinNoise(width, height, 91, 17, 10.0f);
    if (!image.pixels || !noise.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&noise);
        return image;
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width + (size_t)x) * 4u;
            const float r = (float)x / (float)(width - 1);
            const float n = (float)noise.pixels[index] / 255.0f;
            float gap = 1.0f;
            if (r < 0.10f || r > 0.94f) {
                gap = 0.0f;
            } else if ((r > 0.30f && r < 0.34f) || (r > 0.56f && r < 0.60f) ||
                       (r > 0.78f && r < 0.82f)) {
                gap = 0.0f;
            }
            const float band = 0.55f + 0.45f * sinf(r * 42.0f + n * 3.0f);
            const float alpha = gap * clamp01(0.30f + 0.70f * band) * (0.75f + n * 0.25f);
            set_pixel(&image, x, y,
                      color(224, 204, 164, (unsigned char)(alpha * 210.0f)));
        }
    }
    SodiumUnloadImage(&noise);
    return image;
}

typedef struct Star {
    SodiumVec3 direction;
    float size;
    SodiumColor color;
} Star;

static SodiumImage make_nebula_texture(int width, int height) {
    SodiumImage image = SodiumGenImageColor(width, height, color(0, 0, 0, 255));
    SodiumImage broad = SodiumGenImagePerlinNoise(width, height, 0, 0, 84.0f);
    SodiumImage medium = SodiumGenImagePerlinNoise(width, height, 191, 67, 27.0f);
    SodiumImage fine = SodiumGenImagePerlinNoise(width, height, 421, 233, 8.0f);
    if (!image.pixels || !broad.pixels || !medium.pixels || !fine.pixels) {
        SodiumUnloadImage(&image);
        SodiumUnloadImage(&broad);
        SodiumUnloadImage(&medium);
        SodiumUnloadImage(&fine);
        return image;
    }
    for (size_t index = 0; index < (size_t)width * (size_t)height * 4u; index += 4u) {
        const float b = (float)broad.pixels[index] / 255.0f;
        const float m = (float)medium.pixels[index] / 255.0f;
        const float f = (float)fine.pixels[index] / 255.0f;
        const float value = b * 0.55f + m * 0.30f + f * 0.15f;
        const float density = value * value * value;
        const float warm = clamp01((value - 0.54f) / 0.46f);
        image.pixels[index + 0u] = (unsigned char)(density * (30.0f + warm * 40.0f));
        image.pixels[index + 1u] = (unsigned char)(density * (24.0f + warm * 14.0f));
        image.pixels[index + 2u] = (unsigned char)(density * (66.0f + warm * 30.0f));
        image.pixels[index + 3u] = 255;
    }
    SodiumUnloadImage(&broad);
    SodiumUnloadImage(&medium);
    SodiumUnloadImage(&fine);
    return image;
}

static SodiumImage make_star_sprite(int size) {
    SodiumImage image = SodiumGenImageColor(size, size, color(0, 0, 0, 0));
    if (!image.pixels) {
        return image;
    }
    const float center = (float)(size - 1) * 0.5f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float dx = (float)x - center;
            const float dy = (float)y - center;
            const float distance = sqrtf(dx * dx + dy * dy) / center;
            const float core = clamp01(1.0f - distance * 1.35f);
            const float halo = powf(clamp01(1.0f - distance), 3.5f);
            const float alpha = clamp01(core * 0.95f + halo * 0.45f);
            set_pixel(&image, x, y,
                      color(255, 255, 255, (unsigned char)(alpha * 255.0f)));
        }
    }
    return image;
}

static SodiumImage make_dust_sprite(int size) {
    SodiumImage image = SodiumGenImageColor(size, size, color(0, 0, 0, 0));
    if (!image.pixels) {
        return image;
    }
    const float center = (float)(size - 1) * 0.5f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float dx = (float)x - center;
            const float dy = (float)y - center;
            const float distance = sqrtf(dx * dx + dy * dy) / center;
            const float alpha = powf(clamp01(1.0f - distance), 2.2f);
            set_pixel(&image, x, y,
                      color(255, 255, 255, (unsigned char)(alpha * 255.0f)));
        }
    }
    return image;
}

static SodiumColor star_color(int tint, float brightness) {
    SodiumColor base;
    if (tint < 62) {
        base = color(255, 255, 255, 255);
    } else if (tint < 84) {
        base = color(176, 200, 255, 255);
    } else {
        base = color(255, 218, 176, 255);
    }
    return color((unsigned char)((float)base.r * brightness),
                 (unsigned char)((float)base.g * brightness),
                 (unsigned char)((float)base.b * brightness), 255);
}

static void make_stars(Star* stars) {
    SodiumSetRandomSeed(20260501u);
    int index = 0;
    while (index < STAR_COUNT) {
        const float y = SodiumGetRandomFloat(-1.0f, 1.0f);
        if (fabsf(y) > 0.97f) {
            continue;
        }
        const float theta = SodiumGetRandomFloat(0.0f, (float)TWO_PI);
        const float radial = sqrtf(fmaxf(0.0f, 1.0f - y * y));
        const int tint = SodiumGetRandomValue(0, 100);
        const float brightness = SodiumGetRandomFloat(0.35f, 1.0f);
        stars[index].direction = vec3(radial * cosf(theta), y, radial * sinf(theta));
        stars[index].size = SodiumGetRandomFloat(STAR_SIZE_MIN, STAR_SIZE_MAX);
        stars[index].color = star_color(tint, brightness);
        index++;
    }
}

typedef struct Asteroid {
    double semiMajor;
    double eccentricity;
    double periodDays;
    double phase;
    double cosNode;
    double sinNode;
    double cosInc;
    double sinInc;
    SodiumVec3 spinAxis;
    float spinPhase;
    float spinRate;
    float size;
    SodiumColor tint;
} Asteroid;

static SodiumMesh make_asteroid_mesh(void) {
    SodiumMesh mesh = SodiumGenMeshSphere(1.0f, 4, 7);
    if (mesh.positions == NULL || mesh.normals == NULL) {
        return mesh;
    }
    for (int index = 0; index < mesh.vertexCount; index++) {
        SodiumVec3 point = mesh.positions[index];
        const float lumps =
            sinf(point.x * 3.1f) * sinf(point.y * 2.3f) * sinf(point.z * 4.7f);
        point = SodiumVec3Scale(point, 0.78f + 0.22f * lumps);
        mesh.positions[index] = point;
        mesh.normals[index] = SodiumVec3Normalize(point);
    }
    return mesh;
}

static void make_asteroids(Asteroid* asteroids) {
    SodiumSetRandomSeed(31771u);
    for (int index = 0; index < ASTEROID_COUNT; index++) {
        Asteroid* asteroid = &asteroids[index];
        asteroid->semiMajor = SodiumGetRandomFloat(BELT_INNER_AU, BELT_OUTER_AU);
        asteroid->eccentricity = SodiumGetRandomFloat(0.0f, 0.14f);
        asteroid->periodDays = 365.25 * pow(asteroid->semiMajor, 1.5);
        asteroid->phase = SodiumGetRandomFloat(0.0f, (float)TWO_PI);
        const float node = SodiumGetRandomFloat(0.0f, (float)TWO_PI);
        const float inclination = SodiumGetRandomFloat(-0.06f, 0.06f);
        asteroid->cosNode = cos(node);
        asteroid->sinNode = sin(node);
        asteroid->cosInc = cos(inclination);
        asteroid->sinInc = sin(inclination);
        const float axisY = SodiumGetRandomFloat(-1.0f, 1.0f);
        const float axisTheta = SodiumGetRandomFloat(0.0f, (float)TWO_PI);
        const float axisRadial = sqrtf(fmaxf(0.0f, 1.0f - axisY * axisY));
        asteroid->spinAxis =
            vec3(axisRadial * cosf(axisTheta), axisY, axisRadial * sinf(axisTheta));
        asteroid->spinPhase = SodiumGetRandomFloat(0.0f, 360.0f);
        asteroid->spinRate = SodiumGetRandomFloat(-180.0f, 180.0f);
        const float distribution = SodiumGetRandomFloat(0.0f, 1.0f);
        asteroid->size =
            ASTEROID_SIZE_MIN +
            distribution * distribution * (ASTEROID_SIZE_MAX - ASTEROID_SIZE_MIN);
        const float shade = SodiumGetRandomFloat(0.4f, 0.85f);
        const float warmth = SodiumGetRandomFloat(0.0f, 1.0f);
        asteroid->tint = color((unsigned char)((108.0f + warmth * 8.0f) * shade),
                               (unsigned char)((106.0f + warmth * 6.0f) * shade),
                               (unsigned char)((102.0f + warmth * 4.0f) * shade), 255);
    }
}

static void update_asteroids(const Asteroid* asteroids, SodiumInstance3D* instances,
                             double days) {
    for (int index = 0; index < ASTEROID_COUNT; index++) {
        const Asteroid* asteroid = &asteroids[index];
        const double mean = asteroid->phase + TWO_PI * days / asteroid->periodDays;
        const double radius =
            asteroid->semiMajor * (1.0 + asteroid->eccentricity * cos(mean)) * AU_SCALE;
        const double x0 = radius * cos(mean);
        const double z0 = radius * sin(mean);
        const double y = z0 * asteroid->sinInc;
        const double z1 = z0 * asteroid->cosInc;
        instances[index].position =
            vec3((float)(x0 * asteroid->cosNode - z1 * asteroid->sinNode), (float)y,
                 (float)(x0 * asteroid->sinNode + z1 * asteroid->cosNode));
        instances[index].rotationAxis = asteroid->spinAxis;
        instances[index].rotationAngle =
            (float)(asteroid->spinPhase + asteroid->spinRate * days);
        instances[index].scale = asteroid->size;
        instances[index].tint = asteroid->tint;
    }
}

typedef struct CometParticle {
    float along;
    float lateralX;
    float lateralY;
    float size;
    float alpha;
} CometParticle;

static void make_comet_particles(CometParticle* particles) {
    SodiumSetRandomSeed(8801u);
    for (int index = 0; index < COMET_TAIL_PARTICLES; index++) {
        const float t = SodiumGetRandomFloat(0.0f, 1.0f);
        particles[index].along = powf(t, 1.2f);
        particles[index].lateralX = SodiumGetRandomFloat(-1.0f, 1.0f);
        particles[index].lateralY = SodiumGetRandomFloat(-1.0f, 1.0f);
        particles[index].size = 0.8f + particles[index].along * 2.0f;
        particles[index].alpha =
            (1.0f - particles[index].along) * SodiumGetRandomFloat(0.12f, 0.4f);
    }
}

static void draw_comets(SodiumShader unlit, SodiumTexture sprite, SodiumTexture glow,
                        SodiumCamera3D camera, const CometParticle* particles,
                        const SodiumVec3* positions) {
    if (unlit.id == 0) {
        return;
    }
    SodiumSetDepthTest3D(1);
    SodiumSetDepthWrite3D(0);
    SodiumSetCullMode3D(SODIUM_CULL_NONE);
    SodiumSetBlendMode3D(SODIUM_BLEND_ADDITIVE);
    SodiumBeginShaderMode3D(unlit);
    for (int index = 0; index < COMET_COUNT; index++) {
        const CometDef* comet = &kComets[index];
        const SodiumVec3 nucleus = positions[index];
        if (glow.id != 0) {
            SodiumDrawBillboard(camera, glow, nucleus, comet->nucleusRadius * 12.0f,
                                color(190, 215, 255, 255));
        }
        SodiumVec3 tailDirection = SodiumVec3Normalize(nucleus);
        if (SodiumVec3LengthSquared(tailDirection) < 0.5f) {
            continue;
        }
        const SodiumVec3 reference =
            fabsf(tailDirection.y) > 0.95f ? vec3(1.0f, 0.0f, 0.0f) : vec3(0.0f, 1.0f, 0.0f);
        const SodiumVec3 side = SodiumVec3Normalize(SodiumVec3Cross(tailDirection, reference));
        const SodiumVec3 up = SodiumVec3Cross(side, tailDirection);
        for (int particle = 0; particle < COMET_TAIL_PARTICLES; particle++) {
            const CometParticle* state = &particles[particle];
            const float width = comet->tailLength * COMET_TAIL_WIDTH * state->along;
            SodiumVec3 position = nucleus;
            position = SodiumVec3Add(
                position, SodiumVec3Scale(tailDirection, comet->tailLength * state->along));
            position = SodiumVec3Add(position,
                                     SodiumVec3Scale(side, state->lateralX * width));
            position =
                SodiumVec3Add(position, SodiumVec3Scale(up, state->lateralY * width));
            SodiumColor tint = comet->tailColor;
            tint.a = (unsigned char)((float)comet->tailColor.a * state->alpha);
            SodiumDrawBillboard(camera, sprite, position, state->size, tint);
        }
    }
    SodiumEndShaderMode3D();
    SodiumSetDepthWrite3D(1);
    SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
}

static SodiumImage make_glow_texture(int size) {
    SodiumImage image = SodiumGenImageColor(size, size, color(0, 0, 0, 0));
    if (!image.pixels) {
        return image;
    }
    const float center = (float)(size - 1) * 0.5f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float dx = (float)x - center;
            const float dy = (float)y - center;
            const float distance = sqrtf(dx * dx + dy * dy) / center;
            const float alpha = powf(clamp01(1.0f - distance), 3.6f);
            set_pixel(&image, x, y,
                      color(255, 255, 255, (unsigned char)(alpha * 150.0f)));
        }
    }
    return image;
}

static SodiumMesh make_ring_mesh(void) {
    const int segments = 96;
    const int vertexCount = (segments + 1) * 2;
    const int indexCount = segments * 6;
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    mesh.positions = malloc((size_t)vertexCount * sizeof(SodiumVec3));
    mesh.normals = malloc((size_t)vertexCount * sizeof(SodiumVec3));
    mesh.texcoords = malloc((size_t)vertexCount * sizeof(SodiumVec2));
    mesh.indices = malloc((size_t)indexCount * sizeof(unsigned int));
    if (!mesh.positions || !mesh.normals || !mesh.texcoords || !mesh.indices) {
        free(mesh.positions);
        free(mesh.normals);
        free(mesh.texcoords);
        free(mesh.indices);
        memset(&mesh, 0, sizeof mesh);
        return mesh;
    }
    const float inner = 1.35f;
    const float outer = 2.35f;
    for (int segment = 0; segment <= segments; segment++) {
        const float angle = (float)segment / (float)segments * (float)TWO_PI;
        const float u = (float)segment / (float)segments;
        const int index = segment * 2;
        mesh.positions[index] = vec3(cosf(angle) * inner, 0.0f, sinf(angle) * inner);
        mesh.normals[index] = vec3(0.0f, 1.0f, 0.0f);
        mesh.texcoords[index] = (SodiumVec2){0.0f, u};
        mesh.positions[index + 1] = vec3(cosf(angle) * outer, 0.0f, sinf(angle) * outer);
        mesh.normals[index + 1] = vec3(0.0f, 1.0f, 0.0f);
        mesh.texcoords[index + 1] = (SodiumVec2){1.0f, u};
    }
    int index = 0;
    for (int segment = 0; segment < segments; segment++) {
        const int a = segment * 2;
        mesh.indices[index++] = (unsigned int)a;
        mesh.indices[index++] = (unsigned int)(a + 1);
        mesh.indices[index++] = (unsigned int)(a + 3);
        mesh.indices[index++] = (unsigned int)a;
        mesh.indices[index++] = (unsigned int)(a + 3);
        mesh.indices[index++] = (unsigned int)(a + 2);
    }
    mesh.vertexCount = vertexCount;
    mesh.indexCount = indexCount;
    return mesh;
}

static SodiumTexture load_texture(SodiumImage* image) {
    SodiumTexture texture = SodiumLoadTextureFromImage(*image);
    SodiumUnloadImage(image);
    if (texture.id != 0) {
        SodiumSetTextureFilter(texture, SODIUM_TEXTURE_FILTER_LINEAR);
        SodiumSetTextureWrap(texture, SODIUM_TEXTURE_WRAP_REPEAT);
    }
    return texture;
}

static SodiumModel load_model(SodiumMesh mesh) {
    SodiumModel model = SodiumLoadModelFromMesh(mesh);
    SodiumUnloadMesh(&mesh);
    return model;
}

static SodiumModel load_sphere_model(void) {
    return load_model(SodiumGenMeshSphere(1.0f, 32, 48));
}

static void set_model_texture(SodiumModel model, SodiumTexture texture) {
    SodiumMaterial material = SodiumLoadMaterialDefault();
    material.texture = texture;
    const int index = SodiumAddModelMaterial(model, material);
    if (index >= 0) {
        SodiumSetModelMeshMaterial(model, 0, index);
    }
}

static SodiumImage make_planet_texture(TextureKind kind) {
    if (kind == TEX_EARTH) {
        return make_earth_texture(1024, 512);
    }
    if (kind == TEX_MERCURY || kind == TEX_MARS || kind == TEX_MOON) {
        return make_rock_texture(1024, 512, kind);
    }
    return make_gas_texture(1024, 512, kind);
}

static double solve_kepler(double meanAnomaly, double eccentricity) {
    double eccentricAnomaly = meanAnomaly;
    for (int iteration = 0; iteration < 8; iteration++) {
        const double delta =
            (eccentricAnomaly - eccentricity * sin(eccentricAnomaly) - meanAnomaly) /
            (1.0 - eccentricity * cos(eccentricAnomaly));
        eccentricAnomaly -= delta;
        if (fabs(delta) < 1e-10) {
            break;
        }
    }
    return eccentricAnomaly;
}

static SodiumVec3 orbit_position(const OrbitDef* orbit, double days) {
    const double mean =
        fmod(orbit->meanAnomaly + 360.0 * days / orbit->periodDays, 360.0) *
        DEGREES_TO_RADIANS;
    const double e = solve_kepler(mean, orbit->eccentricity);
    const double xv = orbit->semiMajor * (cos(e) - orbit->eccentricity);
    const double yv =
        orbit->semiMajor * sqrt(1.0 - orbit->eccentricity * orbit->eccentricity) * sin(e);
    const double node = orbit->node * DEGREES_TO_RADIANS;
    const double peri = orbit->perihelion * DEGREES_TO_RADIANS;
    const double inc = orbit->inclination * DEGREES_TO_RADIANS;
    const double x1 = xv * cos(peri) - yv * sin(peri);
    const double y1 = xv * sin(peri) + yv * cos(peri);
    const double x2 = x1;
    const double y2 = y1 * cos(inc);
    const double z2 = y1 * sin(inc);
    const double x = x2 * cos(node) - y2 * sin(node);
    const double y = x2 * sin(node) + y2 * cos(node);
    return vec3((float)(x * AU_SCALE), (float)(z2 * AU_SCALE), (float)(y * AU_SCALE));
}

static void format_date(double julianDay, char* buffer, size_t size) {
    const double unixSeconds = (julianDay - 2440587.5) * SECONDS_PER_DAY;
    const time_t seconds = (time_t)unixSeconds;
    const struct tm* timeValue = gmtime(&seconds);
    if (timeValue == NULL) {
        snprintf(buffer, size, "JD %.2f", julianDay);
        return;
    }
    snprintf(buffer, size, "%04d-%02d-%02d %02d:%02d UTC", timeValue->tm_year + 1900,
             timeValue->tm_mon + 1, timeValue->tm_mday, timeValue->tm_hour,
             timeValue->tm_min);
}

static float planet_spin(const PlanetDef* planet, double days) {
    const double hours = days * 24.0;
    return (float)(fmod(hours / (double)planet->rotationHours * 360.0, 360.0));
}

static SodiumVec3 planet_axis(const PlanetDef* planet) {
    const float tilt = planet->tilt * (float)DEGREES_TO_RADIANS;
    return vec3(sinf(tilt), cosf(tilt), 0.0f);
}

static void draw_sky(SodiumShader unlit, SodiumModel skyModel, SodiumCamera3D camera) {
    if (unlit.id == 0) {
        return;
    }
    SodiumSetDepthTest3D(0);
    SodiumSetDepthWrite3D(0);
    SodiumSetCullMode3D(SODIUM_CULL_FRONT);
    SodiumSetBlendMode3D(SODIUM_BLEND_NONE);
    SodiumBeginShaderMode3D(unlit);
    SodiumDrawModel(skyModel, camera.position, 1.0f, color(255, 255, 255, 255));
    SodiumEndShaderMode3D();
    SodiumSetDepthTest3D(1);
    SodiumSetDepthWrite3D(1);
    SodiumSetCullMode3D(SODIUM_CULL_NONE);
    SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
}

static void draw_stars(SodiumShader unlit, SodiumTexture sprite, const Star* stars,
                       const SodiumCamera3D* camera) {
    if (unlit.id == 0 || sprite.id == 0) {
        return;
    }
    SodiumSetDepthTest3D(0);
    SodiumSetDepthWrite3D(0);
    SodiumSetCullMode3D(SODIUM_CULL_NONE);
    SodiumSetBlendMode3D(SODIUM_BLEND_ADDITIVE);
    SodiumBeginShaderMode3D(unlit);
    for (int index = 0; index < STAR_COUNT; index++) {
        const SodiumVec3 position = SodiumVec3Add(
            camera->position, SodiumVec3Scale(stars[index].direction, STAR_DISTANCE));
        SodiumDrawBillboard(*camera, sprite, position, stars[index].size, stars[index].color);
    }
    SodiumEndShaderMode3D();
    SodiumSetDepthTest3D(1);
    SodiumSetDepthWrite3D(1);
    SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
}

int main(int argc, char** argv) {
    int takeScreenshot = 0;
    int initialFocus = 2;
    for (int argument = 1; argument < argc; argument++) {
        if (strcmp(argv[argument], "--screenshot") == 0) {
            takeScreenshot = 1;
        } else if (strcmp(argv[argument], "--focus") == 0 && argument + 1 < argc) {
            initialFocus = atoi(argv[++argument]);
        }
    }
    if (initialFocus < 0 || initialFocus >= FOCUS_COUNT) {
        initialFocus = 2;
    }
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium solar system")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    SodiumSetTargetFPS(0);

    SodiumTexture planetTextures[PLANET_COUNT];
    SodiumModel planetModels[PLANET_COUNT];
    for (int index = 0; index < PLANET_COUNT; index++) {
        SodiumImage image = make_planet_texture(kPlanets[index].texture);
        planetTextures[index] = load_texture(&image);
        planetModels[index] = load_sphere_model();
        set_model_texture(planetModels[index], planetTextures[index]);
    }

    SodiumImage moonImage = make_rock_texture(512, 256, TEX_MOON);
    SodiumTexture moonTexture = load_texture(&moonImage);
    SodiumModel moonModel = load_sphere_model();
    set_model_texture(moonModel, moonTexture);

    SodiumImage cloudImage = make_cloud_texture(1024, 512);
    SodiumTexture cloudTexture = load_texture(&cloudImage);

    SodiumImage nebulaImage = make_nebula_texture(1024, 512);
    SodiumTexture nebulaTexture = load_texture(&nebulaImage);
    SodiumModel skyModel = load_sphere_model();
    set_model_texture(skyModel, nebulaTexture);

    SodiumImage starSpriteImage = make_star_sprite(64);
    SodiumTexture starSpriteTexture = load_texture(&starSpriteImage);

    SodiumImage tailImage = make_dust_sprite(128);
    SodiumTexture tailTexture = load_texture(&tailImage);

    Star stars[STAR_COUNT];
    make_stars(stars);

    SodiumImage ringImage = make_ring_texture(1024, 64);
    SodiumTexture ringTexture = load_texture(&ringImage);
    SodiumModel ringModel = load_model(make_ring_mesh());
    set_model_texture(ringModel, ringTexture);

    SodiumImage glowImage = make_glow_texture(256);
    SodiumTexture glowTexture = load_texture(&glowImage);

    SodiumImage asteroidImage = make_rock_texture(512, 256, TEX_ASTEROID);
    SodiumTexture asteroidTexture = load_texture(&asteroidImage);
    SodiumModel asteroidModel = load_model(make_asteroid_mesh());
    set_model_texture(asteroidModel, asteroidTexture);

    static Asteroid asteroids[ASTEROID_COUNT];
    static SodiumInstance3D asteroidInstances[ASTEROID_COUNT];
    make_asteroids(asteroids);

    static CometParticle cometParticles[COMET_TAIL_PARTICLES];
    make_comet_particles(cometParticles);

    SodiumModel sunModel = load_sphere_model();

    SodiumShader unlit = SodiumLoadShader3D(kUnlitShader, NULL);
    SodiumShader planetShader = SodiumLoadShader3D(kPlanetShader, NULL);
    SodiumShader earthShader = SodiumLoadShader3D(kEarthShader, NULL);
    if (unlit.id == 0 || planetShader.id == 0 || earthShader.id == 0) {
        fprintf(stderr, "shader unavailable: %s\n", SodiumGetLastError());
    }
    if (earthShader.id != 0) {
        (void)SodiumSetShaderTexture(earthShader, 0, cloudTexture);
    }
    if (planetShader.id != 0) {
        SodiumSetShaderValue(planetShader, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    const time_t nowSeconds = time(NULL);
    const double currentJd = 2440587.5 + (double)nowSeconds / SECONDS_PER_DAY;
    double julianDay = currentJd;
    double timeScale = TIME_SCALE_DEFAULT;
    double timeDirection = 1.0;
    int paused = 0;

    int focus = initialFocus;
    int previousFocus = -1;
    float yaw = 0.35f;
    float pitch = 0.18f;
    float distance = 7.0f;
    int frame = 0;

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_SPACE)) {
            paused = !paused;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_UP)) {
            timeScale *= 2.0;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_DOWN)) {
            timeScale *= 0.5;
        }
        if (timeScale < TIME_SCALE_MIN) {
            timeScale = TIME_SCALE_MIN;
        }
        if (timeScale > TIME_SCALE_MAX) {
            timeScale = TIME_SCALE_MAX;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_B)) {
            timeDirection = -timeDirection;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_LEFT)) {
            julianDay -= 1.0;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_RIGHT)) {
            julianDay += 1.0;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_R)) {
            julianDay = currentJd;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_TAB)) {
            focus = (focus + 1) % FOCUS_COUNT;
        }
        for (int key = SODIUM_KEY_1; key <= SODIUM_KEY_8; key++) {
            if (SodiumIsKeyPressed((SodiumKey)key)) {
                focus = key - SODIUM_KEY_1;
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_9)) {
            focus = FOCUS_SUN;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_0)) {
            focus = FOCUS_MOON;
        }

        if (!paused && frame >= 3) {
            const double delta = fmin((double)SodiumGetFrameTime(), MAX_FRAME_DELTA);
            julianDay += delta * timeScale * timeDirection;
        }
        const double days = julianDay - J2000;
        update_asteroids(asteroids, asteroidInstances, days);

        SodiumVec3 positions[PLANET_COUNT];
        for (int index = 0; index < PLANET_COUNT; index++) {
            positions[index] = orbit_position(&kPlanets[index].orbit, days);
        }
        SodiumVec3 cometPositions[COMET_COUNT];
        for (int index = 0; index < COMET_COUNT; index++) {
            cometPositions[index] = orbit_position(&kComets[index].orbit, days);
        }
        const SodiumVec3 sunPosition = vec3(0.0f, 0.0f, 0.0f);
        const SodiumVec3 earthPosition = positions[2];
        const double moonAngle = fmod(days / 27.3217, 1.0) * TWO_PI;
        const SodiumVec3 moonPosition =
            vec3_add(earthPosition, vec3((float)(cos(moonAngle) * MOON_ORBIT),
                                         (float)(sin(moonAngle) * MOON_ORBIT * 0.16),
                                         (float)(sin(moonAngle) * MOON_ORBIT)));

        SodiumVec3 focusPosition;
        float focusRadius;
        const char* focusName;
        if (focus == FOCUS_SUN) {
            focusPosition = sunPosition;
            focusRadius = SUN_RADIUS;
            focusName = "Sun";
        } else if (focus == FOCUS_MOON) {
            focusPosition = moonPosition;
            focusRadius = MOON_RADIUS;
            focusName = "Moon";
        } else {
            focusPosition = positions[focus];
            focusRadius = kPlanets[focus].radius;
            focusName = kPlanets[focus].name;
        }

        if (focus != previousFocus) {
            previousFocus = focus;
            distance = focusRadius * 6.0f;
            pitch = 0.18f;
            if (focus == FOCUS_SUN) {
                yaw = 0.35f;
            } else {
                const SodiumVec3 sunDirection =
                    SodiumVec3Normalize(vec3_sub(sunPosition, focusPosition));
                yaw = atan2f(sunDirection.x, sunDirection.z);
            }
        }

        if (SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT)) {
            const SodiumVec2 delta = SodiumGetMouseDelta();
            yaw -= delta.x * 0.006f;
            pitch += delta.y * 0.006f;
            if (pitch < -1.45f) {
                pitch = -1.45f;
            }
            if (pitch > 1.45f) {
                pitch = 1.45f;
            }
        }
        const float wheel = SodiumGetMouseWheel();
        if (wheel != 0.0f) {
            distance *= powf(0.86f, wheel);
        }
        if (SodiumIsKeyDown(SODIUM_KEY_W)) {
            distance -= focusRadius * 2.0f * (float)SodiumGetFrameTime();
        }
        if (SodiumIsKeyDown(SODIUM_KEY_S)) {
            distance += focusRadius * 2.0f * (float)SodiumGetFrameTime();
        }
        const float minDistance = focusRadius * 1.15f;
        const float maxDistance = focusRadius * 140.0f;
        if (distance < minDistance) {
            distance = minDistance;
        }
        if (distance > maxDistance) {
            distance = maxDistance;
        }

        if (focus != FOCUS_SUN) {
            SodiumSetLightDirection3D(
                SodiumVec3Normalize(vec3_sub(focusPosition, sunPosition)));
        }
        const SodiumVec3 cameraOffset =
            vec3(cosf(pitch) * sinf(yaw) * distance, sinf(pitch) * distance,
                 cosf(pitch) * cosf(yaw) * distance);
        SodiumCamera3D camera;
        camera.position = vec3_add(focusPosition, cameraOffset);
        camera.target = focusPosition;
        camera.up = vec3(0.0f, 1.0f, 0.0f);
        camera.fovy = 45.0f;
        camera.projection = SODIUM_PROJECTION_PERSPECTIVE;

        SodiumBeginDrawing();
        if (takeScreenshot && frame == 2) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumClearBackground(color(0, 0, 0, 255));

        SodiumBeginMode3D(camera);
        draw_sky(unlit, skyModel, camera);
        draw_stars(unlit, starSpriteTexture, stars, &camera);

        if (unlit.id != 0) {
            SodiumBeginShaderMode3D(unlit);
        }
        SodiumDrawModel(sunModel, sunPosition, SUN_RADIUS, color(255, 228, 158, 255));
        if (unlit.id != 0) {
            SodiumEndShaderMode3D();
        }
        if (glowTexture.id != 0) {
            SodiumSetBlendMode3D(SODIUM_BLEND_ADDITIVE);
            SodiumSetDepthTest3D(0);
            SodiumSetDepthWrite3D(0);
            SodiumDrawBillboard(camera, glowTexture, sunPosition, SUN_RADIUS * 3.4f,
                                color(255, 185, 82, 255));
            SodiumDrawBillboard(camera, glowTexture, earthPosition, kPlanets[2].radius * 3.1f,
                                color(52, 118, 210, 255));
            SodiumSetDepthTest3D(1);
            SodiumSetDepthWrite3D(1);
            SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
        }

        if (earthShader.id != 0) {
            SodiumSetShaderValue(earthShader, 0, 0.0f, 0.0f, 0.0f,
                                 (float)(fmod(days * 0.02, 1.0)));
        }

        for (int index = 0; index < PLANET_COUNT; index++) {
            const SodiumShader shader = (index == 2 && earthShader.id != 0) ? earthShader
                                                                            : planetShader;
            if (shader.id != 0) {
                SodiumBeginShaderMode3D(shader);
            }
            const SodiumVec3 axis = planet_axis(&kPlanets[index]);
            SodiumDrawModelEx(planetModels[index], positions[index], axis,
                              planet_spin(&kPlanets[index], days), kPlanets[index].radius,
                              color(255, 255, 255, 255));
            if (shader.id != 0) {
                SodiumEndShaderMode3D();
            }
            if (kPlanets[index].rings && ringModel.id != 0) {
                SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
                SodiumSetDepthWrite3D(0);
                SodiumSetCullMode3D(SODIUM_CULL_NONE);
                if (unlit.id != 0) {
                    SodiumBeginShaderMode3D(unlit);
                }
                SodiumDrawModelEx(ringModel, positions[index], vec3(0.0f, 0.0f, 1.0f),
                                  kPlanets[index].tilt, kPlanets[index].radius,
                                  color(255, 255, 255, 255));
                if (unlit.id != 0) {
                    SodiumEndShaderMode3D();
                }
                SodiumSetDepthWrite3D(1);
                SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
            }
        }

        if (asteroidModel.id != 0) {
            if (planetShader.id != 0) {
                SodiumBeginShaderMode3D(planetShader);
            }
            SodiumDrawModelInstanced(asteroidModel, asteroidInstances, ASTEROID_COUNT);
            if (planetShader.id != 0) {
                SodiumEndShaderMode3D();
            }
        }

        if (planetShader.id != 0) {
            SodiumBeginShaderMode3D(planetShader);
        }
        SodiumDrawModelEx(moonModel, moonPosition, vec3(0.0f, 0.0f, 1.0f), 0.0f, MOON_RADIUS,
                          color(255, 255, 255, 255));
        if (planetShader.id != 0) {
            SodiumEndShaderMode3D();
        }

        draw_comets(unlit, tailTexture, glowTexture, camera, cometParticles, cometPositions);

        SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
        SodiumSetDepthWrite3D(1);
        SodiumSetCullMode3D(SODIUM_CULL_NONE);
        SodiumEndMode3D();

        char dateText[64];
        char speedText[64];
        format_date(julianDay, dateText, sizeof dateText);
        if (paused) {
            snprintf(speedText, sizeof speedText, "paused");
        } else {
            const double realtime = timeScale * SECONDS_PER_DAY;
            snprintf(speedText, sizeof speedText, "%s%.3gx real time",
                     timeDirection < 0.0 ? "-" : "", realtime);
        }
        SodiumDrawText("solar system simulation", 24.0f, 22.0f, 24.0f,
                       color(235, 240, 250, 255));
        SodiumDrawText(dateText, 24.0f, 56.0f, 14.0f, color(170, 195, 225, 255));
        snprintf(dateText, sizeof dateText, "speed %s", speedText);
        SodiumDrawText(dateText, 24.0f, 78.0f, 14.0f, color(150, 180, 210, 255));
        snprintf(dateText, sizeof dateText, "focus %s", focusName);
        SodiumDrawText(dateText, 24.0f, 100.0f, 14.0f, color(150, 180, 210, 255));
        SodiumDrawText("1-8 planets  9 sun  0 moon  tab cycle  space pause  B reverse  up/down speed",
                       24.0f, 130.0f, 12.0f, color(105, 125, 150, 255));
        SodiumDrawText("left/right step day", 24.0f, 152.0f, 12.0f,
                       color(105, 125, 150, 255));
        SodiumDrawText("drag to orbit   wheel or W/S to zoom   R reset to today", 24.0f, 174.0f,
                       12.0f, color(105, 125, 150, 255));

        char fpsText[32];
        snprintf(fpsText, sizeof fpsText, "%d fps", SodiumGetFPS());
        const float fpsSize = 20.0f;
        const SodiumVec2 fpsMeasure = SodiumMeasureText(fpsText, fpsSize);
        SodiumDrawText(fpsText, (float)WINDOW_WIDTH - fpsMeasure.x - 24.0f, 22.0f, fpsSize,
                       color(150, 200, 240, 255));

        SodiumEndDrawing();

        frame++;
        if (takeScreenshot && frame >= 3) {
            break;
        }
    }

    for (int index = 0; index < PLANET_COUNT; index++) {
        SodiumUnloadModel(planetModels[index]);
        SodiumUnloadTexture(planetTextures[index]);
    }
    SodiumUnloadModel(moonModel);
    SodiumUnloadTexture(moonTexture);
    SodiumUnloadTexture(cloudTexture);
    SodiumUnloadModel(skyModel);
    SodiumUnloadTexture(nebulaTexture);
    SodiumUnloadTexture(starSpriteTexture);
    SodiumUnloadTexture(tailTexture);
    SodiumUnloadModel(ringModel);
    SodiumUnloadTexture(ringTexture);
    SodiumUnloadModel(asteroidModel);
    SodiumUnloadTexture(asteroidTexture);
    SodiumUnloadModel(sunModel);
    SodiumUnloadTexture(glowTexture);
    if (unlit.id != 0) {
        SodiumUnloadShader(unlit);
    }
    if (planetShader.id != 0) {
        SodiumUnloadShader(planetShader);
    }
    if (earthShader.id != 0) {
        SodiumUnloadShader(earthShader);
    }
    SodiumCloseWindow();
    return 0;
}
