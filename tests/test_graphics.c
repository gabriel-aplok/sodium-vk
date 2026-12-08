#include "test.h"

#include "../examples/particles.h"

#include <sodium.h>

#include <SDL3_image/SDL_image.h>

#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <utime.h>

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480
#define SCREENSHOT_FILE "sodium_test_shot.png"
#define MAX_TOLERANCE 6.0
#define PARTICLE_COUNT 48
#define BATCH_TRIANGLES 200000

#ifndef SODIUM_NO_SHADERC
static const char* kTestShader =
    "#version 450\n"
    "layout(location = 0) in vec2 fragTexCoord;\n"
    "layout(location = 1) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D texture0;\n"
    "layout(push_constant) uniform Params {\n"
    "    vec2 screen;\n"
    "    vec4 values[6];\n"
    "} params;\n"
    "void main() {\n"
    "    vec4 color = texture(texture0, fragTexCoord) * fragColor;\n"
    "    outColor = vec4(color.rgb * params.values[0].x, color.a);\n"
    "}\n";

static const char* kExtraTextureShader =
    "#version 450\n"
    "layout(location = 0) in vec2 fragTexCoord;\n"
    "layout(location = 1) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D texture0;\n"
    "layout(set = 2, binding = 1) uniform sampler2D extraTexture;\n"
    "void main() {\n"
    "    outColor = texture(extraTexture, fragTexCoord) * fragColor;\n"
    "}\n";

static const char* kCustomVertexShader3D =
    "#version 450\n"
    "layout(location = 0) in vec3 inPosition;\n"
    "layout(location = 1) in vec4 inNormal;\n"
    "layout(location = 2) in vec2 inTexCoord;\n"
    "layout(location = 3) in vec4 inColor;\n"
    "layout(push_constant) uniform Push {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "void main() {\n"
    "    gl_Position = push.viewProjection * vec4(inPosition, 1.0);\n"
    "}\n";

static const char* kCustomVertexFragment3D =
    "#version 450\n"
    "layout(location = 0) out vec4 outColor;\n"
    "void main() {\n"
    "    outColor = vec4(1.0, 0.0, 0.0, 1.0);\n"
    "}\n";

static const char* kMrtFragment =
    "#version 450\n"
    "layout(location = 0) in vec2 fragTexCoord;\n"
    "layout(location = 1) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 color0;\n"
    "layout(location = 1) out vec4 color1;\n"
    "void main() {\n"
    "    color0 = vec4(1.0, 0.0, 0.0, 1.0) * fragColor.a;\n"
    "    color1 = vec4(0.0, 1.0, 0.0, 1.0) * step(0.0, fragTexCoord.x);\n"
    "}\n";

static const char* kMeshShaderCode =
    "#version 450\n"
    "#extension GL_EXT_mesh_shader : require\n"
    "layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;\n"
    "layout(triangles, max_vertices = 3, max_primitives = 1) out;\n"
    "layout(push_constant) uniform PushBlock {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "void main() {\n"
    "    SetMeshOutputsEXT(3, 1);\n"
    "    vec4 shift = vec4(push.values.x * 0.0001, 0.0, 0.0, 0.0);\n"
    "    gl_MeshVerticesEXT[0].gl_Position = vec4(-1.0, -1.0, 0.5, 1.0) + shift;\n"
    "    gl_MeshVerticesEXT[1].gl_Position = vec4(3.0, -1.0, 0.5, 1.0) + shift;\n"
    "    gl_MeshVerticesEXT[2].gl_Position = vec4(-1.0, 3.0, 0.5, 1.0) + shift;\n"
    "    gl_PrimitiveTriangleIndicesEXT[0] = uvec3(0, 1, 2);\n"
    "}\n";

static const char* kMeshFragmentCode =
    "#version 450\n"
    "layout(location = 0) out vec4 outColor;\n"
    "void main() {\n"
    "    outColor = vec4(1.0, 0.0, 0.0, 1.0);\n"
    "}\n";

static const char* kTestShader3D =
    "#version 450\n"
    "layout(location = 0) in vec3 fragWorldPosition;\n"
    "layout(location = 1) in vec3 fragNormal;\n"
    "layout(location = 2) in vec2 fragTexCoord;\n"
    "layout(location = 3) in vec4 fragColor;\n"
    "layout(location = 4) in float fragUnlit;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(push_constant) uniform Push {\n"
    "    mat4 viewProjection;\n"
    "    vec4 cameraPosition;\n"
    "    vec4 specular;\n"
    "    vec4 params;\n"
    "    vec4 values;\n"
    "} push;\n"
    "void main() {\n"
    "    float keep = (fragWorldPosition.x + fragNormal.y + fragTexCoord.x) * push.params.y;\n"
    "    keep += fragUnlit * push.params.z;\n"
    "    outColor = vec4(fragColor.rgb * push.values.xyz + vec3(keep), fragColor.a);\n"
    "}\n";
#endif

static const char* find_font(int argc, char** argv) {
    static const char* candidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    };
    if (argc > 1 && access(argv[1], R_OK) == 0) {
        return argv[1];
    }
    for (int index = 0; index < 3; index++) {
        if (access(candidates[index], R_OK) == 0) {
            return candidates[index];
        }
    }
    return NULL;
}

static const char* find_asset(const char* name) {
    static char path[512];
    const char* root = getenv("SODIUM_ASSET_DIR");
    if (root != NULL) {
        const size_t rootLength = strlen(root);
        const size_t nameLength = strlen(name);
        if (rootLength + 1 + nameLength + 1 <= sizeof path) {
            memcpy(path, root, rootLength);
            path[rootLength] = '/';
            memcpy(path + rootLength + 1, name, nameLength + 1);
            if (access(path, R_OK) == 0) {
                return path;
            }
        }
    }
    static const char* prefixes[] = {"examples/assets/", "../examples/assets/",
                                     "../../examples/assets/", "../../../examples/assets/",
                                     "../../../../examples/assets/", "assets/"};
    for (int index = 0; index < 6; index++) {
        snprintf(path, sizeof path, "%s%s", prefixes[index], name);
        if (access(path, R_OK) == 0) {
            return path;
        }
    }
    return NULL;
}

static int camera_round_trip(SodiumCamera camera) {
    static const SodiumVec2 points[] = {{0.0f, 0.0f}, {120.0f, -80.0f},
                                        {-45.0f, 210.0f}, {333.0f, 111.0f}};
    for (int index = 0; index < 4; index++) {
        const SodiumVec2 screen = SodiumWorldToScreen(camera, points[index]);
        const SodiumVec2 world = SodiumScreenToWorld(camera, screen);
        if (fabsf(world.x - points[index].x) > 0.02f ||
            fabsf(world.y - points[index].y) > 0.02f) {
            return 0;
        }
    }
    return 1;
}

static void write_u32le(FILE* file, unsigned int value) {
    unsigned char bytes[4] = {(unsigned char)(value & 0xFFu),
                              (unsigned char)((value >> 8) & 0xFFu),
                              (unsigned char)((value >> 16) & 0xFFu),
                              (unsigned char)((value >> 24) & 0xFFu)};
    fwrite(bytes, 1, sizeof bytes, file);
}

static void check_pixel(const char* path, int x, int y, const unsigned char expected[3]) {
    SDL_Surface* loaded = IMG_Load(path);
    CHECK(loaded != NULL);
    if (loaded == NULL) {
        return;
    }
    SDL_Surface* converted = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    CHECK(converted != NULL);
    if (converted != NULL) {
        CHECK(x >= 0 && y >= 0 && x < converted->w && y < converted->h);
        if (x >= 0 && y >= 0 && x < converted->w && y < converted->h) {
            const unsigned char* pixel =
                (const unsigned char*)converted->pixels +
                (size_t)y * (size_t)converted->pitch + (size_t)x * 4;
            CHECK_NEAR(pixel[0], expected[0], MAX_TOLERANCE);
            CHECK_NEAR(pixel[1], expected[1], MAX_TOLERANCE);
            CHECK_NEAR(pixel[2], expected[2], MAX_TOLERANCE);
        }
        SDL_DestroySurface(converted);
    }
    SDL_DestroySurface(loaded);
}

static int read_pixel_luminance(const char* path, int x, int y) {
    SDL_Surface* loaded = IMG_Load(path);
    CHECK(loaded != NULL);
    if (loaded == NULL) {
        return -1;
    }
    int luminance = -1;
    SDL_Surface* converted = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    CHECK(converted != NULL);
    if (converted != NULL) {
        CHECK(x >= 0 && y >= 0 && x < converted->w && y < converted->h);
        if (x >= 0 && y >= 0 && x < converted->w && y < converted->h) {
            const unsigned char* pixel =
                (const unsigned char*)converted->pixels +
                (size_t)y * (size_t)converted->pitch + (size_t)x * 4;
            luminance = pixel[0] + pixel[1] + pixel[2];
        }
        SDL_DestroySurface(converted);
    }
    SDL_DestroySurface(loaded);
    return luminance;
}

static void check_pixel_channel(const char* path, int x, int y, int highChannel,
                                int lowChannel) {
    SDL_Surface* loaded = IMG_Load(path);
    CHECK(loaded != NULL);
    if (loaded == NULL) {
        return;
    }
    SDL_Surface* converted = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    CHECK(converted != NULL);
    if (converted != NULL) {
        CHECK(x >= 0 && y >= 0 && x < converted->w && y < converted->h);
        if (x >= 0 && y >= 0 && x < converted->w && y < converted->h) {
            const unsigned char* pixel =
                (const unsigned char*)converted->pixels +
                (size_t)y * (size_t)converted->pitch + (size_t)x * 4;
            CHECK_NEAR(pixel[highChannel] - pixel[lowChannel], 200, 55);
        }
        SDL_DestroySurface(converted);
    }
    SDL_DestroySurface(loaded);
}

static void check_image(const char* path, const unsigned char corners[4][3]) {
    check_pixel(path, 0, 0, corners[0]);
    check_pixel(path, 1, 0, corners[1]);
    check_pixel(path, 0, 1, corners[2]);
    check_pixel(path, 1, 1, corners[3]);
}

static void test_images(void) {
    static const unsigned char colors[4][3] = {
        {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}};
    const unsigned char bgra[16] = {0, 0, 255, 255, 0, 255, 0, 255,
                                    255, 0, 0, 255, 255, 255, 255, 255};
    const unsigned char rgba[16] = {255, 0, 0, 255, 0, 255, 0, 255,
                                    0, 0, 255, 255, 255, 255, 255, 255};
    const unsigned char rgba16[32] = {0xFF, 0xFF, 0, 0,    0, 0,    0xFF, 0xFF,
                                      0, 0,    0xFF, 0xFF, 0, 0,    0xFF, 0xFF,
                                      0, 0,    0, 0,    0xFF, 0xFF, 0xFF, 0xFF,
                                      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const uint32_t a2b10[4] = {1023u | (3u << 30), (1023u << 10) | (3u << 30),
                               (1023u << 20) | (3u << 30),
                               1023u | (1023u << 10) | (1023u << 20) | (3u << 30)};
    const uint32_t a2r10[4] = {(1023u << 20) | (3u << 30), (1023u << 10) | (3u << 30),
                               1023u | (3u << 30),
                               (1023u << 20) | (1023u << 10) | 1023u | (3u << 30)};
    const uint16_t rgba16f[16] = {0x3C00, 0, 0, 0x3C00, 0, 0x3C00, 0, 0x3C00,
                                  0, 0, 0x3C00, 0x3C00, 0x3C00, 0x3C00, 0x3C00, 0x3C00};
    static const char* files[] = {"sodium_test_bgra.png", "sodium_test_rgba.png",
                                  "sodium_test_a2b10.png", "sodium_test_a2r10.png",
                                  "sodium_test_rgba16.png", "sodium_test_rgba16f.png"};

    CHECK(SodiumSaveImage(files[0], 2, 2, SODIUM_PIXEL_BGRA8, bgra));
    CHECK(SodiumSaveImage(files[1], 2, 2, SODIUM_PIXEL_RGBA8, rgba));
    CHECK(SodiumSaveImage(files[2], 2, 2, SODIUM_PIXEL_A2B10G10R10, a2b10));
    CHECK(SodiumSaveImage(files[3], 2, 2, SODIUM_PIXEL_A2R10G10B10, a2r10));
    CHECK(SodiumSaveImage(files[4], 2, 2, SODIUM_PIXEL_RGBA16, rgba16));
    CHECK(SodiumSaveImage(files[5], 2, 2, SODIUM_PIXEL_RGBA16F, rgba16f));
    for (int index = 0; index < 6; index++) {
        check_image(files[index], colors);
    }
    CHECK(!SodiumSaveImage(files[0], 0, 2, SODIUM_PIXEL_RGBA8, rgba));
    for (int index = 0; index < 6; index++) {
        remove(files[index]);
    }
}

static void test_compute(void) {
#ifndef SODIUM_NO_SHADERC
    static const char* source =
        "#version 450\n"
        "layout(local_size_x = 64) in;\n"
        "layout(set = 0, binding = 0) readonly buffer Input { float values[]; } inputData;\n"
        "layout(set = 0, binding = 1) writeonly buffer Output { float values[]; } outputData;\n"
        "layout(push_constant) uniform Push { vec4 params[6]; } push;\n"
        "void main() {\n"
        "    uint index = gl_GlobalInvocationID.x;\n"
        "    if (index >= uint(push.params[0].x)) return;\n"
        "    outputData.values[index] = inputData.values[index] * push.params[0].y +\n"
        "                               push.params[1].x;\n"
        "}\n";
    CHECK(SodiumLoadComputeShader(NULL).id == 0);
    const SodiumComputeShader shader = SodiumLoadComputeShader(source);
    CHECK(shader.id != 0);
    float input[8] = {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f};
    float output[8] = {0.0f};
    const SodiumStorageBuffer in = SodiumLoadStorageBuffer(sizeof input, input);
    const SodiumStorageBuffer out = SodiumLoadStorageBuffer(sizeof output, NULL);
    CHECK(in.id != 0);
    CHECK(out.id != 0);
    CHECK(SodiumBindComputeStorageBuffer(shader, 0, in));
    CHECK(SodiumBindComputeStorageBuffer(shader, 1, out));
    CHECK(!SodiumBindComputeStorageBuffer(shader, -1, in));
    CHECK(!SodiumBindComputeStorageBuffer(shader, SODIUM_COMPUTE_STORAGE_SLOTS, in));
    CHECK(!SodiumBindComputeStorageBuffer(shader, 0, (SodiumStorageBuffer){9999}));
    CHECK(SodiumSetComputeValue(shader, 0, 8.0f, 2.0f, 0.0f, 0.0f));
    CHECK(SodiumSetComputeValue(shader, 1, 1.0f, 0.0f, 0.0f, 0.0f));
    CHECK(!SodiumSetComputeValue(shader, 100, 0.0f, 0.0f, 0.0f, 0.0f));
    CHECK(!SodiumDispatchCompute(shader, 0, 1, 1));
    CHECK(SodiumReadStorageBuffer(out, output, sizeof output));

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    CHECK(SodiumDispatchCompute(shader, 1, 1, 1));
    CHECK(!SodiumReadStorageBuffer(out, output, sizeof output));
    SodiumEndDrawing();
    CHECK(SodiumReadStorageBuffer(out, output, sizeof output));
    for (int index = 0; index < 8; index++) {
        CHECK_NEAR(output[index], input[index] * 2.0f + 1.0f, 0.001);
    }

    input[0] = 10.0f;
    CHECK(SodiumUpdateStorageBuffer(in, input, sizeof input));
    CHECK(SodiumDispatchCompute(shader, 1, 1, 1));
    CHECK(SodiumReadStorageBuffer(out, output, sizeof output));
    CHECK_NEAR(output[0], 21.0f, 0.001);

    CHECK(!SodiumUpdateStorageBuffer(in, input, (int)sizeof input + 4));
    CHECK(!SodiumReadStorageBuffer(out, output, (int)sizeof output + 4));
    CHECK(!SodiumUpdateStorageBuffer(in, NULL, (int)sizeof input));

    CHECK(SodiumBindComputeStorageBuffer(shader, 0, (SodiumStorageBuffer){0}));
    CHECK(SodiumDispatchCompute(shader, 1, 1, 1));
    CHECK(SodiumReadStorageBuffer(out, output, sizeof output));
    CHECK_NEAR(output[0], 1.0f, 0.001);

    SodiumUnloadStorageBuffer((SodiumStorageBuffer){0});
    SodiumUnloadStorageBuffer((SodiumStorageBuffer){9999});
    SodiumUnloadComputeShader((SodiumComputeShader){0});
    SodiumUnloadComputeShader((SodiumComputeShader){9999});
    SodiumUnloadStorageBuffer(in);
    SodiumUnloadStorageBuffer(out);
    SodiumUnloadComputeShader(shader);
#else
    CHECK(SodiumLoadComputeShader(NULL).id == 0);
    CHECK(SodiumLoadComputeShader("void main() {}").id == 0);
#endif
}

static void test_window_controls(void) {
    CHECK(SodiumIsWindowReady());
    CHECK(SodiumIsWindowResized() == 0 || SodiumIsWindowResized() == 1);
    const SodiumVec2 windowPosition = SodiumGetWindowPosition();
    CHECK(isfinite(windowPosition.x) && isfinite(windowPosition.y));
    CHECK(SodiumGetRenderWidth() == SodiumGetScreenWidth());
    CHECK(SodiumGetRenderHeight() == SodiumGetScreenHeight());
    CHECK(SodiumIsCursorOnScreen() == 0 || SodiumIsCursorOnScreen() == 1);
    SodiumSetWindowTitle("sodium test window");
    CHECK(!SodiumSetWindowSize(0, 100));
    CHECK(!SodiumSetWindowSize(100, -1));
    CHECK(SodiumSetWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT));
    CHECK(!SodiumIsWindowFullscreen());
    CHECK(SodiumSetWindowFullscreen(0));
    CHECK(!SodiumIsWindowFullscreen());
    SodiumHideCursor();
    CHECK(SodiumIsCursorHidden());
    SodiumShowCursor();
    CHECK(!SodiumIsCursorHidden());
    SodiumSetMousePosition(10.0f, 10.0f);
    CHECK(!SodiumSetWindowIcon("sodium_missing_icon.png"));
    const char* iconPath = find_asset("checker.png");
    if (iconPath != NULL) {
        CHECK(SodiumSetWindowIcon(iconPath));
    }
    SodiumSetWindowTitle(NULL);

    CHECK(SodiumIsWindowResizable());
    CHECK(SodiumSetWindowResizable(0));
    CHECK(!SodiumIsWindowResizable());
    CHECK(SodiumSetWindowResizable(1));
    CHECK(SodiumIsWindowResizable());
    CHECK(!SodiumIsWindowBorderless());
    CHECK(SodiumSetWindowBorderless(1));
    CHECK(SodiumIsWindowBorderless());
    CHECK(SodiumSetWindowBorderless(0));
    CHECK(!SodiumIsWindowBorderless());
    (void)SodiumSetWindowAlwaysOnTop(1);
    (void)SodiumSetWindowAlwaysOnTop(0);

    CHECK(SodiumSetWindowState(SODIUM_WINDOW_STATE_BORDERLESS));
    CHECK((SodiumGetWindowState() & SODIUM_WINDOW_STATE_BORDERLESS) != 0);
    CHECK(SodiumClearWindowState(SODIUM_WINDOW_STATE_BORDERLESS));
    CHECK((SodiumGetWindowState() & SODIUM_WINDOW_STATE_BORDERLESS) == 0);
    CHECK(SodiumSetWindowState(SODIUM_WINDOW_STATE_RESIZABLE));
    CHECK((SodiumGetWindowState() & SODIUM_WINDOW_STATE_RESIZABLE) != 0);
    CHECK(SodiumClearWindowState(SODIUM_WINDOW_STATE_RESIZABLE));
    CHECK((SodiumGetWindowState() & SODIUM_WINDOW_STATE_RESIZABLE) == 0);
    CHECK(SodiumSetWindowState(SODIUM_WINDOW_STATE_RESIZABLE));
    CHECK(!SodiumSetWindowState(0x80000000u));
    CHECK(!SodiumClearWindowState(0x80000000u));

    CHECK_NEAR(SodiumGetLightDirection3D().y, -1.0, 0.001);
    CHECK_NEAR(SodiumGetLightAmbient3D(), 0.35, 0.001);
    CHECK(SodiumSetLightDirection3D((SodiumVec3){1.0f, 0.0f, 0.0f}));
    CHECK_NEAR(SodiumGetLightDirection3D().x, 1.0, 0.001);
    CHECK(SodiumSetLightDirection3D((SodiumVec3){-0.45f, -1.0f, -0.35f}));
    CHECK(!SodiumSetLightDirection3D((SodiumVec3){0.0f, 0.0f, 0.0f}));
    CHECK(!SodiumSetLightDirection3D((SodiumVec3){NAN, 0.0f, 0.0f}));
    CHECK(SodiumSetLightAmbient3D(0.5f));
    CHECK_NEAR(SodiumGetLightAmbient3D(), 0.5, 0.001);
    CHECK(!SodiumSetLightAmbient3D(-0.1f));
    CHECK(!SodiumSetLightAmbient3D(1.1f));
    CHECK(!SodiumSetLightAmbient3D(NAN));
    CHECK(SodiumSetLightAmbient3D(0.35f));

    CHECK(SodiumIsLightEnabled3D());
    CHECK(SodiumSetLightEnabled3D(0));
    CHECK(!SodiumIsLightEnabled3D());
    CHECK(SodiumSetLightEnabled3D(1));
    CHECK(SodiumIsLightEnabled3D());
    SodiumResetLight3D();
    CHECK_NEAR(SodiumGetLightDirection3D().y, -1.0, 0.001);
    CHECK_NEAR(SodiumGetLightAmbient3D(), 0.35, 0.001);
    CHECK(SodiumIsLightEnabled3D());

    CHECK(SodiumSetWindowOpacity(0.5f));
    CHECK_NEAR(SodiumGetWindowOpacity(), 0.5, 0.01);
    CHECK(SodiumSetWindowOpacity(1.0f));
    CHECK_NEAR(SodiumGetWindowOpacity(), 1.0, 0.01);
    CHECK(!SodiumSetWindowOpacity(-0.1f));
    CHECK(!SodiumSetWindowOpacity(1.1f));
    CHECK(!SodiumSetWindowOpacity(NAN));

    CHECK(SodiumSetWindowMinimumSize(200, 150));
    int minimumWidth = 0;
    int minimumHeight = 0;
    SodiumGetWindowMinimumSize(&minimumWidth, &minimumHeight);
    CHECK(minimumWidth == 200);
    CHECK(minimumHeight == 150);
    CHECK(SodiumSetWindowMinimumSize(0, 0));
    SodiumGetWindowMinimumSize(&minimumWidth, &minimumHeight);
    CHECK(minimumWidth == 0);
    CHECK(minimumHeight == 0);
    CHECK(!SodiumSetWindowMinimumSize(-1, 100));
    CHECK(SodiumSetWindowMaximumSize(2000, 1500));
    CHECK(SodiumSetWindowMaximumSize(0, 0));
    CHECK(!SodiumSetWindowMaximumSize(-1, 100));
    SodiumSetWindowFocused();

    const int monitorCount = SodiumGetMonitorCount();
    CHECK(monitorCount > 0);
    if (monitorCount > 0) {
        const SodiumRectangle bounds = SodiumGetMonitorBounds(0);
        CHECK(bounds.width > 0.0f);
        CHECK(bounds.height > 0.0f);
        CHECK(SodiumGetMonitorScale(0) > 0.0f);
        CHECK(SodiumGetMonitorRefreshRate(0) >= 0);
        CHECK(SodiumGetMonitorName(0) != NULL);
        CHECK(SodiumGetCurrentMonitor() >= 0);
        CHECK(SodiumSetWindowMonitor(0));
    }
    CHECK(SodiumGetMonitorBounds(-1).width == 0.0f);
    CHECK(SodiumGetMonitorName(999) == NULL);
    CHECK_NEAR(SodiumGetMonitorScale(-1), 1.0, 0.001);
    CHECK(SodiumGetMonitorRefreshRate(-1) == 0);
    CHECK(SodiumGetWindowScale() > 0.0f);
    const SodiumRectangle safeArea = SodiumGetWindowSafeArea();
    CHECK(safeArea.width > 0.0f);
    CHECK(safeArea.height > 0.0f);
    CHECK(safeArea.x >= 0.0f);
    CHECK(safeArea.y >= 0.0f);
    CHECK(safeArea.x + safeArea.width <= (float)SodiumGetScreenWidth() + 0.5f);
    CHECK(safeArea.y + safeArea.height <= (float)SodiumGetScreenHeight() + 0.5f);

    CHECK(SodiumSetClipboardText("sodium clipboard"));
    (void)SodiumWindowShouldClose();
    CHECK(strcmp(SodiumGetClipboardText(), "sodium clipboard") == 0);
    CHECK(SodiumSetClipboardText(NULL));
    (void)SodiumWindowShouldClose();
    CHECK(strcmp(SodiumGetClipboardText(), "") == 0);

    SodiumAutomationEvent keyEvent;
    memset(&keyEvent, 0, sizeof keyEvent);
    keyEvent.type = SODIUM_AUTOMATION_KEY_DOWN;
    keyEvent.key = SODIUM_KEY_A;
    CHECK(SodiumReplayAutomationEvent(&keyEvent));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumIsKeyPressed(SODIUM_KEY_A));
    keyEvent.type = SODIUM_AUTOMATION_KEY_UP;
    CHECK(SodiumReplayAutomationEvent(&keyEvent));
    (void)SodiumWindowShouldClose();
    CHECK(!SodiumIsKeyDown(SODIUM_KEY_A));
}

static void test_action_map(void) {
    SodiumInputMap* map = SodiumCreateInputMap(2);
    CHECK(map != NULL);
    CHECK(SodiumBindActionKey(map, 0, SODIUM_KEY_A));
    CHECK(SodiumBindActionButton(map, 0, SODIUM_GAMEPAD_A));
    CHECK(SodiumBindActionAxis(map, 1, SODIUM_GAMEPAD_LEFT_X, 0.2f));

    SDL_Event event;
    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_A;
    event.key.key = SDLK_A;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    SodiumUpdateInputMap(map);
    CHECK(SodiumIsKeyDown(SODIUM_KEY_A));
    CHECK(SodiumIsActionDown(map, 0));
    CHECK(SodiumIsActionPressed(map, 0));
    CHECK_NEAR(SodiumGetActionValue(map, 0), 1.0, 0.001);

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_KEY_UP;
    event.key.scancode = SDL_SCANCODE_A;
    event.key.key = SDLK_A;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    SodiumUpdateInputMap(map);
    CHECK(!SodiumIsKeyDown(SODIUM_KEY_A));
    CHECK(!SodiumIsActionDown(map, 0));
    CHECK(!SodiumIsActionPressed(map, 0));
    CHECK_NEAR(SodiumGetActionValue(map, 0), 0.0, 0.001);
    SodiumDestroyInputMap(map);
}

static void test_pointer_and_touch_events(void) {
    while (SodiumGetKeyPressed() != SODIUM_KEY_UNKNOWN) {
    }

    SDL_Event event;
    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_A;
    event.key.key = SDLK_A;
    CHECK(SDL_PushEvent(&event));
    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_B;
    event.key.key = SDLK_B;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumIsKeyPressed(SODIUM_KEY_A));
    CHECK(SodiumIsKeyPressed(SODIUM_KEY_B));
    CHECK(SodiumIsKeyDown(SODIUM_KEY_A));
    CHECK(SodiumIsKeyDown(SODIUM_KEY_B));
    CHECK(SodiumGetKeyPressed() == SODIUM_KEY_A);
    CHECK(SodiumGetKeyPressed() == SODIUM_KEY_B);
    CHECK(SodiumGetKeyPressed() == SODIUM_KEY_UNKNOWN);
    CHECK(!SodiumIsKeyReleased(SODIUM_KEY_A));

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_KEY_UP;
    event.key.scancode = SDL_SCANCODE_A;
    event.key.key = SDLK_A;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumIsKeyReleased(SODIUM_KEY_A));
    CHECK(!SodiumIsKeyDown(SODIUM_KEY_A));
    CHECK(!SodiumIsKeyPressed(SODIUM_KEY_A));
    CHECK(!SodiumIsKeyReleased(SODIUM_KEY_B));

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.button = SDL_BUTTON_LEFT;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT));
    CHECK(SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT));
    CHECK(!SodiumIsMouseButtonReleased(SODIUM_MOUSE_LEFT));

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = SDL_BUTTON_LEFT;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(!SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT));
    CHECK(!SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT));
    CHECK(SodiumIsMouseButtonReleased(SODIUM_MOUSE_LEFT));

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.y = 2.0f;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK_NEAR(SodiumGetMouseWheel(), 2.0, 0.001);
    (void)SodiumWindowShouldClose();
    CHECK_NEAR(SodiumGetMouseWheel(), 0.0, 0.001);

    for (int cursor = 0; cursor < SODIUM_MOUSE_CURSOR_COUNT; cursor++) {
        CHECK(SodiumSetMouseCursor((SodiumMouseCursor)cursor));
        CHECK(SodiumGetMouseCursor() == (SodiumMouseCursor)cursor);
    }
    CHECK(!SodiumSetMouseCursor(SODIUM_MOUSE_CURSOR_COUNT));
    CHECK(!SodiumSetMouseCursor((SodiumMouseCursor)-1));

    const float width = (float)SodiumGetScreenWidth();
    const float height = (float)SodiumGetScreenHeight();
    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_FINGER_DOWN;
    event.tfinger.fingerID = 7;
    event.tfinger.x = 0.25f;
    event.tfinger.y = 0.5f;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumGetTouchCount() == 1);
    SodiumVec2 touch = SodiumGetTouchPosition(0);
    CHECK_NEAR(touch.x, width * 0.25f, 1.0);
    CHECK_NEAR(touch.y, height * 0.5f, 1.0);
    CHECK(SodiumGetTouchPosition(1).x == 0.0f);

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_FINGER_MOTION;
    event.tfinger.fingerID = 7;
    event.tfinger.x = 0.75f;
    event.tfinger.y = 0.25f;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumGetTouchCount() == 1);
    touch = SodiumGetTouchPosition(0);
    CHECK_NEAR(touch.x, width * 0.75f, 1.0);
    CHECK_NEAR(touch.y, height * 0.25f, 1.0);

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_FINGER_UP;
    event.tfinger.fingerID = 7;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumGetTouchCount() == 0);
    CHECK(SodiumGetTouchPosition(0).x == 0.0f);

    (void)SodiumWindowShouldClose();
    const SodiumVec2 first = SodiumGetMousePosition();
    (void)SodiumWindowShouldClose();
    const SodiumVec2 second = SodiumGetMousePosition();
    const SodiumVec2 mouseDelta = SodiumGetMouseDelta();
    CHECK_NEAR(mouseDelta.x, second.x - first.x, 1.0);
    CHECK_NEAR(mouseDelta.y, second.y - first.y, 1.0);
}

static void test_text_editing(void) {
    char buffer[32];
    SodiumTextInput input;
    SodiumInitTextInput(&input, buffer, (int)sizeof buffer, 0);
    SodiumSetTextInputText(&input, "clipboard");
    SodiumSelectAllTextInput(&input);
    SodiumCopyTextInput(&input);
    SodiumSetTextInputText(&input, "");
    SodiumPasteTextInput(&input);
    CHECK(strcmp(buffer, "clipboard") == 0);
    SodiumSelectAllTextInput(&input);
    SodiumCutTextInput(&input);
    CHECK(strcmp(buffer, "") == 0);
    SodiumPasteTextInput(&input);
    CHECK(strcmp(buffer, "clipboard") == 0);
    char crlfBuffer[16];
    SodiumTextInput crlf;
    SodiumInitTextInput(&crlf, crlfBuffer, (int)sizeof crlfBuffer, 1);
    SodiumSetTextInputText(&crlf, "a\r\nb");
    SodiumSelectAllTextInput(&crlf);
    SodiumCopyTextInput(&crlf);
    SodiumSetTextInputText(&input, "");
    SodiumPasteTextInput(&input);
    CHECK(strcmp(buffer, "a b") == 0);

    char multilineBuffer[16];
    SodiumTextInput multiline;
    SodiumInitTextInput(&multiline, multilineBuffer, (int)sizeof multilineBuffer, 1);
    SodiumSetTextInputText(&multiline, "one\ntwo");
    SodiumSelectAllTextInput(&multiline);
    SodiumCopyTextInput(&multiline);
    SodiumSetTextInputText(&input, "");
    SodiumPasteTextInput(&input);
    CHECK(strcmp(buffer, "one two") == 0);
}

static void test_text_editing_ime(void) {
    SDL_Event event;
    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_TEXT_EDITING;
    event.edit.text = "compose";
    event.edit.start = 3;
    event.edit.length = 2;
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    int cursor = -1;
    const char* editing = SodiumGetTextEditing(&cursor);
    CHECK(editing != NULL);
    CHECK(strcmp(editing, "compose") == 0);
    CHECK(cursor == 3);

    memset(&event, 0, sizeof event);
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.text = "committed";
    CHECK(SDL_PushEvent(&event));
    (void)SodiumWindowShouldClose();
    CHECK(SodiumGetTextEditing(&cursor)[0] == '\0');
}

static void test_atlas_and_assets(const char* fontPath) {
    char atlasPath[512] = "";
    char texturePath[512] = "";
    const char* found = find_asset("effects.atlas");
    if (found != NULL) {
        snprintf(atlasPath, sizeof atlasPath, "%s", found);
    }
    found = find_asset("checker.png");
    if (found != NULL) {
        snprintf(texturePath, sizeof texturePath, "%s", found);
    }

    if (atlasPath[0] != '\0') {
        SodiumAtlas* atlas = SodiumLoadAtlas(atlasPath);
        CHECK(atlas != NULL);
        if (atlas != NULL) {
            CHECK(SodiumAtlasTexture(atlas).id != 0);
            CHECK(SodiumGetAtlasFrameCount(atlas) == 8);
            SodiumRectangle rectangle;
            CHECK(SodiumGetAtlasFrame(atlas, "cell_5", &rectangle));
            CHECK_NEAR(rectangle.x, 64.0, 0.01);
            CHECK_NEAR(rectangle.y, 64.0, 0.01);
            CHECK_NEAR(rectangle.width, 64.0, 0.01);
            CHECK_NEAR(rectangle.height, 64.0, 0.01);
            CHECK(!SodiumGetAtlasFrame(atlas, "missing", &rectangle));
            CHECK(SodiumGetAtlasFrameName(atlas, 0) != NULL);
            CHECK(SodiumGetAtlasFrameName(atlas, -1) == NULL);
            CHECK(SodiumGetAtlasFrameName(atlas, 8) == NULL);
            SodiumUnloadAtlas(atlas);
        }
        CHECK(SodiumLoadAtlas("sodium_missing.atlas") == NULL);
        CHECK(SodiumLoadAtlas(NULL) == NULL);
        SodiumUnloadAtlas(NULL);
        SodiumRectangle rectangle;
        CHECK(!SodiumGetAtlasFrame(NULL, "cell_0", &rectangle));
        CHECK(SodiumGetAtlasFrameCount(NULL) == 0);
    } else {
        printf("graphics: atlas asset not found, skipped atlas checks\n");
    }

    if (texturePath[0] != '\0') {
        SodiumAssetManager* manager = SodiumCreateAssetManager();
        CHECK(manager != NULL);
        const SodiumTexture first = SodiumGetTextureAsset(manager, texturePath);
        const SodiumTexture second = SodiumGetTextureAsset(manager, texturePath);
        CHECK(first.id != 0);
        CHECK(first.id == second.id);
        CHECK(SodiumReleaseTextureAsset(manager, texturePath));
        CHECK(SodiumReleaseTextureAsset(manager, texturePath));
        CHECK(!SodiumReleaseTextureAsset(manager, texturePath));
        const SodiumTexture textureBefore = SodiumGetTextureAsset(manager, texturePath);
        CHECK(textureBefore.id != 0);

        SodiumAtlas* assetAtlas = NULL;
        SodiumTexture atlasTextureBefore;
        atlasTextureBefore.id = 0;
        if (atlasPath[0] != '\0') {
            assetAtlas = SodiumGetAtlasAsset(manager, atlasPath);
            CHECK(assetAtlas != NULL);
            atlasTextureBefore = SodiumAtlasTexture(assetAtlas);
            CHECK(atlasTextureBefore.id != 0);
        }
        SodiumFont fontBefore;
        fontBefore.id = 0;
        if (fontPath != NULL) {
            fontBefore = SodiumGetFontAsset(manager, fontPath, 18);
            CHECK(fontBefore.id != 0);
        }

        CHECK(SodiumReloadAssets(manager) >= 1);
        CHECK(SodiumGetTextureAsset(manager, texturePath).id == textureBefore.id);
        CHECK(SodiumReleaseTextureAsset(manager, texturePath));
        if (assetAtlas != NULL) {
            CHECK(SodiumGetAtlasFrameCount(assetAtlas) == 8);
            CHECK(SodiumAtlasTexture(assetAtlas).id == atlasTextureBefore.id);
        }
        if (fontBefore.id != 0) {
            CHECK(SodiumGetFontAsset(manager, fontPath, 18).id == fontBefore.id);
            CHECK(SodiumReleaseFontAsset(manager, fontPath, 18));
        }

        struct stat status;
        CHECK(stat(texturePath, &status) == 0);
        struct utimbuf changed;
        changed.actime = status.st_atime;
        changed.modtime = status.st_mtime + 10;
        CHECK(utime(texturePath, &changed) == 0);
        CHECK(SodiumUpdateAssets(manager) >= 1);
        changed.modtime = status.st_mtime;
        CHECK(utime(texturePath, &changed) == 0);
        CHECK(SodiumGetTextureAsset(manager, texturePath).id == textureBefore.id);
        CHECK(SodiumReleaseTextureAsset(manager, texturePath));
        CHECK(SodiumReleaseTextureAsset(manager, texturePath));
        if (assetAtlas != NULL) {
            CHECK(SodiumReleaseAtlasAsset(manager, atlasPath));
            CHECK(!SodiumReleaseAtlasAsset(manager, atlasPath));
        }
        if (fontBefore.id != 0) {
            CHECK(SodiumReleaseFontAsset(manager, fontPath, 18));
            CHECK(!SodiumReleaseFontAsset(manager, fontPath, 18));
        }

        CHECK(SodiumGetTextureAsset(NULL, texturePath).id == 0);
        CHECK(SodiumGetFontAsset(NULL, "x", 12).id == 0);
        CHECK(SodiumGetAtlasAsset(NULL, "x") == NULL);
        CHECK(!SodiumReleaseTextureAsset(NULL, "x"));
        CHECK(!SodiumReleaseFontAsset(NULL, "x", 12));
        CHECK(!SodiumReleaseAtlasAsset(NULL, "x"));
        CHECK(SodiumReloadAssets(NULL) == 0);
        CHECK(SodiumUpdateAssets(NULL) == 0);
        CHECK(!SodiumReloadTexture((SodiumTexture){999}, texturePath));
        CHECK(!SodiumReloadTexture((SodiumTexture){0}, texturePath));
        CHECK(!SodiumReloadTexture(textureBefore, NULL));
        if (fontPath != NULL) {
            CHECK(!SodiumReloadFont((SodiumFont){999}, fontPath, 18));
            CHECK(!SodiumReloadFont((SodiumFont){0}, fontPath, 18));
        }
        SodiumDestroyAssetManager(manager);
    } else {
        printf("graphics: texture asset not found, skipped asset checks\n");
    }
    SodiumDestroyAssetManager(NULL);
}

static void test_atlas_parser_edges(void) {
    const char* checker = find_asset("checker.png");
    if (checker == NULL) {
        return;
    }
    char imagePath[1024];
    if (checker[0] == '/') {
        const size_t length = strlen(checker);
        if (length >= sizeof imagePath) {
            return;
        }
        memcpy(imagePath, checker, length + 1);
    } else {
        char directory[512];
        if (getcwd(directory, sizeof directory) == NULL) {
            return;
        }
        const size_t directoryLength = strlen(directory);
        const size_t checkerLength = strlen(checker);
        if (directoryLength + 1 + checkerLength + 1 > sizeof imagePath) {
            return;
        }
        memcpy(imagePath, directory, directoryLength);
        imagePath[directoryLength] = '/';
        memcpy(imagePath + directoryLength + 1, checker, checkerLength + 1);
    }
    const char* path = "sodium_test_atlas.atlas";
    FILE* file = fopen(path, "wb");
    CHECK(file != NULL);
    if (file == NULL) {
        return;
    }
    fprintf(file, "%s\n", imagePath);
    fprintf(file, "size: 64, 64\n");
    fprintf(file, "name:with:colon\n  xy: 0, 0\n  size: 16, 16\n");
    fprintf(file, "rotated\n  rotate: true\n  xy: 16, 0\n  size: 16, 16\n");
    char longLine[1200];
    memset(longLine, 'x', sizeof longLine - 2);
    longLine[sizeof longLine - 2] = '\n';
    longLine[sizeof longLine - 1] = '\0';
    fputs(longLine, file);
    fprintf(file, "spaced\n  xy: 32, 32\n  size: 8, 8\n");
    fclose(file);

    SodiumAtlas* atlas = SodiumLoadAtlas(path);
    CHECK(atlas != NULL);
    if (atlas != NULL) {
        CHECK(SodiumGetAtlasFrameCount(atlas) == 2);
        SodiumRectangle rectangle;
        CHECK(SodiumGetAtlasFrame(atlas, "name:with:colon", &rectangle));
        CHECK_NEAR(rectangle.x, 0.0, 0.01);
        CHECK(SodiumGetAtlasFrame(atlas, "spaced", &rectangle));
        CHECK_NEAR(rectangle.x, 32.0, 0.01);
        CHECK(!SodiumGetAtlasFrame(atlas, "rotated", &rectangle));
        SodiumUnloadAtlas(atlas);
    }
    remove(path);
}

static void test_sprite_animation(void) {
    const SodiumSpriteAnimation looping = {{4, 2}, 1, 5, 0.1f, 1};
    SodiumSpritePlayer player;
    SodiumPlaySpriteAnimation(&player, &looping);
    CHECK(player.frame == 0);
    CHECK(player.playing == 1);
    SodiumUpdateSpriteAnimation(&player, &looping, 0.25f);
    CHECK(player.frame == 2);
    SodiumUpdateSpriteAnimation(&player, &looping, 1.0f);
    CHECK(player.playing == 1);
    CHECK(player.frame >= 0 && player.frame < looping.frameCount);

    const SodiumSpriteAnimation once = {{4, 2}, 0, 3, 0.1f, 0};
    SodiumPlaySpriteAnimation(&player, &once);
    SodiumUpdateSpriteAnimation(&player, &once, 1.0f);
    CHECK(player.playing == 0);
    CHECK(player.frame == once.frameCount - 1);

    static const SodiumRectangle clipFrames[] = {{0.0f, 0.0f, 8.0f, 8.0f},
                                                 {8.0f, 0.0f, 16.0f, 8.0f},
                                                 {0.0f, 8.0f, 8.0f, 16.0f}};
    const SodiumSpriteClip clip = {clipFrames, 3, 0.2f, 0};
    SodiumPlaySpriteClip(&player, &clip);
    CHECK(player.frame == 0);
    CHECK(player.playing == 1);
    SodiumUpdateSpriteClip(&player, &clip, 0.25f);
    CHECK(player.frame == 1);
    SodiumUpdateSpriteClip(&player, &clip, 1.0f);
    CHECK(player.playing == 0);
    CHECK(player.frame == 2);

    SodiumPlaySpriteAnimation(&player, &looping);
    SodiumUpdateSpriteAnimation(&player, &looping, 1.0e20f);
    CHECK(player.frame >= 0 && player.frame < looping.frameCount);
    SodiumPlaySpriteAnimation(&player, &once);
    SodiumUpdateSpriteAnimation(&player, &once, 1.0e20f);
    CHECK(player.playing == 0);
    CHECK(player.frame == once.frameCount - 1);
}

static void test_particles(void) {
    ExampleParticle particles[2];
    memset(particles, 0, sizeof particles);
    particles[0].position = (SodiumVec2){0.0f, 0.0f};
    particles[0].velocity = (SodiumVec2){10.0f, 0.0f};
    particles[0].life = 1.0f;
    particles[0].maxLife = 1.0f;
    particles[0].size = 4.0f;
    particles[0].color = (SodiumColor){255, 128, 64, 255};
    particles[1].life = 0.05f;
    particles[1].maxLife = 0.05f;
    particles[1].size = 2.0f;
    particles[1].color = (SodiumColor){255, 255, 255, 255};
    example_update_particle_array(particles, 2, (SodiumVec2){0.0f, 100.0f}, 1.0f, 0.1f);
    CHECK_NEAR(particles[0].position.x, 1.0, 0.001);
    CHECK_NEAR(particles[0].position.y, 1.0, 0.001);
    CHECK_NEAR(particles[0].velocity.y, 10.0, 0.001);
    CHECK_NEAR(particles[0].life, 0.9, 0.001);
    CHECK_NEAR(particles[1].life, 0.0, 0.001);
}

static void test_particle_system(void) {
    ExampleParticleSystem* system = example_create_particles(8);
    CHECK(system != NULL);
    if (system == NULL) {
        return;
    }
    ExampleParticleEmitter emitter;
    memset(&emitter, 0, sizeof emitter);
    emitter.position = (SodiumVec2){10.0f, 20.0f};
    emitter.velocity = (SodiumVec2){0.0f, -50.0f};
    emitter.spread = (SodiumVec2){5.0f, 5.0f};
    emitter.rate = 4.0f;
    emitter.lifeMin = 0.5f;
    emitter.lifeMax = 1.0f;
    emitter.sizeMin = 1.0f;
    emitter.sizeMax = 3.0f;
    emitter.color = (SodiumColor){255, 200, 100, 255};
    example_set_particle_emitter(system, emitter);
    example_set_particle_physics(system, (SodiumVec2){0.0f, 100.0f}, 0.5f);
    example_emit_particles(system, 3);
    CHECK(example_particle_count(system) == 3);
    example_update_particles(system, 0.25f);
    CHECK(example_particle_count(system) == 4);
    example_update_particles(system, 1.0f);
    CHECK(example_particle_count(system) <= 8);
    example_update_particles(system, 1.0e20f);
    CHECK(example_particle_count(system) <= 8);
    example_draw_particles(system);
    example_destroy_particles(system);
    CHECK(example_create_particles(0) == NULL);
}

static void draw_effects(SodiumTexture spriteSheet, SodiumTexture panel,
                         const SodiumSpriteAnimation* animation, SodiumSpritePlayer* player,
                         ExampleParticle* particles, float deltaTime) {
    SodiumUpdateSpriteAnimation(player, animation, deltaTime);
    SodiumDrawSpriteAnimation(spriteSheet, animation, player, (SodiumRectangle){430.0f, 300.0f, 96.0f, 48.0f},
                              (SodiumVec2){48.0f, 24.0f}, (float)SodiumGetTime() * 40.0f, 0, 0,
                              (SodiumColor){255, 255, 255, 255});
    SodiumDrawSprite(spriteSheet, (SodiumSpriteSheet){4, 2}, 3,
                     (SodiumRectangle){540.0f, 300.0f, 64.0f, 32.0f},
                     (SodiumVec2){32.0f, 16.0f}, 0.0f, 1, 0,
                     (SodiumColor){255, 255, 255, 255});
    static const SodiumRectangle clipFrames[] = {{0.0f, 0.0f, 48.0f, 32.0f},
                                                 {48.0f, 0.0f, 40.0f, 32.0f}};
    const SodiumSpriteClip clip = {clipFrames, 2, 0.2f, 1};
    SodiumSpritePlayer clipPlayer;
    SodiumPlaySpriteClip(&clipPlayer, &clip);
    SodiumDrawSpriteClip(spriteSheet, &clip, &clipPlayer,
                         (SodiumRectangle){540.0f, 340.0f, 60.0f, 32.0f},
                         (SodiumVec2){30.0f, 16.0f}, 0.0f, 0, 0,
                         (SodiumColor){255, 255, 255, 255});
    SodiumDrawNineSlice(panel, (SodiumRectangle){430.0f, 360.0f, 180.0f, 90.0f}, 4.0f,
                        (SodiumColor){255, 255, 255, 255});
    SodiumDrawNineSliceEx(panel, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                          (SodiumRectangle){620.0f, 360.0f, 120.0f, 80.0f}, 4.0f, 2.0f,
                          6.0f, 3.0f, (SodiumVec2){60.0f, 40.0f}, 12.0f,
                          (SodiumColor){255, 255, 255, 255});
    SodiumSetBlendMode(SODIUM_BLEND_ADDITIVE);
    example_draw_particle_array(particles, PARTICLE_COUNT);
    SodiumSetBlendMode(SODIUM_BLEND_ALPHA);
}

static void draw_scene(SodiumTexture texture, SodiumTexture targetTexture, SodiumShader shader,
                       SodiumFont font, SodiumFont codepointFont) {
    const SodiumCamera camera = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f},
                                 {0.0f, 0.0f},
                                 30.0f,
                                 1.5f};
    SodiumBeginCamera(camera);
    SodiumDrawRectanglePro(-220.0f, -160.0f, 180.0f, 120.0f, (SodiumVec2){90.0f, 60.0f},
                           25.0f, (SodiumColor){230, 80, 60, 255});
    SodiumDrawCircle(220.0f, -120.0f, 60.0f, (SodiumColor){60, 170, 230, 255});
    SodiumBeginScissorWorld(-900.0f, -900.0f, 220.0f, 180.0f);
    SodiumDrawRectangle(-900.0f, -900.0f, 400.0f, 300.0f, (SodiumColor){240, 180, 60, 255});
    SodiumEndScissor();
    SodiumBeginScissor(-40.0f, -20.0f, 120.0f, 90.0f);
    SodiumDrawRectangle(-80.0f, -60.0f, 240.0f, 160.0f, (SodiumColor){120, 220, 140, 255});
    SodiumEndScissor();
    SodiumEndCamera();

    SodiumDrawTexture(texture, 24.0f, 300.0f, (SodiumColor){255, 255, 255, 255});
    SodiumDrawTexturePro(targetTexture, 560.0f, 360.0f, 64.0f, 48.0f,
                         (SodiumColor){255, 255, 255, 255});

    const SodiumMeshVertex mesh[3] = {
        {300.0f, 380.0f, 0.0f, 0.0f, {255, 60, 60, 255}},
        {360.0f, 440.0f, 1.0f, 0.0f, {60, 255, 60, 255}},
        {420.0f, 360.0f, 1.0f, 1.0f, {60, 60, 255, 255}},
    };
    SodiumDrawMesh(mesh, 3, texture, (SodiumColor){255, 255, 255, 255});
    SodiumDrawMesh(mesh, 3, (SodiumTexture){0}, (SodiumColor){255, 255, 255, 255});
    const SodiumInstance2D instances[2] = {
        {{500.0f, 400.0f}, 0.0f, {1.0f, 1.0f}, {255, 255, 255, 255}},
        {{580.0f, 400.0f}, 30.0f, {0.5f, 2.0f}, {255, 180, 90, 255}},
    };
    SodiumDrawMeshInstanced(mesh, 3, instances, 2, texture,
                            (SodiumColor){255, 255, 255, 255});
    SodiumDrawMeshInstanced(mesh, 3, instances, 2, (SodiumTexture){0},
                            (SodiumColor){255, 255, 255, 255});

    static const SodiumBlendMode modes[4] = {SODIUM_BLEND_ALPHA, SODIUM_BLEND_ADDITIVE,
                                             SODIUM_BLEND_MULTIPLY, SODIUM_BLEND_NONE};
    for (int index = 0; index < 4; index++) {
        SodiumSetBlendMode(modes[index]);
        SodiumDrawCircle(60.0f + (float)index * 60.0f, 120.0f, 30.0f,
                         (SodiumColor){200, 120, 250, 180});
    }
    SodiumSetBlendMode(SODIUM_BLEND_ALPHA);

    if (shader.id != 0) {
        SodiumSetShaderValue(shader, 0, 1.2f, 0.0f, 0.0f, 0.0f);
        SodiumBeginShaderMode(shader);
        SodiumDrawRectangle(500.0f, 40.0f, 100.0f, 80.0f, (SodiumColor){200, 220, 255, 255});
        SodiumEndShaderMode();
    }

    SodiumDrawText("SODIUM TEST 123", 24.0f, 24.0f, 16.0f,
                   (SodiumColor){230, 235, 245, 255});
    const SodiumTextStyle style = {14.0f, 180.0f, 4.0f, SODIUM_TEXT_CENTER};
    SodiumDrawTextStyle("centered wrapped text for the layout test", 380.0f, 24.0f, style,
                        (SodiumColor){200, 210, 230, 255});
    if (font.id != 0) {
        SodiumDrawTextFont(font, "Olá, ação, coração", 24.0f, 60.0f,
                           (SodiumColor){240, 220, 160, 255});
        SodiumDrawTextFontStyle(font, "right aligned ttf text", 380.0f, 100.0f,
                                (SodiumTextStyle){14.0f, 220.0f, 4.0f, SODIUM_TEXT_RIGHT},
                                (SodiumColor){180, 220, 190, 255});
    }
    if (codepointFont.id != 0) {
        SodiumDrawTextFont(codepointFont, "áçãA", 24.0f, 100.0f,
                           (SodiumColor){220, 180, 240, 255});
    }
    char fpsText[32];
    snprintf(fpsText, sizeof fpsText, "%d FPS", SodiumGetFPS());
    SodiumDrawText(fpsText, 700.0f, 24.0f, 20.0f, (SodiumColor){0, 228, 48, 255});
    const int codepoints[] = {'A', 0x00E1, 0x20AC};
    SodiumDrawTextCodepoints((SodiumFont){0}, codepoints, 3, (SodiumVec2){24.0f, 140.0f},
                             16.0f, (SodiumColor){220, 230, 245, 255});
    if (font.id != 0) {
        SodiumDrawTextCodepoints(font, codepoints, 3, (SodiumVec2){24.0f, 170.0f}, 20.0f,
                                 (SodiumColor){220, 230, 245, 255});
    }
    if (codepointFont.id != 0) {
        SodiumDrawTextCodepoint(codepointFont, 0x00E1, (SodiumVec2){24.0f, 200.0f}, 18.0f,
                                (SodiumColor){220, 230, 245, 255});
    }
}

static int image_pixel_is(const SodiumImage* image, int x, int y,
                          const unsigned char expected[4]) {
    if (image == NULL || image->pixels == NULL || x < 0 || y < 0 || x >= image->width ||
        y >= image->height) {
        return 0;
    }
    const unsigned char* pixel =
        image->pixels + ((size_t)y * (size_t)image->width + (size_t)x) * 4;
    return pixel[0] == expected[0] && pixel[1] == expected[1] && pixel[2] == expected[2] &&
           pixel[3] == expected[3];
}

static void test_image_edits(void) {
    static const unsigned char source[16] = {255, 0,   0,   255, 0,   255, 0,   255,
                                             0,   0,   255, 255, 255, 255, 255, 255};
    static const unsigned char red[4] = {255, 0, 0, 255};
    static const unsigned char green[4] = {0, 255, 0, 255};
    static const unsigned char blue[4] = {0, 0, 255, 255};
    static const unsigned char white[4] = {255, 255, 255, 255};
    const char* path = "sodium_test_image.png";
    CHECK(SodiumSaveImage(path, 2, 2, SODIUM_PIXEL_RGBA8, source));

    SodiumImage image = SodiumLoadImage("sodium_missing_image.png");
    CHECK(image.pixels == NULL && image.width == 0 && image.height == 0);
    image = SodiumLoadImage(NULL);
    CHECK(image.pixels == NULL);

    image = SodiumLoadImage(path);
    CHECK(image.pixels != NULL);
    CHECK(image.width == 2 && image.height == 2);
    if (image.pixels == NULL) {
        remove(path);
        return;
    }
    CHECK(image_pixel_is(&image, 0, 0, red));
    CHECK(image_pixel_is(&image, 1, 0, green));
    CHECK(image_pixel_is(&image, 0, 1, blue));
    CHECK(image_pixel_is(&image, 1, 1, white));
    CHECK(!image_pixel_is(&image, 2, 0, red));

    CHECK(!SodiumCropImage(&image, -1, 0, 1, 1));
    CHECK(!SodiumCropImage(&image, 1, 1, 2, 1));
    CHECK(!SodiumCropImage(&image, 0, 0, 0, 1));
    CHECK(SodiumCropImage(&image, 1, 0, 1, 1));
    CHECK(image.width == 1 && image.height == 1);
    CHECK(image_pixel_is(&image, 0, 0, green));
    SodiumUnloadImage(&image);
    CHECK(image.pixels == NULL && image.width == 0 && image.height == 0);

    image = SodiumLoadImage(path);
    CHECK(SodiumFlipImage(&image, 1, 0));
    CHECK(image_pixel_is(&image, 0, 0, green));
    CHECK(SodiumFlipImage(&image, 1, 0));
    CHECK(image_pixel_is(&image, 0, 0, red));
    CHECK(SodiumFlipImage(&image, 0, 1));
    CHECK(image_pixel_is(&image, 0, 0, blue));
    CHECK(SodiumFlipImage(&image, 0, 0));
    CHECK(image_pixel_is(&image, 0, 0, blue));
    SodiumUnloadImage(&image);

    image = SodiumLoadImage(path);
    CHECK(SodiumRotateImage(&image, 90));
    CHECK(image.width == 2 && image.height == 2);
    CHECK(image_pixel_is(&image, 1, 0, red));
    CHECK(image_pixel_is(&image, 1, 1, green));
    CHECK(image_pixel_is(&image, 0, 0, blue));
    CHECK(image_pixel_is(&image, 0, 1, white));
    CHECK(SodiumRotateImage(&image, 270));
    CHECK(image_pixel_is(&image, 0, 0, red));
    CHECK(image_pixel_is(&image, 1, 0, green));
    CHECK(SodiumRotateImage(&image, 180));
    CHECK(image_pixel_is(&image, 0, 0, white));
    CHECK(image_pixel_is(&image, 1, 1, red));
    CHECK(!SodiumRotateImage(&image, 45));
    SodiumUnloadImage(&image);

    image = SodiumLoadImage(path);
    CHECK(SodiumResizeImage(&image, 4, 4));
    CHECK(image.width == 4 && image.height == 4);
    CHECK(image_pixel_is(&image, 0, 0, red));
    CHECK(image_pixel_is(&image, 3, 0, green));
    CHECK(image_pixel_is(&image, 0, 3, blue));
    CHECK(image_pixel_is(&image, 3, 3, white));
    CHECK(SodiumResizeImage(&image, 2, 2));
    CHECK(image.width == 2 && image.height == 2);
    CHECK(!SodiumResizeImage(&image, 0, 2));
    SodiumUnloadImage(&image);

    image = SodiumLoadImage(path);
    CHECK(SodiumTintImage(&image, (SodiumColor){128, 255, 255, 255}));
    const unsigned char* tinted =
        image.pixels + ((size_t)0 * (size_t)image.width + 0) * 4;
    CHECK(tinted[0] >= 127 && tinted[0] <= 129);
    CHECK(tinted[1] == 0 && tinted[2] == 0 && tinted[3] == 255);
    const SodiumTexture tintedTexture = SodiumLoadTextureFromImage(image);
    CHECK(tintedTexture.id != 0);
    SodiumUnloadTexture(tintedTexture);
    SodiumUnloadImage(&image);

    image = SodiumLoadImage(path);
    SodiumUnloadImage(&image);
    CHECK(!SodiumResizeImage(&image, 2, 2));
    CHECK(!SodiumCropImage(&image, 0, 0, 1, 1));
    CHECK(!SodiumFlipImage(&image, 1, 0));
    CHECK(!SodiumRotateImage(&image, 90));
    CHECK(!SodiumTintImage(&image, (SodiumColor){255, 255, 255, 255}));
    CHECK(SodiumLoadTextureFromImage(image).id == 0);
    SodiumUnloadImage(NULL);

    FILE* bad = fopen("sodium_test_bad.png", "wb");
    CHECK(bad != NULL);
    if (bad != NULL) {
        fputs("not an image", bad);
        fclose(bad);
        SodiumImage broken = SodiumLoadImage("sodium_test_bad.png");
        CHECK(broken.pixels == NULL && broken.width == 0 && broken.height == 0);
        remove("sodium_test_bad.png");
    }

    {
        SodiumImage canvas;
        canvas.width = 4;
        canvas.height = 4;
        canvas.pixels = calloc(4u * 4u, 4u);
        CHECK(canvas.pixels != NULL);
        if (canvas.pixels != NULL) {
            const unsigned char pixelColor[4] = {10, 20, 30, 255};
            const unsigned char lineColor[4] = {200, 0, 0, 255};
            const unsigned char rectColor[4] = {0, 200, 0, 255};
            const unsigned char clearColor[4] = {9, 8, 7, 255};
            const unsigned char replaceColor[4] = {0, 255, 255, 255};
            SodiumImageDrawPixel(&canvas, 1, 1, (SodiumColor){10, 20, 30, 255});
            CHECK(image_pixel_is(&canvas, 1, 1, pixelColor));
            SodiumImageDrawPixel(&canvas, -1, 0, (SodiumColor){255, 255, 255, 255});
            SodiumImageDrawPixel(&canvas, 4, 0, (SodiumColor){255, 255, 255, 255});
            SodiumImageDrawLine(&canvas, 0, 0, 3, 0, (SodiumColor){200, 0, 0, 255});
            CHECK(image_pixel_is(&canvas, 0, 0, lineColor));
            CHECK(image_pixel_is(&canvas, 3, 0, lineColor));
            SodiumImageDrawRectangle(&canvas, 0, 2, 4, 2, (SodiumColor){0, 200, 0, 255});
            CHECK(image_pixel_is(&canvas, 3, 3, rectColor));
            SodiumImageDrawRectangle(&canvas, 5, 5, 2, 2, (SodiumColor){255, 255, 255, 255});
            SodiumImageDrawCircle(&canvas, 1, 1, 1, (SodiumColor){1, 2, 3, 255});
            CHECK(image_pixel_is(&canvas, 1, 1, (const unsigned char[]){1, 2, 3, 255}));
            SodiumImageDrawCircle(&canvas, 1, 1, -1, (SodiumColor){255, 255, 255, 255});
            SodiumImageDrawCircle(&canvas, 100, 100, 2, (SodiumColor){255, 255, 255, 255});

            SodiumImageDrawPixel(&canvas, 0, 0, (SodiumColor){1, 2, 3, 0});
            CHECK(SodiumImageAlphaClear(&canvas, (SodiumColor){9, 8, 7, 255}, 0.0f));
            CHECK(image_pixel_is(&canvas, 0, 0, clearColor));
            SodiumImageDrawPixel(&canvas, 1, 0, (SodiumColor){200, 100, 50, 128});
            CHECK(SodiumImageAlphaPremultiply(&canvas));
            CHECK(image_pixel_is(&canvas, 1, 0,
                                 (const unsigned char[]){100, 50, 25, 128}));
            SodiumImageDrawPixel(&canvas, 2, 0, (SodiumColor){40, 50, 60, 255});
            CHECK(SodiumImageColorReplace(&canvas, (SodiumColor){40, 50, 60, 255},
                                          (SodiumColor){0, 255, 255, 255}));
            CHECK(image_pixel_is(&canvas, 2, 0, replaceColor));
            CHECK(!SodiumImageColorReplace(NULL, (SodiumColor){0}, (SodiumColor){0}));

            SodiumImage mask;
            mask.width = 4;
            mask.height = 4;
            mask.pixels = calloc(4u * 4u, 4u);
            CHECK(mask.pixels != NULL);
            if (mask.pixels != NULL) {
                SodiumImageDrawRectangle(&mask, 0, 0, 4, 4,
                                         (SodiumColor){255, 255, 255, 255});
                SodiumImageDrawPixel(&mask, 3, 3, (SodiumColor){0, 0, 0, 255});
                CHECK(SodiumImageAlphaMask(&canvas, mask));
                CHECK(canvas.pixels[(3u * 4u + 3u) * 4u + 3u] == 0);
                CHECK(!SodiumImageAlphaMask(&canvas, (SodiumImage){NULL, 0, 0}));
                SodiumUnloadImage(&mask);
            }

            SodiumImage sub = SodiumImageFromImage(canvas, (SodiumRectangle){1.0f, 1.0f, 2.0f, 2.0f});
            CHECK(sub.pixels != NULL);
            CHECK(sub.width == 2 && sub.height == 2);
            if (sub.pixels != NULL) {
                CHECK(sub.pixels[0] == canvas.pixels[(1u * 4u + 1u) * 4u]);
                SodiumUnloadImage(&sub);
            }
            CHECK(SodiumImageFromImage(canvas, (SodiumRectangle){0.0f, 0.0f, 0.0f, 1.0f})
                      .pixels == NULL);
            CHECK(SodiumImageFromImage(canvas, (SodiumRectangle){10.0f, 10.0f, 2.0f, 2.0f})
                      .pixels == NULL);
            CHECK(SodiumImageResizeNearest(&canvas, 8, 8));
            CHECK(canvas.width == 8 && canvas.height == 8);
            CHECK(image_pixel_is(&canvas, 0, 0, clearColor));
            CHECK(!SodiumImageResizeNearest(&canvas, 0, 8));

            SodiumImage mips = SodiumImageMipmaps(canvas);
            CHECK(mips.pixels != NULL);
            if (mips.pixels != NULL) {
                CHECK(mips.width == 8);
                CHECK(mips.height == 8 + 4 + 2 + 1);
                SodiumUnloadImage(&mips);
            }
            CHECK(SodiumImageMipmaps((SodiumImage){NULL, 0, 0}).pixels == NULL);

            CHECK(SodiumImageResizeCanvas(&canvas, 6, 5, 1, 1, (SodiumColor){5, 6, 7, 8}));
            CHECK(canvas.width == 6 && canvas.height == 5);
            CHECK(image_pixel_is(&canvas, 0, 0, (const unsigned char[]){5, 6, 7, 8}));
            CHECK(!SodiumImageResizeCanvas(&canvas, 0, 5, 0, 0, (SodiumColor){0}));
        }
        SodiumUnloadImage(&canvas);
    }

    image = SodiumLoadImage(path);
    CHECK(SodiumResizeImage(&image, 4, 4));
    const SodiumTexture updateTexture = SodiumLoadTextureFromImage(image);
    CHECK(updateTexture.id != 0);
    const unsigned char patch[4] = {200, 100, 50, 255};
    CHECK(SodiumUpdateTexture(updateTexture, patch, 1, 1, 1, 1));
    CHECK(!SodiumUpdateTexture(updateTexture, patch, 4, 0, 1, 1));
    CHECK(!SodiumUpdateTexture(updateTexture, patch, 0, 0, 5, 1));
    CHECK(!SodiumUpdateTexture(updateTexture, NULL, 0, 0, 1, 1));
    SodiumImage updated = SodiumLoadImageFromTexture(updateTexture);
    CHECK(updated.pixels != NULL);
    if (updated.pixels != NULL) {
        const unsigned char* updatedPixel =
            updated.pixels + ((size_t)1 * (size_t)updated.width + 1) * 4u;
        CHECK(updatedPixel[0] >= 190 && updatedPixel[1] >= 90 && updatedPixel[2] >= 40);
        SodiumUnloadImage(&updated);
    }
    CHECK(SodiumGenTextureMipmaps(updateTexture));
    CHECK(SodiumGenTextureMipmaps(updateTexture));
    const unsigned char mipPatch[4] = {10, 20, 30, 255};
    CHECK(SodiumUpdateTexture(updateTexture, mipPatch, 0, 0, 1, 1));
    SodiumImage mipUpdated = SodiumLoadImageFromTexture(updateTexture);
    CHECK(mipUpdated.pixels != NULL);
    if (mipUpdated.pixels != NULL) {
        CHECK(mipUpdated.pixels[0] >= 5 && mipUpdated.pixels[1] >= 15 &&
              mipUpdated.pixels[2] >= 25);
        SodiumUnloadImage(&mipUpdated);
    }
    SodiumUnloadTexture(updateTexture);
    CHECK(!SodiumGenTextureMipmaps((SodiumTexture){0}));
    CHECK(!SodiumGenTextureMipmaps((SodiumTexture){9999}));
    SodiumUnloadImage(&image);

    const SodiumRenderTarget mipTarget = SodiumLoadRenderTarget(4, 4);
    CHECK(mipTarget.id != 0);
    CHECK(!SodiumGenTextureMipmaps(SodiumRenderTargetTexture(mipTarget)));
    CHECK(!SodiumUpdateTexture(SodiumRenderTargetTexture(mipTarget), patch, 0, 0, 1, 1));
    SodiumUnloadRenderTarget(mipTarget);

    for (int index = 0; index < 16; index++) {
        image = SodiumLoadImage(path);
        CHECK(SodiumResizeImage(&image, 3 + index % 5, 4 + index % 3));
        CHECK(SodiumRotateImage(&image, (index % 3 + 1) * 90));
        const SodiumTexture stressTexture = SodiumLoadTextureFromImage(image);
        CHECK(stressTexture.id != 0);
        SodiumUnloadTexture(stressTexture);
        SodiumUnloadImage(&image);
    }
    remove(path);
}

int main(int argc, char** argv) {
    test_capture_stderr("sodium_test_stderr.log");
    CHECK(!SodiumInitWindow(0, 100, "bad size"));
    CHECK(!SodiumInitWindow(100, 100, NULL));
    CHECK(SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium test"));
    if (SodiumGetScreenWidth() != WINDOW_WIDTH) {
        return test_finish("graphics");
    }
    CHECK(SodiumGetScreenHeight() == WINDOW_HEIGHT);
    CHECK(SodiumGetLastError() != NULL);
    CHECK(SodiumGetFrameTime() >= 0.0);
    CHECK(SodiumIsDepthTest3D());
    CHECK(SodiumIsDepthWrite3D());
    CHECK(SodiumGetCullMode3D() == SODIUM_CULL_NONE);
    SodiumSetDepthTest3D(0);
    SodiumSetDepthWrite3D(0);
    SodiumSetCullMode3D(SODIUM_CULL_BACK);
    CHECK(!SodiumIsDepthTest3D());
    CHECK(!SodiumIsDepthWrite3D());
    CHECK(SodiumGetCullMode3D() == SODIUM_CULL_BACK);
    SodiumResetRenderState3D();
    CHECK(SodiumIsDepthTest3D());
    CHECK(SodiumIsDepthWrite3D());
    CHECK(SodiumGetCullMode3D() == SODIUM_CULL_NONE);
    CHECK(SodiumGetBlendMode3D() == SODIUM_BLEND_ALPHA);
    SodiumSetBlendMode3D(SODIUM_BLEND_ADDITIVE);
    CHECK(SodiumGetBlendMode3D() == SODIUM_BLEND_ADDITIVE);
    SodiumSetBlendMode3D((SodiumBlendMode)99);
    CHECK(SodiumGetBlendMode3D() == SODIUM_BLEND_ADDITIVE);
    SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);
    SodiumSetCullMode3D((SodiumCullMode3D)99);
    CHECK(SodiumGetCullMode3D() == SODIUM_CULL_NONE);
    test_compute();
    test_window_controls();
    test_action_map();
    test_pointer_and_touch_events();
    test_text_editing();
    test_text_editing_ime();

    const SodiumCamera plain = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f},
                                {0.0f, 0.0f},
                                0.0f,
                                1.0f};
    const SodiumCamera rotated = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f},
                                  {120.0f, -40.0f},
                                  35.0f,
                                  1.7f};
    CHECK(camera_round_trip(plain));
    CHECK(camera_round_trip(rotated));

    const SodiumVec2 empty = SodiumMeasureText("", 16.0f);
    CHECK_NEAR(empty.x, 0.0, 0.01);
    CHECK_NEAR(empty.y, 0.0, 0.01);
    const SodiumVec2 single = SodiumMeasureText("A", 16.0f);
    CHECK(single.x > 0.0f);
    CHECK(single.y > 0.0f);
    const SodiumTextStyle wrapped = {16.0f, 200.0f, 5.0f, SODIUM_TEXT_LEFT};
    const SodiumVec2 wrappedSize =
        SodiumMeasureTextStyle("a sentence that has to wrap several times", wrapped);
    CHECK(isfinite(wrappedSize.x));
    CHECK(isfinite(wrappedSize.y));
    CHECK(wrappedSize.y > single.y);
    CHECK(wrappedSize.x <= 200.0f + 0.5f);

    const char* wrapSource = "the quick brown fox jumps over the lazy dog";
    const int wrapNeeded = SodiumWrapText(wrapSource, 16.0f, 100.0f, NULL, 0);
    CHECK(wrapNeeded > 1);
    char wrapBuffer[256];
    CHECK(wrapNeeded <= (int)sizeof wrapBuffer);
    CHECK(SodiumWrapText(wrapSource, 16.0f, 100.0f, wrapBuffer, (int)sizeof wrapBuffer) ==
          wrapNeeded);
    CHECK(strchr(wrapBuffer, '\n') != NULL);
    CHECK(wrapNeeded == (int)strlen(wrapBuffer) + 1);
    for (char* line = wrapBuffer; *line != '\0';) {
        char* end = strchr(line, '\n');
        if (end != NULL) {
            *end = '\0';
        }
        CHECK(SodiumMeasureText(line, 16.0f).x <= 100.0f + 0.5f);
        if (end == NULL) {
            break;
        }
        *end = '\n';
        line = end + 1;
    }
    CHECK(SodiumWrapText("", 16.0f, 100.0f, wrapBuffer, (int)sizeof wrapBuffer) == 1);
    CHECK(wrapBuffer[0] == '\0');
    CHECK(SodiumWrapText(NULL, 16.0f, 100.0f, wrapBuffer, (int)sizeof wrapBuffer) == 0);
    CHECK(SodiumWrapText(wrapSource, 0.0f, 100.0f, wrapBuffer, (int)sizeof wrapBuffer) == 0);
    CHECK(SodiumWrapText(wrapSource, 16.0f, NAN, wrapBuffer, (int)sizeof wrapBuffer) == 0);
    CHECK(SodiumWrapText("a\nb", 16.0f, 0.0f, wrapBuffer, (int)sizeof wrapBuffer) == 4);
    CHECK(strcmp(wrapBuffer, "a\nb") == 0);
    CHECK(SodiumWrapText("a\n", 16.0f, 0.0f, wrapBuffer, (int)sizeof wrapBuffer) == 3);
    CHECK(strcmp(wrapBuffer, "a\n") == 0);
    char smallWrap[4];
    CHECK(SodiumWrapText(wrapSource, 16.0f, 100.0f, smallWrap, (int)sizeof smallWrap) ==
          wrapNeeded);
    CHECK(smallWrap[3] == '\0');

    const char* fontPath = find_font(argc, argv);
    SodiumFont font;
    font.id = 0;
    SodiumFont codepointFont;
    codepointFont.id = 0;
    SodiumTexture fontTextureBefore;
    fontTextureBefore.id = 0;
    if (fontPath != NULL) {
        font = SodiumLoadFont(fontPath, 24);
        CHECK(font.id != 0);
        if (font.id != 0) {
            fontTextureBefore = SodiumFontTexture(font);
            CHECK(fontTextureBefore.id != 0);
            CHECK(SodiumSetTextureFilter(fontTextureBefore, SODIUM_TEXTURE_FILTER_POINT));
            CHECK(SodiumGetTextureFilter(fontTextureBefore) == SODIUM_TEXTURE_FILTER_POINT);
            const SodiumVec2 accent = SodiumMeasureTextFont(font, "Olá, ação, coração");
            CHECK(accent.x > 0.0f);
            CHECK(accent.y > 0.0f);
            const SodiumVec2 styleSize = SodiumMeasureTextFontStyle(font, "wrapped font text",
                                                                    wrapped);
            CHECK(styleSize.y > 0.0f);
            char fontWrap[256];
            const int fontWrapNeeded =
                SodiumWrapTextFont(font, wrapSource, 200.0f, NULL, 0);
            CHECK(fontWrapNeeded > 1);
            CHECK(fontWrapNeeded <= (int)sizeof fontWrap);
            CHECK(SodiumWrapTextFont(font, wrapSource, 200.0f, fontWrap,
                                     (int)sizeof fontWrap) == fontWrapNeeded);
            CHECK(strchr(fontWrap, '\n') != NULL);
            CHECK(fontWrapNeeded == (int)strlen(fontWrap) + 1);
            for (char* line = fontWrap; *line != '\0';) {
                char* end = strchr(line, '\n');
                if (end != NULL) {
                    *end = '\0';
                }
                CHECK(SodiumMeasureTextFont(font, line).x <= 200.0f + 0.5f);
                if (end == NULL) {
                    break;
                }
                *end = '\n';
                line = end + 1;
            }
            SodiumFont invalidFont;
            invalidFont.id = 0;
            CHECK(SodiumWrapTextFont(invalidFont, wrapSource, 200.0f, fontWrap,
                                     (int)sizeof fontWrap) == 0);
        }
        static const int codepoints[] = {0x00E1, 0x00E7, 0x00E3, 'A'};
        codepointFont = SodiumLoadFontCodepoints(fontPath, 20, codepoints, 4);
        CHECK(codepointFont.id != 0);

        CHECK(SodiumGetGlyphIndex(font, 'A') >= 0);
        CHECK(SodiumGetGlyphIndex(font, '?') >= 0);
        CHECK(SodiumGetGlyphIndex(font, 0x10FFFF) == -1);
        CHECK(SodiumGetGlyphIndex(font, -1) == -1);
        SodiumFont invalidGlyphFont;
        invalidGlyphFont.id = 0;
        CHECK(SodiumGetGlyphIndex(invalidGlyphFont, 'A') == -1);

        const float defaultLineHeight = SodiumMeasureText("A\nB", 16.0f).y;
        const float fontLineHeight = SodiumMeasureTextFont(font, "A\nB").y;
        SodiumSetTextLineSpacing(5);
        CHECK_NEAR(SodiumMeasureText("A\nB", 16.0f).y, defaultLineHeight + 10.0f, 0.01);
        CHECK_NEAR(SodiumMeasureTextFont(font, "A\nB").y, fontLineHeight + 10.0f, 0.01);
        SodiumSetTextLineSpacing(0);
        CHECK_NEAR(SodiumMeasureText("A\nB", 16.0f).y, defaultLineHeight, 0.01);

        const int fontBytes = SodiumGetFileLength(fontPath);
        char* fontData = fontBytes > 0 ? SodiumLoadFileText(fontPath) : NULL;
        CHECK(fontData != NULL);
        if (fontData != NULL) {
            SodiumFont memoryFont =
                SodiumLoadFontFromMemory((const unsigned char*)fontData, fontBytes, 20);
            CHECK(memoryFont.id != 0);
            SodiumFree(fontData);
            if (memoryFont.id != 0) {
                CHECK(SodiumGetGlyphIndex(memoryFont, 'A') >= 0);
                CHECK(SodiumMeasureTextFont(memoryFont, "A").x > 0.0f);
                SodiumUnloadFont(memoryFont);
            }
        }
        CHECK(SodiumLoadFontFromMemory(NULL, 10, 20).id == 0);
        CHECK(SodiumLoadFontFromMemory((const unsigned char*)"x", 1, 20).id == 0);
    } else {
        printf("graphics: no ttf font found, skipped font checks\n");
    }

    test_atlas_and_assets(fontPath);
    test_atlas_parser_edges();

    unsigned char checker[16 * 16 * 4];
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            const int cell = (x / 4 + y / 4) % 2;
            const int offset = (y * 16 + x) * 4;
            checker[offset + 0] = cell ? 255 : 40;
            checker[offset + 1] = cell ? 255 : 90;
            checker[offset + 2] = cell ? 255 : 200;
            checker[offset + 3] = 255;
        }
    }
    const SodiumTexture texture = SodiumLoadTextureFromMemory(checker, 16, 16);
    CHECK(texture.id != 0);
    SodiumImage readBack = SodiumLoadImageFromTexture(texture);
    CHECK(readBack.pixels != NULL);
    CHECK(readBack.width == 16);
    CHECK(readBack.height == 16);
    CHECK(memcmp(readBack.pixels, checker, sizeof checker) == 0);
    SodiumUnloadImage(&readBack);
    CHECK(SodiumGetTextureFilter(texture) == SODIUM_TEXTURE_FILTER_LINEAR);
    CHECK(SodiumGetTextureWrap(texture) == SODIUM_TEXTURE_WRAP_CLAMP);
    CHECK(SodiumSetTextureFilter(texture, SODIUM_TEXTURE_FILTER_POINT));
    CHECK(SodiumSetTextureWrap(texture, SODIUM_TEXTURE_WRAP_REPEAT));
    CHECK(SodiumGetTextureFilter(texture) == SODIUM_TEXTURE_FILTER_POINT);
    CHECK(SodiumGetTextureWrap(texture) == SODIUM_TEXTURE_WRAP_REPEAT);
    CHECK(!SodiumSetTextureFilter(texture, (SodiumTextureFilter)99));
    CHECK(!SodiumSetTextureWrap(texture, (SodiumTextureWrap)99));
    CHECK(SodiumGetTextureFilter(texture) == SODIUM_TEXTURE_FILTER_POINT);
    CHECK(SodiumGetTextureWrap(texture) == SODIUM_TEXTURE_WRAP_REPEAT);
    CHECK(!SodiumSetTextureFilter((SodiumTexture){999}, SODIUM_TEXTURE_FILTER_POINT));
    CHECK(!SodiumSetTextureWrap((SodiumTexture){999}, SODIUM_TEXTURE_WRAP_REPEAT));
    CHECK(SodiumGetTextureFilter((SodiumTexture){999}) == SODIUM_TEXTURE_FILTER_LINEAR);
    CHECK(SodiumGetTextureWrap((SodiumTexture){999}) == SODIUM_TEXTURE_WRAP_CLAMP);

    unsigned char sheetPixels[64 * 32 * 4];
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
            const int cellX = x / 16;
            const int cellY = y / 16;
            const int offset = (y * 64 + x) * 4;
            sheetPixels[offset + 0] = (unsigned char)(60 + cellX * 45);
            sheetPixels[offset + 1] = (unsigned char)(80 + cellY * 70);
            sheetPixels[offset + 2] = (unsigned char)(200 - cellX * 30);
            sheetPixels[offset + 3] = 255;
        }
    }
    const SodiumTexture spriteSheet = SodiumLoadTextureFromMemory(sheetPixels, 64, 32);
    CHECK(spriteSheet.id != 0);

    SodiumModel model;
    model.id = 0;
    const char* modelPath = find_asset("model.obj");
    if (modelPath != NULL) {
        model = SodiumLoadModel(modelPath);
        CHECK(model.id != 0);
        CHECK(SodiumGetModelMeshCount(model) == 2);
        SodiumSetModelMeshTint(model, 0, (SodiumColor){255, 255, 255, 255});
        SodiumSetModelMeshTint(model, 1, (SodiumColor){180, 220, 255, 255});
        for (int cycle = 0; cycle < 8; cycle++) {
            const SodiumModel churn = SodiumLoadModel(modelPath);
            CHECK(churn.id != 0);
            SodiumUnloadModel(churn);
        }
    }
    CHECK(SodiumLoadModel(NULL).id == 0);
    CHECK(SodiumLoadModel("sodium_missing_model.obj").id == 0);

    SodiumModel proceduralModel;
    proceduralModel.id = 0;
    SodiumMesh proceduralMesh = SodiumGenMeshSphere(0.8f, 10, 14);
    CHECK(proceduralMesh.vertexCount > 0);
    CHECK(SodiumGenMeshTangents(&proceduralMesh));
    const SodiumMesh hugeSphere = SodiumGenMeshSphere(1.0f, INT_MAX, INT_MAX);
    CHECK(hugeSphere.vertexCount == 0);
    CHECK(hugeSphere.positions == NULL);
    const SodiumMesh hugeTorus = SodiumGenMeshTorus(1.0f, 0.2f, INT_MAX, INT_MAX);
    CHECK(hugeTorus.vertexCount == 0);
    const SodiumMesh hugePlane = SodiumGenMeshPlane(1.0f, 1.0f, INT_MAX, INT_MAX);
    CHECK(hugePlane.vertexCount == 0);
    proceduralModel = SodiumLoadModelFromMesh(proceduralMesh);
    CHECK(proceduralModel.id != 0);
    CHECK(SodiumGetModelMeshCount(proceduralModel) == 1);
    SodiumUnloadMesh(&proceduralMesh);
    SodiumMesh replacement = SodiumGenMeshCube(1.5f, 1.5f, 1.5f);
    const SodiumBoundingBox proceduralBox = SodiumGetMeshBoundingBox(replacement);
    CHECK(SodiumUploadMesh(proceduralModel, replacement));
    SodiumUnloadMesh(&replacement);
    CHECK(!SodiumUploadMesh((SodiumModel){999}, (SodiumMesh){0}));
    CHECK(SodiumLoadModelFromMesh((SodiumMesh){0}).id == 0);
    CHECK(SodiumIsModelReady(proceduralModel));
    CHECK(!SodiumIsModelReady((SodiumModel){999}));
    CHECK(SodiumGetModelMaterialCount(proceduralModel) == 0);
    SodiumMaterial customMaterial = SodiumLoadMaterialDefault();
    CHECK(customMaterial.diffuse.r == 255 && customMaterial.diffuse.a == 255);
    CHECK_NEAR(customMaterial.shininess, 16.0, 0.001);
    CHECK_NEAR(customMaterial.normalScale, 1.0, 0.001);
    customMaterial.diffuse = (SodiumColor){255, 40, 60, 255};
    const int materialIndex = SodiumAddModelMaterial(proceduralModel, customMaterial);
    CHECK(materialIndex == 0);
    CHECK(SodiumGetModelMaterialCount(proceduralModel) == 1);
    CHECK(SodiumSetModelMeshMaterial(proceduralModel, 0, materialIndex));
    CHECK(!SodiumSetModelMeshMaterial(proceduralModel, 0, 99));
    CHECK(!SodiumSetModelMeshMaterial(proceduralModel, 99, materialIndex));
    SodiumMaterial fetchedMaterial = SodiumGetModelMaterial(proceduralModel, materialIndex);
    CHECK(fetchedMaterial.diffuse.g == 40);
    customMaterial.diffuse = (SodiumColor){10, 20, 30, 40};
    CHECK(SodiumSetModelMaterial(proceduralModel, materialIndex, customMaterial));
    CHECK(SodiumGetModelMaterial(proceduralModel, materialIndex).diffuse.b == 30);
    CHECK(SodiumGetModelMaterial(proceduralModel, 99).diffuse.r == 255);
    CHECK(SodiumAddModelMaterial((SodiumModel){999}, customMaterial) == -1);
    CHECK(!SodiumSetModelMaterial((SodiumModel){999}, 0, customMaterial));
    SodiumMaterial userTextured = SodiumLoadMaterialDefault();
    userTextured.texture = spriteSheet;
    const int userTexturedIndex = SodiumAddModelMaterial(proceduralModel, userTextured);
    CHECK(userTexturedIndex >= 0);
    CHECK(SodiumSetModelMeshMaterial(proceduralModel, 0, userTexturedIndex));
    SodiumMesh indexMesh = SodiumGenMeshCube(1.5f, 1.5f, 1.5f);
    CHECK(SodiumUploadMeshIndex(proceduralModel, 0, indexMesh));
    CHECK(!SodiumUploadMeshIndex(proceduralModel, 1, indexMesh));
    CHECK(!SodiumUploadMeshIndex((SodiumModel){999}, 0, indexMesh));
    SodiumUnloadMesh(&indexMesh);
    const SodiumBoundingBox proceduralModelBox = SodiumGetModelBoundingBox(proceduralModel);
    CHECK_NEAR(proceduralModelBox.min.x, -0.75, 0.001);
    CHECK_NEAR(proceduralModelBox.max.y, 0.75, 0.001);
    float modelHitDistance = 0.0f;
    CHECK(SodiumRay3DModelHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}},
                              proceduralModel, &modelHitDistance));
    CHECK_NEAR(modelHitDistance, 4.25, 0.01);
    CHECK(!SodiumRay3DModelHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}},
                               (SodiumModel){999}, &modelHitDistance));
    CHECK(SodiumGetModelMeshCount((SodiumModel){999}) == 0);
    SodiumSetModelMeshTint((SodiumModel){999}, 0, (SodiumColor){255, 255, 255, 255});
    SodiumUnloadModel((SodiumModel){999});
    SodiumSetModelMeshTint(model, -1, (SodiumColor){255, 255, 255, 255});
    SodiumSetModelMeshTint(model, 99, (SodiumColor){255, 255, 255, 255});
    SodiumSetModelMeshSpecular(model, 0, (SodiumColor){255, 255, 255, 255}, 32.0f);
    SodiumSetModelMeshSpecular(model, -1, (SodiumColor){255, 255, 255, 255}, 32.0f);
    SodiumSetModelMeshSpecular(model, 99, (SodiumColor){255, 255, 255, 255}, 32.0f);
    SodiumSetModelMeshSpecular(model, 0, (SodiumColor){255, 255, 255, 255}, NAN);
    SodiumSetModelMeshSpecular(model, 0, (SodiumColor){255, 255, 255, 255}, 0.0f);

    SodiumModelAnimation modelAnimation;
    modelAnimation.id = 0;
    FILE* animationFile = fopen("sodium_test_model.anim", "wb");
    if (animationFile != NULL) {
        fputs("mesh 0\n"
              "key 0.0 0 0 0 0 1 0 0 1\n"
              "key 1.0 0 1 0 0 1 0 180 1\n",
              animationFile);
        fclose(animationFile);
        modelAnimation = SodiumLoadModelAnimation("sodium_test_model.anim", model);
        CHECK(modelAnimation.id != 0);
        CHECK_NEAR(SodiumGetModelAnimationLength(modelAnimation), 1.0, 0.001);
        remove("sodium_test_model.anim");
    }
    CHECK(SodiumLoadModelAnimation(NULL, model).id == 0);
    CHECK(SodiumLoadModelAnimation("sodium_missing.anim", model).id == 0);
    CHECK_NEAR(SodiumGetModelAnimationLength((SodiumModelAnimation){999}), 0.0, 0.001);
    SodiumUnloadModelAnimation((SodiumModelAnimation){999});
    FILE* badAnimation = fopen("sodium_test_bad.anim", "wb");
    if (badAnimation != NULL) {
        fputs("mesh 99\nkey 0.0 0 0 0 0 1 0 0 1\n", badAnimation);
        fclose(badAnimation);
        CHECK(SodiumLoadModelAnimation("sodium_test_bad.anim", model).id == 0);
        remove("sodium_test_bad.anim");
    }
    FILE* emptyAnimation = fopen("sodium_test_empty.anim", "wb");
    if (emptyAnimation != NULL) {
        fputs("mesh 0\n", emptyAnimation);
        fclose(emptyAnimation);
        CHECK(SodiumLoadModelAnimation("sodium_test_empty.anim", model).id == 0);
        remove("sodium_test_empty.anim");
    }

    SodiumModel gltfModel;
    gltfModel.id = 0;
    const char* gltfPath = find_asset("model.gltf");
    if (gltfPath != NULL) {
        gltfModel = SodiumLoadModel(gltfPath);
        CHECK(gltfModel.id != 0);
        CHECK(SodiumGetModelMeshCount(gltfModel) == 2);
        CHECK(SodiumGetModelSkinCount(gltfModel) == 0);
        CHECK(SodiumGetModelJointCount(gltfModel, 0) == 0);
        for (int cycle = 0; cycle < 4; cycle++) {
            const SodiumModel churn = SodiumLoadModel(gltfPath);
            CHECK(churn.id != 0);
            SodiumUnloadModel(churn);
        }
    }
    SodiumModel skinnedModel;
    skinnedModel.id = 0;
    const char* skinnedPath = find_asset("skinned.gltf");
    if (skinnedPath != NULL) {
        skinnedModel = SodiumLoadModel(skinnedPath);
        CHECK(skinnedModel.id != 0);
        CHECK(SodiumGetModelMeshCount(skinnedModel) == 1);
        CHECK(SodiumGetModelSkinCount(skinnedModel) == 1);
        CHECK(SodiumGetModelJointCount(skinnedModel, 0) == 2);
        CHECK(SodiumGetModelJointCount(skinnedModel, -1) == 0);
        CHECK(SodiumGetModelJointCount(skinnedModel, 1) == 0);
        CHECK(SodiumGetModelAnimationCount(skinnedModel) == 1);
        CHECK_NEAR(SodiumGetModelClipLength(skinnedModel, 0), 1.0, 0.001);
        CHECK(SodiumUpdateModelAnimation(skinnedModel, 0, 0.5f));
        CHECK_NEAR(SodiumGetModelClipLength(skinnedModel, -1), 0.0, 0.001);
        SodiumResetModelAnimation(skinnedModel);
        for (int cycle = 0; cycle < 4; cycle++) {
            const SodiumModel churn = SodiumLoadModel(skinnedPath);
            CHECK(churn.id != 0);
            SodiumUnloadModel(churn);
        }
    }
    SodiumModel cesiumModel;
    cesiumModel.id = 0;
    const char* cesiumPath = find_asset("cesiumman/CesiumMan.gltf");
    if (cesiumPath != NULL) {
        cesiumModel = SodiumLoadModel(cesiumPath);
        CHECK(cesiumModel.id != 0);
        CHECK(SodiumGetModelMeshCount(cesiumModel) == 1);
        CHECK(SodiumGetModelSkinCount(cesiumModel) == 1);
        CHECK(SodiumGetModelJointCount(cesiumModel, 0) == 19);
        CHECK(SodiumGetModelAnimationCount(cesiumModel) == 1);
        CHECK(SodiumGetModelClipLength(cesiumModel, 0) > 0.0f);
        CHECK(SodiumUpdateModelAnimation(cesiumModel, 0, 0.0f));
        CHECK(SodiumUpdateModelAnimation(cesiumModel, 0, 0.5f));
        CHECK(SodiumUpdateModelAnimation(cesiumModel, 0, 1.0e9f));
        CHECK(!SodiumUpdateModelAnimation(cesiumModel, 1, 0.0f));
        SodiumResetModelAnimation(cesiumModel);
    }
    CHECK(SodiumGetModelAnimationCount((SodiumModel){999}) == 0);
    CHECK_NEAR(SodiumGetModelClipLength((SodiumModel){999}, 0), 0.0, 0.001);
    CHECK(!SodiumUpdateModelAnimation((SodiumModel){999}, 0, 0.0f));
    SodiumResetModelAnimation((SodiumModel){999});
    CHECK(SodiumLoadModel("sodium_missing.glb").id == 0);
    FILE* badGltf = fopen("sodium_test_bad.gltf", "wb");
    if (badGltf != NULL) {
        fputs("{ not valid json", badGltf);
        fclose(badGltf);
        CHECK(SodiumLoadModel("sodium_test_bad.gltf").id == 0);
        remove("sodium_test_bad.gltf");
    }
    FILE* emptyGltf = fopen("sodium_test_empty.gltf", "wb");
    if (emptyGltf != NULL) {
        fclose(emptyGltf);
        CHECK(SodiumLoadModel("sodium_test_empty.gltf").id == 0);
        remove("sodium_test_empty.gltf");
    }
    FILE* skinGltf = fopen("sodium_test_skin.gltf", "wb");
    if (skinGltf != NULL) {
        fputs("{\"asset\":{\"version\":\"2.0\"},\"skins\":[{}]}\n", skinGltf);
        fclose(skinGltf);
        CHECK(SodiumLoadModel("sodium_test_skin.gltf").id == 0);
        remove("sodium_test_skin.gltf");
    }
    FILE* extensionGltf = fopen("sodium_test_extension.gltf", "wb");
    if (extensionGltf != NULL) {
        fputs("{\"asset\":{\"version\":\"2.0\"},\"extensionsRequired\":[\"KHR_test\"]}\n",
              extensionGltf);
        fclose(extensionGltf);
        CHECK(SodiumLoadModel("sodium_test_extension.gltf").id == 0);
        remove("sodium_test_extension.gltf");
    }
    SodiumModel morphModel;
    morphModel.id = 0;
    {
        static const float morphPositions[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                                0.0f, 1.0f, 0.0f};
        static const float morphNormals[9] = {0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                                              0.0f, 1.0f, 0.0f};
        static const float morphDeltas[9] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
                                             0.0f, 0.0f, 1.0f};
        static const float morphTimes[2] = {0.0f, 1.0f};
        static const float morphWeights[2] = {0.0f, 1.0f};
        FILE* morphBin = fopen("sodium_test_morph.bin", "wb");
        if (morphBin != NULL) {
            fwrite(morphPositions, sizeof morphPositions, 1, morphBin);
            fwrite(morphNormals, sizeof morphNormals, 1, morphBin);
            fwrite(morphDeltas, sizeof morphDeltas, 1, morphBin);
            fwrite(morphTimes, sizeof morphTimes, 1, morphBin);
            fwrite(morphWeights, sizeof morphWeights, 1, morphBin);
            fclose(morphBin);
        }
        FILE* morphGltf = fopen("sodium_test_morph.gltf", "wb");
        if (morphGltf != NULL) {
            fputs("{\"asset\":{\"version\":\"2.0\"},"
                  "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                  "\"meshes\":[{\"weights\":[0.0],\"primitives\":[{\"attributes\":"
                  "{\"POSITION\":0,\"NORMAL\":1},\"targets\":[{\"POSITION\":2}]}]}],"
                  "\"accessors\":["
                  "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
                  "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
                  "{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
                  "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\","
                  "\"min\":[0],\"max\":[1]},"
                  "{\"bufferView\":4,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\"}],"
                  "\"bufferViews\":["
                  "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},"
                  "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":36},"
                  "{\"buffer\":0,\"byteOffset\":72,\"byteLength\":36},"
                  "{\"buffer\":0,\"byteOffset\":108,\"byteLength\":8},"
                  "{\"buffer\":0,\"byteOffset\":116,\"byteLength\":8}],"
                  "\"buffers\":[{\"uri\":\"sodium_test_morph.bin\",\"byteLength\":124}],"
                  "\"animations\":[{\"samplers\":[{\"input\":3,\"output\":4}],"
                  "\"channels\":[{\"sampler\":0,"
                  "\"target\":{\"node\":0,\"path\":\"weights\"}}]}]}\n",
                  morphGltf);
            fclose(morphGltf);
            morphModel = SodiumLoadModel("sodium_test_morph.gltf");
            CHECK(morphModel.id != 0);
            CHECK(SodiumGetModelMeshCount(morphModel) == 1);
            CHECK(SodiumGetModelMorphTargetCount(morphModel, 0) == 1);
            CHECK_NEAR(SodiumGetModelMorphWeight(morphModel, 0, 0), 0.0, 0.001);
            CHECK(SodiumSetModelMorphWeight(morphModel, 0, 0, 0.5f));
            CHECK_NEAR(SodiumGetModelMorphWeight(morphModel, 0, 0), 0.5, 0.001);
            CHECK(!SodiumSetModelMorphWeight(morphModel, 0, 0, NAN));
            CHECK(!SodiumSetModelMorphWeight(morphModel, 1, 0, 0.5f));
            CHECK(!SodiumSetModelMorphWeight(morphModel, 0, 1, 0.5f));
            CHECK(SodiumGetModelMorphTargetCount(morphModel, 1) == 0);
            CHECK_NEAR(SodiumGetModelMorphWeight(morphModel, 0, 1), 0.0, 0.001);
            CHECK(SodiumGetModelAnimationCount(morphModel) == 1);
            CHECK_NEAR(SodiumGetModelClipLength(morphModel, 0), 1.0, 0.001);
            CHECK(SodiumUpdateModelAnimation(morphModel, 0, 0.5f));
            CHECK_NEAR(SodiumGetModelMorphWeight(morphModel, 0, 0), 0.5, 0.001);
            SodiumResetModelAnimation(morphModel);
            for (int cycle = 0; cycle < 4; cycle++) {
                const SodiumModel churn = SodiumLoadModel("sodium_test_morph.gltf");
                CHECK(churn.id != 0);
                SodiumUnloadModel(churn);
            }
            remove("sodium_test_morph.gltf");
        }
        remove("sodium_test_morph.bin");
    }
    {
        static const float cubicPositions[9] = {0.0f};
        static const float cubicTimes[2] = {0.0f, 1.0f};
        static const float cubicRotations[24] = {
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        };
        FILE* cubicBin = fopen("sodium_test_cubic.bin", "wb");
        if (cubicBin != NULL) {
            fwrite(cubicPositions, sizeof cubicPositions, 1, cubicBin);
            fwrite(cubicTimes, sizeof cubicTimes, 1, cubicBin);
            fwrite(cubicRotations, sizeof cubicRotations, 1, cubicBin);
            fclose(cubicBin);
        }
        FILE* cubicGltf = fopen("sodium_test_cubic.gltf", "wb");
        if (cubicGltf != NULL) {
            fputs("{\"asset\":{\"version\":\"2.0\"},"
                  "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                  "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
                  "\"accessors\":["
                  "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
                  "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\","
                  "\"min\":[0],\"max\":[1]},"
                  "{\"bufferView\":2,\"componentType\":5126,\"count\":6,\"type\":\"VEC4\"}],"
                  "\"bufferViews\":["
                  "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},"
                  "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":8},"
                  "{\"buffer\":0,\"byteOffset\":44,\"byteLength\":96}],"
                  "\"buffers\":[{\"uri\":\"sodium_test_cubic.bin\",\"byteLength\":140}],"
                  "\"animations\":[{\"samplers\":[{\"input\":1,\"output\":2,"
                  "\"interpolation\":\"CUBICSPLINE\"}],\"channels\":[{\"sampler\":0,"
                  "\"target\":{\"node\":0,\"path\":\"rotation\"}}]}]}\n",
                  cubicGltf);
            fclose(cubicGltf);
            const SodiumModel cubic = SodiumLoadModel("sodium_test_cubic.gltf");
            CHECK(cubic.id != 0);
            CHECK(SodiumGetModelAnimationCount(cubic) == 1);
            CHECK_NEAR(SodiumGetModelClipLength(cubic, 0), 1.0, 0.001);
            CHECK(SodiumUpdateModelAnimation(cubic, 0, 0.25f));
            CHECK(SodiumUpdateModelAnimation(cubic, 0, 0.5f));
            CHECK(SodiumUpdateModelAnimation(cubic, 0, 0.75f));
            SodiumResetModelAnimation(cubic);
            SodiumUnloadModel(cubic);
            remove("sodium_test_cubic.gltf");
        }
        remove("sodium_test_cubic.bin");
    }
    {
        static const float stepPositions[9] = {0.0f};
        static const float stepTimes[2] = {0.0f, 0.0f};
        static const float stepValues[8] = {0.0f, 0.0f, 0.0f, 1.0f,
                                            0.0f, 0.0f, 0.0f, 1.0f};
        FILE* stepBin = fopen("sodium_test_step.bin", "wb");
        if (stepBin != NULL) {
            fwrite(stepPositions, sizeof stepPositions, 1, stepBin);
            fwrite(stepTimes, sizeof stepTimes, 1, stepBin);
            fwrite(stepValues, sizeof stepValues, 1, stepBin);
            fclose(stepBin);
        }
        FILE* stepGltf = fopen("sodium_test_step.gltf", "wb");
        if (stepGltf != NULL) {
            fputs("{\"asset\":{\"version\":\"2.0\"},"
                  "\"scenes\":[{\"nodes\":[0,1,2]}],"
                  "\"nodes\":[{\"mesh\":0},{\"rotation\":[0,0,0,1]},"
                  "{\"rotation\":[0,0,0,1]}],"
                  "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
                  "\"accessors\":["
                  "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
                  "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\","
                  "\"min\":[0],\"max\":[0]},"
                  "{\"bufferView\":2,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}],"
                  "\"bufferViews\":["
                  "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},"
                  "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":8},"
                  "{\"buffer\":0,\"byteOffset\":44,\"byteLength\":32}],"
                  "\"buffers\":[{\"uri\":\"sodium_test_step.bin\",\"byteLength\":76}],"
                  "\"animations\":[{\"samplers\":[{\"input\":1,\"output\":2,"
                  "\"interpolation\":\"STEP\"}],\"channels\":["
                  "{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"rotation\"}},"
                  "{\"sampler\":0,\"target\":{\"node\":2,\"path\":\"rotation\"}}]}]}\n",
                  stepGltf);
            fclose(stepGltf);
            const SodiumModel step = SodiumLoadModel("sodium_test_step.gltf");
            CHECK(step.id != 0);
            CHECK(SodiumGetModelAnimationCount(step) == 1);
            CHECK_NEAR(SodiumGetModelClipLength(step, 0), 0.0, 0.001);
            CHECK(SodiumUpdateModelAnimation(step, 0, 0.5f));
            SodiumResetModelAnimation(step);
            SodiumUnloadModel(step);

            FILE* matrixGltf = fopen("sodium_test_matrix.gltf", "wb");
            if (matrixGltf != NULL) {
                fputs("{\"asset\":{\"version\":\"2.0\"},"
                      "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"matrix\":["
                      "1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]}],"
                      "\"accessors\":["
                      "{\"bufferView\":0,\"componentType\":5126,\"count\":2,"
                      "\"type\":\"SCALAR\",\"min\":[0],\"max\":[0]},"
                      "{\"bufferView\":1,\"componentType\":5126,\"count\":2,"
                      "\"type\":\"VEC4\"}],"
                      "\"bufferViews\":["
                      "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":8},"
                      "{\"buffer\":0,\"byteOffset\":44,\"byteLength\":32}],"
                      "\"buffers\":[{\"uri\":\"sodium_test_step.bin\",\"byteLength\":76}],"
                      "\"animations\":[{\"samplers\":[{\"input\":0,\"output\":1}],"
                      "\"channels\":[{\"sampler\":0,"
                      "\"target\":{\"node\":0,\"path\":\"rotation\"}}]}]}\n",
                      matrixGltf);
                fclose(matrixGltf);
                CHECK(SodiumLoadModel("sodium_test_matrix.gltf").id == 0);
                remove("sodium_test_matrix.gltf");
            }
            remove("sodium_test_step.gltf");
        }
        remove("sodium_test_step.bin");
    }

    {
        static const char* glbJson =
            "{\"asset\":{\"version\":\"2.0\"},"
            "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
            "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
            "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
            "\"type\":\"VEC3\",\"min\":[-0.5,0,0],\"max\":[0.5,1,0]}],"
            "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36}],"
            "\"buffers\":[{\"byteLength\":36}]}";
        static const float glbPositions[9] = {-0.5f, 0.0f, 0.0f, 0.5f, 0.0f,
                                              0.0f,  0.0f, 1.0f, 0.0f};
        FILE* glb = fopen("sodium_test.glb", "wb");
        if (glb != NULL) {
            const size_t jsonLength = strlen(glbJson);
            const size_t jsonPadded = (jsonLength + 3u) & ~(size_t)3u;
            const size_t binLength = sizeof glbPositions;
            const size_t total = 12u + 8u + jsonPadded + 8u + binLength;
            write_u32le(glb, 0x46546C67u);
            write_u32le(glb, 2u);
            write_u32le(glb, (unsigned int)total);
            write_u32le(glb, (unsigned int)jsonPadded);
            write_u32le(glb, 0x4E4F534Au);
            fwrite(glbJson, 1, jsonLength, glb);
            for (size_t index = jsonLength; index < jsonPadded; index++) {
                fputc(' ', glb);
            }
            write_u32le(glb, (unsigned int)binLength);
            write_u32le(glb, 0x004E4942u);
            fwrite(glbPositions, 1, binLength, glb);
            fclose(glb);
            const SodiumModel glbModel = SodiumLoadModel("sodium_test.glb");
            CHECK(glbModel.id != 0);
            CHECK(SodiumGetModelMeshCount(glbModel) == 1);
            SodiumUnloadModel(glbModel);
            remove("sodium_test.glb");
        }
        FILE* badGlb = fopen("sodium_test_bad.glb", "wb");
        if (badGlb != NULL) {
            write_u32le(badGlb, 0x46546C67u);
            write_u32le(badGlb, 1u);
            write_u32le(badGlb, 12u);
            fclose(badGlb);
            CHECK(SodiumLoadModel("sodium_test_bad.glb").id == 0);
            remove("sodium_test_bad.glb");
        }
    }

    {
        static const unsigned short sparseIndices[3] = {0u, 1u, 2u};
        static const float sparsePositions[9] = {-0.5f, -0.5f, 0.0f, 0.5f, -0.5f,
                                                 0.0f,  0.0f,  0.5f, 0.0f};
        FILE* sparseBin = fopen("sodium_test_sparse.bin", "wb");
        if (sparseBin != NULL) {
            fwrite(sparseIndices, sizeof sparseIndices, 1, sparseBin);
            const unsigned short padding = 0;
            fwrite(&padding, sizeof padding, 1, sparseBin);
            fwrite(sparsePositions, sizeof sparsePositions, 1, sparseBin);
            fclose(sparseBin);
        }
        FILE* sparseGltf = fopen("sodium_test_sparse.gltf", "wb");
        if (sparseGltf != NULL) {
            fputs("{\"asset\":{\"version\":\"2.0\"},"
                  "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                  "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
                  "\"accessors\":[{\"componentType\":5126,\"count\":3,"
                  "\"type\":\"VEC3\",\"sparse\":{\"count\":3,"
                  "\"indices\":{\"bufferView\":0,\"componentType\":5123},"
                  "\"values\":{\"bufferView\":1}}}],"
                  "\"bufferViews\":["
                  "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":6},"
                  "{\"buffer\":0,\"byteOffset\":8,\"byteLength\":36}],"
                  "\"buffers\":[{\"uri\":\"sodium_test_sparse.bin\","
                  "\"byteLength\":44}]}\n",
                  sparseGltf);
            fclose(sparseGltf);
            const SodiumModel sparseModel = SodiumLoadModel("sodium_test_sparse.gltf");
            CHECK(sparseModel.id != 0);
            CHECK(SodiumGetModelMeshCount(sparseModel) == 1);
            const SodiumCamera3D sparseCamera = {
                {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
                SODIUM_PROJECTION_PERSPECTIVE};
            CHECK(SodiumSetLightEnabled3D(0));
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(sparseCamera);
            SodiumDrawModel(sparseModel, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                            (SodiumColor){240, 40, 40, 255});
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_sparse.png"));
            SodiumEndDrawing();
            const unsigned char sparseRed[3] = {240, 40, 40};
            check_pixel("sodium_sparse.png", 320, 240, sparseRed);
            remove("sodium_sparse.png");
            CHECK(SodiumSetLightEnabled3D(1));
            SodiumUnloadModel(sparseModel);
            remove("sodium_test_sparse.gltf");
        }
        remove("sodium_test_sparse.bin");
    }

    {
        static const float positions[18] = {-1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f,
                                            1.0f,  1.0f,  0.0f, -1.0f, -1.0f, 0.0f,
                                            1.0f,  1.0f,  0.0f, -1.0f, 1.0f,  0.0f};
        static const float normals[18] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f};
        static const float tangents[24] = {-1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f,
                                           -1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f,
                                           -1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f};
        static const float uvs[12] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
                                      0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
        FILE* normalBin = fopen("sodium_test_normal.bin", "wb");
        if (normalBin != NULL) {
            fwrite(positions, sizeof positions, 1, normalBin);
            fwrite(normals, sizeof normals, 1, normalBin);
            fwrite(tangents, sizeof tangents, 1, normalBin);
            fwrite(uvs, sizeof uvs, 1, normalBin);
            fclose(normalBin);
        }
        const unsigned char flatNormal[4] = {128, 128, 255, 255};
        const unsigned char tiltNormal[4] = {255, 128, 255, 255};
        CHECK(SodiumSaveImage("sodium_test_normal_flat.png", 1, 1, SODIUM_PIXEL_RGBA8,
                              flatNormal));
        CHECK(SodiumSaveImage("sodium_test_normal_tilt.png", 1, 1, SODIUM_PIXEL_RGBA8,
                              tiltNormal));
        static const char* normalJson =
            "{\"asset\":{\"version\":\"2.0\"},\"scenes\":[{\"nodes\":[0]}],"
            "\"nodes\":[{\"mesh\":0}],"
            "\"meshes\":[{\"primitives\":[{\"attributes\":"
            "{\"POSITION\":0,\"NORMAL\":1,\"TANGENT\":2,\"TEXCOORD_0\":3},"
            "\"material\":0}]}],"
            "\"materials\":[{\"normalTexture\":{\"index\":0,\"scale\":%s}}],"
            "\"textures\":[{\"source\":0}],"
            "\"images\":[{\"uri\":\"%s\"}],"
            "\"accessors\":["
            "{\"bufferView\":0,\"componentType\":5126,\"count\":6,\"type\":\"VEC3\"},"
            "{\"bufferView\":1,\"componentType\":5126,\"count\":6,\"type\":\"VEC3\"},"
            "{\"bufferView\":2,\"componentType\":5126,\"count\":6,\"type\":\"VEC4\"},"
            "{\"bufferView\":3,\"componentType\":5126,\"count\":6,\"type\":\"VEC2\"}],"
            "\"bufferViews\":["
            "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":72},"
            "{\"buffer\":0,\"byteOffset\":72,\"byteLength\":72},"
            "{\"buffer\":0,\"byteOffset\":144,\"byteLength\":96},"
            "{\"buffer\":0,\"byteOffset\":240,\"byteLength\":48}],"
            "\"buffers\":[{\"uri\":\"sodium_test_normal.bin\",\"byteLength\":288}]}";
        char normalText[2048];
        snprintf(normalText, sizeof normalText, normalJson, "1.0",
                 "sodium_test_normal_flat.png");
        FILE* flatGltf = fopen("sodium_test_normal_flat.gltf", "wb");
        if (flatGltf != NULL) {
            fputs(normalText, flatGltf);
            fclose(flatGltf);
        }
        snprintf(normalText, sizeof normalText, normalJson, "1.0",
                 "sodium_test_normal_tilt.png");
        FILE* tiltGltf = fopen("sodium_test_normal_tilt.gltf", "wb");
        if (tiltGltf != NULL) {
            fputs(normalText, tiltGltf);
            fclose(tiltGltf);
        }
        snprintf(normalText, sizeof normalText, normalJson, "0.0",
                 "sodium_test_normal_tilt.png");
        FILE* zeroGltf = fopen("sodium_test_normal_zero.gltf", "wb");
        if (zeroGltf != NULL) {
            fputs(normalText, zeroGltf);
            fclose(zeroGltf);
        }

        const SodiumModel flatModel = SodiumLoadModel("sodium_test_normal_flat.gltf");
        const SodiumModel tiltModel = SodiumLoadModel("sodium_test_normal_tilt.gltf");
        const SodiumModel zeroModel = SodiumLoadModel("sodium_test_normal_zero.gltf");
        CHECK(flatModel.id != 0);
        CHECK(tiltModel.id != 0);
        CHECK(zeroModel.id != 0);
        if (flatModel.id != 0 && tiltModel.id != 0 && zeroModel.id != 0) {
            CHECK(SodiumSetLightEnabled3D(1));
            const SodiumCamera3D normalCamera = {
                {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
                SODIUM_PROJECTION_PERSPECTIVE};
            const SodiumModel models[3] = {flatModel, tiltModel, zeroModel};
            static const char* shots[3] = {"sodium_normal_flat.png",
                                           "sodium_normal_tilt.png",
                                           "sodium_normal_zero.png"};
            for (int index = 0; index < 3; index++) {
                SodiumBeginDrawing();
                SodiumClearBackground((SodiumColor){0, 0, 0, 255});
                SodiumBeginMode3D(normalCamera);
                SodiumDrawModel(models[index], (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                                (SodiumColor){255, 255, 255, 255});
                SodiumEndMode3D();
                CHECK(SodiumTakeScreenshot(shots[index]));
                SodiumEndDrawing();
            }
            const int flatLuminance = read_pixel_luminance(shots[0], 320, 240);
            const int tiltLuminance = read_pixel_luminance(shots[1], 320, 240);
            const int zeroLuminance = read_pixel_luminance(shots[2], 320, 240);
            CHECK(flatLuminance > 0);
            CHECK(tiltLuminance + 20 < flatLuminance);
            const int zeroDelta = zeroLuminance - flatLuminance;
            CHECK(zeroDelta <= 8 && zeroDelta >= -8);
            for (int index = 0; index < 3; index++) {
                remove(shots[index]);
            }
        }
        SodiumUnloadModel(flatModel);
        SodiumUnloadModel(tiltModel);
        SodiumUnloadModel(zeroModel);
        remove("sodium_test_normal_flat.gltf");
        remove("sodium_test_normal_tilt.gltf");
        remove("sodium_test_normal_zero.gltf");
        remove("sodium_test_normal_flat.png");
        remove("sodium_test_normal_tilt.png");
        remove("sodium_test_normal.bin");
    }

    FILE* negativeObj = fopen("sodium_test_model.obj", "wb");
    if (negativeObj != NULL) {
        fputs("v\t0\t0\t0\nv\t1\t0\t0\nv\t0\t1\t0\nf\t-3\t-2\t-1\n", negativeObj);
        fclose(negativeObj);
        const SodiumModel negative = SodiumLoadModel("sodium_test_model.obj");
        CHECK(negative.id != 0);
        CHECK(SodiumGetModelMeshCount(negative) == 1);
        SodiumUnloadModel(negative);
        remove("sodium_test_model.obj");
    }
    FILE* corruptObj = fopen("sodium_test_bad.obj", "wb");
    if (corruptObj != NULL) {
        fputs("f 1 2 3\n", corruptObj);
        fclose(corruptObj);
        CHECK(SodiumLoadModel("sodium_test_bad.obj").id == 0);
        remove("sodium_test_bad.obj");
    }
    FILE* nanObj = fopen("sodium_test_nan.obj", "wb");
    if (nanObj != NULL) {
        fputs("v nan 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", nanObj);
        fclose(nanObj);
        CHECK(SodiumLoadModel("sodium_test_nan.obj").id == 0);
        remove("sodium_test_nan.obj");
    }
    FILE* missingMtl = fopen("sodium_test_missing_mtl.obj", "wb");
    if (missingMtl != NULL) {
        fputs("mtllib sodium_missing.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", missingMtl);
        fclose(missingMtl);
        const SodiumModel materialless = SodiumLoadModel("sodium_test_missing_mtl.obj");
        CHECK(materialless.id != 0);
        CHECK(SodiumGetModelMeshCount(materialless) == 1);
        SodiumUnloadModel(materialless);
        remove("sodium_test_missing_mtl.obj");
    }
    FILE* badMtl = fopen("sodium_test_bad.mtl", "wb");
    FILE* badTextureObj = fopen("sodium_test_bad_texture.obj", "wb");
    if (badMtl != NULL && badTextureObj != NULL) {
        fputs("newmtl bad\nKd 0.5 0.5 0.5\nmap_Kd sodium_missing_texture.png\n", badMtl);
        fputs("mtllib sodium_test_bad.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl bad\nf 1 2 3\n",
              badTextureObj);
        fclose(badMtl);
        fclose(badTextureObj);
        const SodiumModel untextured = SodiumLoadModel("sodium_test_bad_texture.obj");
        CHECK(untextured.id != 0);
        CHECK(SodiumGetModelMeshCount(untextured) == 1);
        SodiumUnloadModel(untextured);
        remove("sodium_test_bad.mtl");
        remove("sodium_test_bad_texture.obj");
    } else {
        if (badMtl != NULL) {
            fclose(badMtl);
            remove("sodium_test_bad.mtl");
        }
        if (badTextureObj != NULL) {
            fclose(badTextureObj);
            remove("sodium_test_bad_texture.obj");
        }
    }

    const SodiumSpriteSheet sheet = {4, 2};
    const SodiumRectangle firstFrame = SodiumSpriteFrameRect(sheet, 5, spriteSheet);
    CHECK_NEAR(firstFrame.width, 16.0, 0.001);
    CHECK_NEAR(firstFrame.height, 16.0, 0.001);
    CHECK_NEAR(firstFrame.x, 16.0, 0.001);
    CHECK_NEAR(firstFrame.y, 16.0, 0.001);
    test_sprite_animation();
    test_particles();
    test_particle_system();

    SodiumSpriteAnimation animation = {{4, 2}, 1, 6, 0.12f, 1};
    SodiumSpritePlayer player;
    SodiumPlaySpriteAnimation(&player, &animation);

    ExampleParticle particles[PARTICLE_COUNT];
    memset(particles, 0, sizeof particles);
    for (int index = 0; index < PARTICLE_COUNT; index++) {
        particles[index].position = (SodiumVec2){460.0f + (float)(index % 8) * 6.0f,
                                                 380.0f};
        particles[index].velocity = (SodiumVec2){(float)(index % 7) - 3.0f,
                                                 -40.0f - (float)(index % 11) * 4.0f};
        particles[index].color = (SodiumColor){(unsigned char)(180 + index % 60),
                                               (unsigned char)(120 + index % 80), 90, 220};
        particles[index].size = 2.0f + (float)(index % 5);
        particles[index].maxLife = 0.8f + (float)(index % 7) * 0.1f;
        particles[index].life = particles[index].maxLife;
    }

    static const unsigned char extraPixels[16] = {
        240, 40, 40, 255, 240, 40, 40, 255, 240, 40, 40, 255, 240, 40, 40, 255,
    };

#ifndef SODIUM_NO_SHADERC
    const SodiumShader shader = SodiumLoadShader(kTestShader, NULL);
    CHECK(shader.id != 0);
    const SodiumShader extraShader = SodiumLoadShader(kExtraTextureShader, NULL);
    CHECK(extraShader.id != 0);
    const SodiumTexture extraTexture = SodiumLoadTextureFromMemory(extraPixels, 2, 2);
    CHECK(extraTexture.id != 0);
    CHECK(SodiumSetShaderTexture(extraShader, 1, extraTexture));
    CHECK(!SodiumSetShaderTexture(extraShader, SODIUM_SHADER_TEXTURE_SLOTS, extraTexture));
    CHECK(!SodiumSetShaderTexture(extraShader, 0, (SodiumTexture){9999}));
    CHECK(!SodiumSetShaderTexture((SodiumShader){0}, 0, extraTexture));
    const SodiumShader shader3D = SodiumLoadShader3D(kTestShader3D, NULL);
    CHECK(shader3D.id != 0);
    CHECK(SodiumLoadShader3D(NULL, NULL).id == 0);
    CHECK(SodiumLoadShader("not valid glsl", NULL).id == 0);
    CHECK(SodiumLoadShader3D("not valid glsl", NULL).id == 0);
    CHECK(SodiumLoadShader3D(kTestShader3D, "not valid glsl").id == 0);
    SodiumSetShaderValue(shader3D, 0, 0.5f, 0.25f, 1.0f, 0.0f);
#else
    SodiumShader shader;
    shader.id = 0;
    SodiumShader extraShader;
    extraShader.id = 0;
    SodiumShader shader3D;
    shader3D.id = 0;
    SodiumTexture extraTexture;
    extraTexture.id = 0;
    CHECK(SodiumLoadShader(NULL, NULL).id == 0);
    CHECK(SodiumLoadShader3D(NULL, NULL).id == 0);
#endif

    const SodiumRenderTarget target = SodiumLoadRenderTarget(128, 96);
    CHECK(target.id != 0);
    const SodiumTexture targetTexture = SodiumRenderTargetTexture(target);
    CHECK(targetTexture.id != 0);

    test_images();
    test_image_edits();
    CHECK(SodiumRenderTargetTexture(target).id == targetTexture.id);
    CHECK(SodiumSetTextureFilter(targetTexture, SODIUM_TEXTURE_FILTER_POINT));
    CHECK(SodiumSetTextureWrap(targetTexture, SODIUM_TEXTURE_WRAP_REPEAT));
    CHECK(SodiumResizeRenderTarget(target, 64, 48));
    CHECK(SodiumRenderTargetTexture(target).id == targetTexture.id);
    CHECK(SodiumGetTextureFilter(SodiumRenderTargetTexture(target)) ==
          SODIUM_TEXTURE_FILTER_POINT);
    CHECK(SodiumGetTextureWrap(SodiumRenderTargetTexture(target)) ==
          SODIUM_TEXTURE_WRAP_REPEAT);
    CHECK(SodiumResizeRenderTarget(target, 128, 96));
    CHECK(SodiumGetTextureFilter(SodiumRenderTargetTexture(target)) ==
          SODIUM_TEXTURE_FILTER_POINT);
    CHECK(SodiumGetTextureWrap(SodiumRenderTargetTexture(target)) ==
          SODIUM_TEXTURE_WRAP_REPEAT);
    CHECK(!SodiumResizeRenderTarget(target, -1, 96));
    CHECK(!SodiumResizeRenderTarget(target, 0, 96));
    const SodiumRenderTarget depthTarget = SodiumLoadRenderTargetDepth(64, 48);
    CHECK(depthTarget.id != 0);
    SodiumTexture depthTexture = SodiumRenderTargetDepthTexture(depthTarget);
    CHECK(depthTexture.id != 0);
    CHECK(SodiumGetTextureFilter(depthTexture) == SODIUM_TEXTURE_FILTER_POINT);
    CHECK(!SodiumSetTextureFilter(depthTexture, SODIUM_TEXTURE_FILTER_LINEAR));
    CHECK(SodiumRenderTargetDepthTexture(target).id == 0);
    CHECK(SodiumResizeRenderTarget(depthTarget, 32, 32));
    depthTexture = SodiumRenderTargetDepthTexture(depthTarget);
    CHECK(depthTexture.id != 0);
    CHECK(SodiumGetTextureFilter(depthTexture) == SODIUM_TEXTURE_FILTER_POINT);
    CHECK(!SodiumResizeRenderTarget(depthTarget, 0, 32));
    SodiumRenderTarget missingTarget;
    missingTarget.id = 9999;
    CHECK(!SodiumResizeRenderTarget(missingTarget, 10, 10));
    if (fontPath != NULL) {
        CHECK(SodiumLoadFont(fontPath, 100000).id == 0);
        const int oneCodepoint = 'A';
        CHECK(SodiumLoadFontCodepoints(fontPath, 100000, &oneCodepoint, 1).id == 0);
    }
    CHECK(SodiumLoadTextureFromMemory(NULL, 4, 4).id == 0);
    CHECK(SodiumLoadTextureFromMemory(checker, 0, 4).id == 0);
    CHECK(SodiumLoadTextureFromMemory(checker, 4, -1).id == 0);

    SodiumSetMSAA(4);
    for (int frame = 0; frame < 3; frame++) {
        if (frame == 1) {
            SodiumSetMSAA(1);
        }
        if (frame == 2) {
            SodiumSetMSAA(4);
        }
        if (frame > 0) {
            SodiumMesh cycleMesh = SodiumGenMeshCube(1.2f, 1.2f, 1.2f);
            CHECK(SodiumUploadMesh(proceduralModel, cycleMesh));
            SodiumUnloadMesh(&cycleMesh);
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){16, 18, 26, 255});
        if (frame == 0) {
            CHECK(!SodiumSetTextureFilter(texture, SODIUM_TEXTURE_FILTER_LINEAR));
            CHECK(!SodiumSetTextureWrap(texture, SODIUM_TEXTURE_WRAP_CLAMP));
            const char* reloadPath = find_asset("checker.png");
            if (reloadPath != NULL) {
                CHECK(SodiumReloadTexture(texture, reloadPath));
            }
            if (font.id != 0 && fontPath != NULL) {
                CHECK(SodiumReloadFont(font, fontPath, 24));
            }
        }

        SodiumBeginRenderTarget(target);
        SodiumClearBackground((SodiumColor){40, 50, 80, 255});
        SodiumDrawCircle(64.0f, 48.0f, 28.0f, (SodiumColor){230, 150, 70, 255});
        const SodiumCamera3D targetCamera = {
            {2.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
            SODIUM_PROJECTION_PERSPECTIVE};
        SodiumBeginMode3D(targetCamera);
        const SodiumRay3D targetRay =
            SodiumGetScreenToWorldRay((SodiumVec2){64.0f, 48.0f}, targetCamera);
        float targetRayDistance = 0.0f;
        CHECK(SodiumRay3DSphereHit(targetRay, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                                   &targetRayDistance));
        CHECK(targetRayDistance > 0.0f);
        SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                       (SodiumColor){90, 200, 120, 255});
        SodiumDrawCubeWires((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                            (SodiumColor){220, 230, 255, 255});
        SodiumDrawSphereWires((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 8, 12,
                              (SodiumColor){220, 230, 255, 255});
        SodiumDrawPoint3D((SodiumVec3){0.0f, 2.0f, 0.0f},
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel(model, (SodiumVec3){0.0f, 0.0f, 0.0f}, 0.5f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawLine3D((SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){1.0f, 1.0f, 1.0f},
                         (SodiumColor){255, 255, 255, 255});
        SodiumDrawPlane3D((SodiumVec3){0.0f, -0.5f, 0.0f}, (SodiumVec2){1.5f, 1.5f}, texture,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(targetCamera, texture, (SodiumVec3){0.0f, 1.5f, 0.0f}, 0.8f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();
        SodiumEndRenderTarget();

        SodiumBeginRenderTarget(depthTarget);
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginMode3D(targetCamera);
        SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                       (SodiumColor){90, 200, 120, 255});
        SodiumEndMode3D();
        SodiumEndRenderTarget();

        draw_scene(texture, targetTexture, shader, font, codepointFont);
        draw_effects(spriteSheet, texture, &animation, &player, particles, 1.0f / 60.0f);

        const SodiumCamera3D camera3D = {
            {0.0f, 2.5f, 5.0f}, {0.0f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
            frame == 2 ? SODIUM_PROJECTION_ORTHOGRAPHIC : SODIUM_PROJECTION_PERSPECTIVE};
        SodiumBeginMode3D(camera3D);
        SodiumDrawGrid(8, 0.5f);
        SodiumDrawGrid(INT_MAX, 1.0f);
        SodiumDrawCube((SodiumVec3){-1.0f, 0.5f, 0.0f}, 1.0f, 1.0f, 1.0f,
                       (SodiumColor){220, 130, 70, 255});
        SodiumDrawCubeWires((SodiumVec3){-1.0f, 0.5f, 0.0f}, 1.0f, 1.0f, 1.0f,
                            (SodiumColor){230, 240, 255, 255});
        SodiumDrawSphere((SodiumVec3){1.0f, 0.6f, 0.0f}, 0.6f,
                         (SodiumColor){90, 170, 230, 255});
        SodiumDrawSphereWires((SodiumVec3){1.0f, 0.6f, 0.0f}, 0.62f, 10, 16,
                              (SodiumColor){200, 225, 255, 255});
        SodiumDrawCubeV((SodiumVec3){-2.5f, 0.6f, 0.0f}, (SodiumVec3){0.6f, 1.2f, 0.6f},
                        (SodiumColor){210, 160, 90, 255});
        SodiumDrawCubeWiresV((SodiumVec3){-2.5f, 0.6f, 0.0f}, (SodiumVec3){0.62f, 1.22f, 0.62f},
                             (SodiumColor){240, 220, 190, 255});
        SodiumDrawCylinder((SodiumVec3){2.2f, 0.0f, 0.0f}, 0.35f, 0.55f, 1.2f, 12,
                           (SodiumColor){120, 190, 160, 255});
        SodiumDrawCone((SodiumVec3){3.4f, 0.0f, 0.0f}, 0.55f, 1.2f, 12,
                       (SodiumColor){200, 120, 200, 255});
        SodiumDrawTorus((SodiumVec3){-1.5f, 1.0f, -1.5f}, 0.6f, 0.18f, 8, 12,
                        (SodiumColor){220, 180, 100, 255});
        SodiumDrawEllipsoid((SodiumVec3){1.6f, 1.2f, -1.5f}, 0.6f, 0.35f, 0.45f,
                            (SodiumColor){100, 180, 220, 255});
        SodiumDrawCapsule((SodiumVec3){-0.6f, 0.2f, -2.4f},
                          (SodiumVec3){0.6f, 1.2f, -2.4f}, 0.25f, 6, 10,
                          (SodiumColor){190, 140, 220, 255});
        SodiumDrawTriangle3D((SodiumVec3){2.0f, 1.8f, -2.0f},
                             (SodiumVec3){2.6f, 1.8f, -2.0f},
                             (SodiumVec3){2.3f, 2.4f, -2.0f},
                             (SodiumColor){240, 210, 90, 255});
        const SodiumVec3 strip[4] = {{-2.2f, 1.9f, -2.0f},
                                     {-1.6f, 1.9f, -2.0f},
                                     {-2.2f, 2.4f, -2.0f},
                                     {-1.6f, 2.4f, -2.0f}};
        SodiumDrawTriangleStrip3D(strip, 4, (SodiumColor){140, 200, 120, 255});
        SodiumDrawPoint3D((SodiumVec3){0.0f, 2.0f, 0.0f},
                          (SodiumColor){240, 210, 90, 255});
        SodiumDrawModel(model, (SodiumVec3){4.5f, 0.5f, 2.0f}, 0.5f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel(proceduralModel, (SodiumVec3){0.0f, 1.2f, -1.5f}, 1.0f,
                        (SodiumColor){180, 220, 255, 255});
        SodiumDrawBoundingBox(proceduralBox, (SodiumColor){240, 210, 90, 255});
        SodiumDrawBoundingBox((SodiumBoundingBox){{1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}},
                              (SodiumColor){240, 210, 90, 255});
        SodiumDrawBoundingBox((SodiumBoundingBox){{NAN, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
                              (SodiumColor){240, 210, 90, 255});
        CHECK(!SodiumUploadMesh(proceduralModel, (SodiumMesh){0}));
        SodiumDrawModelEx(model, (SodiumVec3){4.5f, 0.5f, 2.0f}, (SodiumVec3){0.0f, 1.0f, 0.0f},
                          30.0f, 0.5f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawModelEx(model, (SodiumVec3){4.5f, 0.5f, 2.0f}, (SodiumVec3){0.0f, 0.0f, 0.0f},
                          30.0f, 0.5f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawModelEx(model, (SodiumVec3){4.5f, 0.5f, 2.0f}, (SodiumVec3){NAN, 0.0f, 0.0f},
                          30.0f, 0.5f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawModelEx(model, (SodiumVec3){4.5f, 0.5f, 2.0f}, (SodiumVec3){0.0f, 1.0f, 0.0f},
                          NAN, 0.5f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawModelAnimated(model, modelAnimation, 0.5f, (SodiumVec3){4.5f, 0.5f, 2.0f},
                                (SodiumVec3){0.0f, 1.0f, 0.0f}, 0.0f, 0.5f,
                                (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel(gltfModel, (SodiumVec3){0.0f, 0.5f, -3.5f}, 0.5f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel(skinnedModel, (SodiumVec3){-3.0f, 0.5f, -3.5f}, 0.7f,
                        (SodiumColor){255, 255, 255, 255});
        if (morphModel.id != 0) {
            SodiumSetModelMorphWeight(morphModel, 0, 0, 1.0f);
            SodiumDrawModel(morphModel, (SodiumVec3){-1.5f, 0.0f, -3.5f}, 0.8f,
                            (SodiumColor){255, 255, 255, 255});
            SodiumSetModelMorphWeight(morphModel, 0, 0, 0.0f);
        }
        if (cesiumModel.id != 0) {
            SodiumUpdateModelAnimation(cesiumModel, 0, 0.6f);
            SodiumDrawModel(cesiumModel, (SodiumVec3){-2.5f, 0.0f, -4.5f}, 1.0f,
                            (SodiumColor){255, 255, 255, 255});
            SodiumResetModelAnimation(cesiumModel);
        }
        SodiumDrawModelAnimated(model, (SodiumModelAnimation){999}, 0.5f,
                                (SodiumVec3){4.5f, 0.5f, 2.0f},
                                (SodiumVec3){0.0f, 1.0f, 0.0f}, 0.0f, 0.5f,
                                (SodiumColor){255, 255, 255, 255});
        SodiumDrawModelAnimated(model, modelAnimation, NAN, (SodiumVec3){4.5f, 0.5f, 2.0f},
                                (SodiumVec3){0.0f, 1.0f, 0.0f}, 0.0f, 0.5f,
                                (SodiumColor){255, 255, 255, 255});
        SodiumBeginShaderMode3D(shader3D);
        SodiumDrawCube((SodiumVec3){0.0f, 3.2f, 0.0f}, 0.4f, 0.4f, 0.4f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumEndShaderMode3D();
        SodiumBeginShaderMode3D((SodiumShader){999});
        SodiumBeginShaderMode3D((SodiumShader){0});
        SodiumBeginShaderMode(shader3D);
        SodiumBeginShaderMode3D(shader);
        SodiumDrawCube((SodiumVec3){0.0f, 3.6f, 0.0f}, 0.3f, 0.3f, 0.3f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumEndShaderMode();
        SodiumEndShaderMode3D();
        SodiumDrawModel(model, (SodiumVec3){NAN, 0.0f, 0.0f}, 1.0f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel(model, (SodiumVec3){0.0f, 0.0f, 0.0f}, NAN,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawModel((SodiumModel){999}, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawLine3D((SodiumVec3){-1.0f, 0.5f, 0.0f}, (SodiumVec3){1.0f, 0.6f, 0.0f},
                         (SodiumColor){240, 210, 90, 255});
        SodiumDrawPlane3D((SodiumVec3){0.0f, 0.0f, -1.0f}, (SodiumVec2){2.0f, 2.0f}, texture,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawPlane3D((SodiumVec3){0.0f, 0.0f, -1.0f}, (SodiumVec2){0.0f, 2.0f}, texture,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(camera3D, texture, (SodiumVec3){0.0f, 1.5f, 0.0f}, 1.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(camera3D, texture, (SodiumVec3){0.0f, 1.5f, 0.0f}, 0.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumTexture missingTexture;
        missingTexture.id = 999;
        SodiumDrawPlane3D((SodiumVec3){0.0f, 0.0f, -1.0f}, (SodiumVec2){1.0f, 1.0f},
                          missingTexture, (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(camera3D, texture, (SodiumVec3){NAN, 0.0f, 0.0f}, 1.0f,
                            (SodiumColor){255, 255, 255, 255});

        const SodiumCamera3D rayCamera = {
            {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 90.0f,
            SODIUM_PROJECTION_PERSPECTIVE};
        const SodiumVec2 screenCenter = {(float)SodiumGetScreenWidth() * 0.5f,
                                         (float)SodiumGetScreenHeight() * 0.5f};
        const SodiumRay3D centerRay = SodiumGetScreenToWorldRay(screenCenter, rayCamera);
        CHECK_NEAR(centerRay.direction.x, 0.0, 0.01);
        CHECK_NEAR(centerRay.direction.y, 0.0, 0.01);
        CHECK_NEAR(centerRay.direction.z, -1.0, 0.01);
        float rayDistance = 0.0f;
        CHECK(SodiumRay3DSphereHit(centerRay, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                                   &rayDistance));
        CHECK_NEAR(rayDistance, 4.0, 0.05);
        const SodiumRay3D rightRay = SodiumGetScreenToWorldRay(
            (SodiumVec2){(float)SodiumGetScreenWidth() - 1.0f, screenCenter.y}, rayCamera);
        CHECK(rightRay.direction.x > 0.1f);
        const SodiumRay3D topRay = SodiumGetScreenToWorldRay(
            (SodiumVec2){screenCenter.x, 0.0f}, rayCamera);
        CHECK(topRay.direction.y > 0.1f);
        const SodiumCamera3D orthoRayCamera = {
            {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 4.0f,
            SODIUM_PROJECTION_ORTHOGRAPHIC};
        const SodiumRay3D orthoRay = SodiumGetScreenToWorldRay(
            (SodiumVec2){(float)SodiumGetScreenWidth() * 0.75f, screenCenter.y},
            orthoRayCamera);
        CHECK(orthoRay.origin.x > 0.5f);
        CHECK_NEAR(orthoRay.direction.z, -1.0, 0.01);
        const SodiumCamera3D badRayCamera = {
            {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
            SODIUM_PROJECTION_PERSPECTIVE};
        const SodiumRay3D badRay = SodiumGetScreenToWorldRay(screenCenter, badRayCamera);
        CHECK_NEAR(badRay.direction.z, 0.0, 0.001);
        SodiumBeginMode3D(camera3D);
        SodiumBeginMode3D(camera3D);
        SodiumDrawCube((SodiumVec3){0.0f, 1.5f, 0.0f}, 0.4f, 0.4f, 0.4f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();
        SodiumDrawSphere((SodiumVec3){0.0f, 2.0f, 0.0f}, 0.3f,
                         (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();
        SodiumDrawCube((SodiumVec3){0.0f, 2.5f, 0.0f}, 0.4f, 0.4f, 0.4f,
                       (SodiumColor){255, 255, 255, 255});
        const SodiumCamera3D parallelCamera = {
            {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 45.0f,
            SODIUM_PROJECTION_PERSPECTIVE};
        const SodiumRay3D parallelRay =
            SodiumGetScreenToWorldRay(screenCenter, parallelCamera);
        CHECK_NEAR(parallelRay.direction.z, -1.0, 0.01);
        SodiumBeginMode3D(parallelCamera);
        SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 0.5f, 0.5f, 0.5f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(parallelCamera, texture, (SodiumVec3){0.0f, 0.0f, 0.0f}, 0.6f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();
        const SodiumCamera3D badCamera = {
            {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, NAN,
            SODIUM_PROJECTION_PERSPECTIVE};
        SodiumBeginMode3D(badCamera);
        SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 0.0f, 1.0f, 1.0f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumDrawSphere((SodiumVec3){0.0f, 0.0f, 0.0f}, -1.0f,
                         (SodiumColor){255, 255, 255, 255});
        SodiumDrawLine3D((SodiumVec3){NAN, 0.0f, 0.0f}, (SodiumVec3){1.0f, 1.0f, 1.0f},
                         (SodiumColor){255, 255, 255, 255});
        SodiumDrawCubeWires((SodiumVec3){0.0f, 0.0f, 0.0f}, 0.0f, 1.0f, 1.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawSphereWires((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 2, 2,
                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawSphereWires((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, INT_MAX, INT_MAX,
                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawPoint3D((SodiumVec3){NAN, 0.0f, 0.0f},
                          (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();
        SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                       (SodiumColor){255, 255, 255, 255});

        SodiumDrawPolygon((SodiumVec2){10.0f, 10.0f}, INT_MAX, 5.0f, 0.0f,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawPolygon((SodiumVec2){10.0f, 10.0f}, 5000, 5.0f, 0.0f,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircle(-100.0f, -100.0f, -5.0f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircle(-100.0f, -100.0f, NAN, (SodiumColor){255, 255, 255, 255});
        SodiumDrawArc(100.0f, 100.0f, 20.0f, 0.0f, 1.0e30f, 4.0f,
                      (SodiumColor){255, 255, 255, 255});
        SodiumDrawRectangleGradientVertical(200.0f, 200.0f, 64.0f, 32.0f,
                                            (SodiumColor){255, 0, 0, 255},
                                            (SodiumColor){0, 0, 255, 255});
        SodiumDrawRectangleGradientHorizontal(270.0f, 200.0f, 64.0f, 32.0f,
                                              (SodiumColor){0, 255, 0, 255},
                                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawRing((SodiumVec2){400.0f, 300.0f}, 10.0f, 20.0f, 0.0f, 270.0f,
                       (SodiumColor){200, 120, 60, 255});
        SodiumDrawCircleSector((SodiumVec2){450.0f, 300.0f}, 25.0f, -30.0f, 120.0f,
                               (SodiumColor){60, 120, 200, 255});
        SodiumDrawEllipseLines(500.0f, 300.0f, 30.0f, 15.0f, 2.0f,
                               (SodiumColor){200, 200, 60, 255});
        SodiumDrawPolyLines((SodiumVec2){550.0f, 300.0f}, 6, 20.0f, 15.0f, 2.0f,
                            (SodiumColor){200, 60, 200, 255});
        SodiumDrawRoundedRectLines(100.0f, 300.0f, 80.0f, 40.0f, 10.0f, 2.0f,
                                   (SodiumColor){60, 200, 200, 255});
        SodiumDrawRing((SodiumVec2){0.0f, 0.0f}, -1.0f, 10.0f, 0.0f, 90.0f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumDrawRing((SodiumVec2){0.0f, 0.0f}, 10.0f, 5.0f, 0.0f, 90.0f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumDrawRing((SodiumVec2){0.0f, 0.0f}, 5.0f, 10.0f, 90.0f, 0.0f,
                       (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircleSector((SodiumVec2){0.0f, 0.0f}, -1.0f, 0.0f, 90.0f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawEllipseLines(0.0f, 0.0f, NAN, 10.0f, 1.0f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawPolyLines((SodiumVec2){0.0f, 0.0f}, 2, 10.0f, 0.0f, 1.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawRoundedRectLines(0.0f, 0.0f, -10.0f, 10.0f, 2.0f, 1.0f,
                                   (SodiumColor){255, 255, 255, 255});
        const SodiumVec2 fanPoints[4] = {{10.0f, 250.0f}, {40.0f, 250.0f},
                                         {48.0f, 280.0f}, {4.0f, 280.0f}};
        SodiumDrawTriangleFan(fanPoints, 4, (SodiumColor){80, 160, 220, 255});
        const SodiumVec2 stripPoints[4] = {{60.0f, 250.0f}, {90.0f, 250.0f},
                                           {60.0f, 280.0f}, {90.0f, 280.0f}};
        SodiumDrawTriangleStrip(stripPoints, 4, (SodiumColor){220, 160, 80, 255});
        SodiumDrawTriangleFan(NULL, 4, (SodiumColor){255, 255, 255, 255});
        SodiumDrawTriangleFan(fanPoints, 2, (SodiumColor){255, 255, 255, 255});
        SodiumDrawTriangleStrip(NULL, 4, (SodiumColor){255, 255, 255, 255});
        SodiumDrawTriangleStrip(stripPoints, 2, (SodiumColor){255, 255, 255, 255});
        SodiumDrawRectangleGradientEx((SodiumRectangle){120.0f, 250.0f, 32.0f, 32.0f},
                                      (SodiumColor){240, 40, 40, 255},
                                      (SodiumColor){40, 240, 40, 255},
                                      (SodiumColor){40, 40, 240, 255},
                                      (SodiumColor){240, 240, 240, 255});
        SodiumDrawRectangleGradientEx((SodiumRectangle){0.0f, 0.0f, -1.0f, 1.0f},
                                      (SodiumColor){255, 255, 255, 255},
                                      (SodiumColor){255, 255, 255, 255},
                                      (SodiumColor){255, 255, 255, 255},
                                      (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircleGradient(180.0f, 265.0f, 20.0f, (SodiumColor){240, 40, 40, 255},
                                 (SodiumColor){40, 40, 240, 255});
        SodiumDrawCircleGradient(180.0f, 265.0f, -1.0f, (SodiumColor){240, 40, 40, 255},
                                 (SodiumColor){40, 40, 240, 255});
        SodiumDrawRingLines((SodiumVec2){230.0f, 265.0f}, 8.0f, 18.0f, 0.0f, 270.0f, 2.0f,
                            (SodiumColor){200, 120, 60, 255});
        SodiumDrawRingLines((SodiumVec2){230.0f, 265.0f}, 18.0f, 8.0f, 0.0f, 90.0f, 2.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawRingLines((SodiumVec2){230.0f, 265.0f}, 8.0f, 18.0f, 0.0f, 0.0f, 2.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircleSectorLines((SodiumVec2){270.0f, 265.0f}, 20.0f, -30.0f, 120.0f, 2.0f,
                                    (SodiumColor){60, 120, 200, 255});
        SodiumDrawCircleSectorLines((SodiumVec2){270.0f, 265.0f}, -1.0f, 0.0f, 90.0f, 2.0f,
                                    (SodiumColor){255, 255, 255, 255});
        const SodiumVec2 splinePoints[4] = {{300.0f, 250.0f}, {340.0f, 290.0f},
                                            {370.0f, 250.0f}, {410.0f, 290.0f}};
        SodiumDrawSplineLinear(splinePoints, 4, 2.0f, (SodiumColor){200, 60, 200, 255});
        SodiumDrawSplineCatmullRom(splinePoints, 4, 1.5f, (SodiumColor){60, 200, 200, 255});
        SodiumDrawSplineBezierQuadratic(splinePoints, 3, 1.5f, (SodiumColor){200, 200, 60, 255});
        SodiumDrawSplineBezierCubic(splinePoints, 4, 1.5f, (SodiumColor){240, 120, 40, 255});
        SodiumDrawSplineSegmentLinear(splinePoints[0], splinePoints[1], 1.0f,
                                      (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineSegmentCatmullRom(splinePoints[0], splinePoints[1], splinePoints[2],
                                          splinePoints[3], 1.0f,
                                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineSegmentBezierQuadratic(splinePoints[0], splinePoints[1],
                                               splinePoints[2], 1.0f,
                                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineSegmentBezierCubic(splinePoints[0], splinePoints[1], splinePoints[2],
                                           splinePoints[3], 1.0f,
                                           (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineLinear(NULL, 4, 2.0f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineLinear(splinePoints, 1, 2.0f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineCatmullRom(splinePoints, 1, 2.0f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineBezierQuadratic(splinePoints, 2, 2.0f,
                                        (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineBezierCubic(splinePoints, 3, 2.0f,
                                    (SodiumColor){255, 255, 255, 255});
        const SodiumVec2 badSpline[2] = {{NAN, 0.0f}, {10.0f, 10.0f}};
        SodiumDrawSplineLinear(badSpline, 2, 2.0f, (SodiumColor){255, 255, 255, 255});
        SodiumDrawSplineSegmentLinear(splinePoints[0], splinePoints[1], -1.0f,
                                      (SodiumColor){255, 255, 255, 255});
        const SodiumVec2 polyPoints[4] = {{430.0f, 250.0f}, {470.0f, 250.0f},
                                          {470.0f, 290.0f}, {430.0f, 290.0f}};
        const SodiumVec2 polyUvs[5] = {{0.5f, 0.5f}, {0.0f, 0.0f}, {1.0f, 0.0f},
                                       {1.0f, 1.0f}, {0.0f, 1.0f}};
        SodiumDrawTexturePoly(texture, (SodiumVec2){450.0f, 270.0f}, polyPoints, polyUvs, 4,
                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawTexturePoly((SodiumTexture){0}, (SodiumVec2){450.0f, 270.0f}, polyPoints,
                              polyUvs, 4, (SodiumColor){255, 255, 255, 255});
        SodiumDrawTexturePoly(texture, (SodiumVec2){450.0f, 270.0f}, NULL, polyUvs, 4,
                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawTexturePoly(texture, (SodiumVec2){450.0f, 270.0f}, polyPoints, polyUvs, 2,
                              (SodiumColor){255, 255, 255, 255});
        CHECK(!SodiumResizeRenderTarget(target, 32, 32));
        SodiumDrawNineSlice(texture, (SodiumRectangle){0.0f, 0.0f, 1.0f, 1.0f}, 100.0f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawNineSliceEx(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                              (SodiumRectangle){0.0f, 0.0f, 1.0f, 1.0f}, 100.0f, 100.0f,
                              100.0f, 100.0f, (SodiumVec2){0.0f, 0.0f}, 45.0f,
                              (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureRec(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                             (SodiumVec2){300.0f, 330.0f},
                             (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureRec((SodiumTexture){0}, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                             (SodiumVec2){0.0f, 0.0f},
                             (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureTiled(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                               (SodiumRectangle){350.0f, 330.0f, 80.0f, 40.0f},
                               (SodiumVec2){0.0f, 0.0f}, 0.0f, 1.0f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureTiled(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                               (SodiumRectangle){450.0f, 330.0f, 60.0f, 60.0f},
                               (SodiumVec2){30.0f, 30.0f}, 30.0f, 0.75f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureTiled(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                               (SodiumRectangle){0.0f, 0.0f, 0.0f, 10.0f},
                               (SodiumVec2){0.0f, 0.0f}, 0.0f, 1.0f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureTiled(texture, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                               (SodiumRectangle){0.0f, 0.0f, 10.0f, 10.0f},
                               (SodiumVec2){0.0f, 0.0f}, 0.0f, 0.0f,
                               (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureTiled((SodiumTexture){0}, (SodiumRectangle){0.0f, 0.0f, 16.0f, 16.0f},
                               (SodiumRectangle){0.0f, 0.0f, 10.0f, 10.0f},
                               (SodiumVec2){0.0f, 0.0f}, 0.0f, 1.0f,
                               (SodiumColor){255, 255, 255, 255});
        const SodiumSpriteClip emptyClip = {NULL, 2, 0.1f, 1};
        SodiumDrawSpriteClip(texture, &emptyClip, &player, (SodiumRectangle){0, 0, 8, 8},
                             (SodiumVec2){0, 0}, 0.0f, 0, 0,
                             (SodiumColor){255, 255, 255, 255});
        char longPath[600];
        memset(longPath, 'a', sizeof longPath - 1);
        longPath[sizeof longPath - 1] = '\0';
        CHECK(!SodiumTakeScreenshot(longPath));
        example_update_particle_array(particles, PARTICLE_COUNT, (SodiumVec2){0.0f, 120.0f}, 0.9f,
                              1.0f / 60.0f);

        if (frame == 0) {
            for (int index = 0; index < BATCH_TRIANGLES; index++) {
                const float offset = (float)(index % 200) * 2.0f;
                SodiumDrawTriangle((SodiumVec2){0.0f + offset, 200.0f},
                                   (SodiumVec2){2.0f + offset, 200.0f},
                                   (SodiumVec2){1.0f + offset, 202.0f},
                                   (SodiumColor){20, 30, 40, 255});
            }
            SodiumDrawRectangle(10.0f, 10.0f, 40.0f, 40.0f,
                                (SodiumColor){12, 34, 56, 255});
            char widgetBuffer[32];
            SodiumTextInput widget;
            SodiumInitTextInput(&widget, widgetBuffer, (int)sizeof widgetBuffer, 0);
            SodiumSetTextInputText(&widget, "this is a long field text");
            SodiumSetTextInputFocus(&widget, 1);
            SodiumDrawRectangle(20.0f, 300.0f, 120.0f, 32.0f,
                                (SodiumColor){20, 24, 32, 255});
            SodiumDrawRectangleLines(20.0f, 300.0f, 120.0f, 32.0f, 1.0f,
                                     (SodiumColor){90, 170, 240, 255});
            SodiumDrawText(widget.buffer, 26.0f, 306.0f, 12.0f,
                           (SodiumColor){230, 235, 245, 255});
            const float caretX = 26.0f + SodiumMeasureText(widget.buffer, 12.0f).x;
            SodiumDrawRectangle(caretX, 306.0f, 2.0f, 12.0f,
                                (SodiumColor){120, 200, 255, 255});
            CHECK(widget.length > 0);
            CHECK(SodiumTakeScreenshot("sodium_batch.png"));
            for (int index = 0; index < 8; index++) {
                const SodiumTexture churn =
                    SodiumLoadTextureFromMemory(checker, 16, 16);
                CHECK(churn.id != 0);
                SodiumUnloadTexture(churn);
            }
            if (fontPath != NULL) {
                const SodiumFont churn = SodiumLoadFont(fontPath, 18);
                CHECK(churn.id != 0);
                SodiumUnloadFont(churn);
            }
        }

        SodiumEndDrawing();
    }

    {
        SodiumRenderTargetDesc singleDesc;
        singleDesc.width = 64;
        singleDesc.height = 64;
        singleDesc.format = SODIUM_TARGET_RGBA8;
        singleDesc.colorCount = 1;
        singleDesc.samples = 1;
        const SodiumRenderTarget singleTarget = SodiumLoadRenderTargetEx(&singleDesc);
        CHECK(singleTarget.id != 0);
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(singleTarget);
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumDrawRectangle(0.0f, 0.0f, 64.0f, 64.0f, (SodiumColor){240, 40, 40, 255});
        SodiumEndRenderTarget();
        SodiumEndDrawing();
        SodiumImage singleImage =
            SodiumLoadImageFromTexture(SodiumRenderTargetTexture(singleTarget));
        CHECK(singleImage.pixels != NULL);
        const size_t singleCenter =
            ((size_t)(singleImage.height / 2) * singleImage.width + singleImage.width / 2) * 4u;
        CHECK(singleImage.pixels[singleCenter + 0u] == 240);
        CHECK(singleImage.pixels[singleCenter + 1u] == 40);
        CHECK(singleImage.pixels[singleCenter + 2u] == 40);
        SodiumUnloadImage(&singleImage);
        SodiumUnloadRenderTarget(singleTarget);

        SodiumRenderTargetDesc msaaDesc = singleDesc;
        msaaDesc.samples = 3;
        CHECK(SodiumLoadRenderTargetEx(&msaaDesc).id == 0);
        msaaDesc.samples = 4;
        const SodiumRenderTarget msaaTarget = SodiumLoadRenderTargetEx(&msaaDesc);
        CHECK(msaaTarget.id != 0);
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(msaaTarget);
        SodiumClearBackground((SodiumColor){0, 0, 240, 255});
        SodiumEndRenderTarget();
        SodiumPassOptions loadOptions;
        loadOptions.clearColor = 0;
        loadOptions.color = (SodiumColor){0, 0, 0, 255};
        loadOptions.clearDepth = 0;
        loadOptions.depth = 1.0f;
        loadOptions.color1 = (SodiumColor){0, 0, 0, 255};
        SodiumBeginRenderTargetEx(msaaTarget, loadOptions);
        SodiumEndRenderTarget();
        SodiumEndDrawing();
        SodiumImage msaaImage =
            SodiumLoadImageFromTexture(SodiumRenderTargetTexture(msaaTarget));
        CHECK(msaaImage.pixels != NULL);
        const size_t msaaCenter =
            ((size_t)(msaaImage.height / 2) * msaaImage.width + msaaImage.width / 2) * 4u;
        CHECK(msaaImage.pixels[msaaCenter + 0u] == 0);
        CHECK(msaaImage.pixels[msaaCenter + 1u] == 0);
        CHECK(msaaImage.pixels[msaaCenter + 2u] == 240);
        SodiumUnloadImage(&msaaImage);
        SodiumUnloadRenderTarget(msaaTarget);
    }

    {
        const SodiumRenderTarget gradientTarget = SodiumLoadRenderTarget(64, 64);
        CHECK(gradientTarget.id != 0);
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(gradientTarget);
        SodiumDrawRectangleGradientEx(
            (SodiumRectangle){0.0f, 0.0f, 64.0f, 64.0f},
            (SodiumColor){240, 40, 40, 255}, (SodiumColor){40, 240, 40, 255},
            (SodiumColor){40, 40, 240, 255}, (SodiumColor){240, 240, 240, 255});
        SodiumEndRenderTarget();
        SodiumEndDrawing();
        SodiumImage gradientImage =
            SodiumLoadImageFromTexture(SodiumRenderTargetTexture(gradientTarget));
        CHECK(gradientImage.pixels != NULL);
        if (gradientImage.pixels != NULL) {
            const size_t right = (size_t)gradientImage.width - 1u;
            const size_t bottom = (size_t)gradientImage.height - 1u;
            const unsigned char* tl = gradientImage.pixels;
            const unsigned char* tr = tl + right * 4u;
            const unsigned char* bl = tl + bottom * (size_t)gradientImage.width * 4u;
            const unsigned char* br = bl + right * 4u;
            CHECK(tl[0] > 200 && tl[1] < tl[0] && tl[2] < tl[0]);
            CHECK(tr[1] > 200 && tr[0] < tr[1] && tr[2] < tr[1]);
            CHECK(bl[2] > 200 && bl[0] < bl[2] && bl[1] < bl[2]);
            CHECK(br[0] > 200 && br[1] > 200 && br[2] > 200);
            SodiumUnloadImage(&gradientImage);
        }
        SodiumUnloadRenderTarget(gradientTarget);
    }

    const SodiumTexture depthReadTexture = SodiumRenderTargetDepthTexture(depthTarget);
    CHECK(depthReadTexture.id != 0);
    SodiumImage depthRead = SodiumLoadImageFromTexture(depthReadTexture);
    CHECK(depthRead.pixels != NULL);
    CHECK(depthRead.width == 32);
    CHECK(depthRead.height == 32);
    const unsigned char* depthCorner =
        depthRead.pixels + ((size_t)1 * depthRead.width + 1) * 4u;
    const unsigned char* depthCenter =
        depthRead.pixels + ((size_t)(depthRead.height / 2) * depthRead.width +
                            depthRead.width / 2) * 4u;
    CHECK(depthCorner[0] >= 250);
    CHECK(depthCorner[3] == 255);
    CHECK(depthCenter[0] < 255);
    CHECK(depthCenter[3] == 255);
    SodiumUnloadImage(&depthRead);

    CHECK(SodiumGetTextureFilter(texture) == SODIUM_TEXTURE_FILTER_POINT);
    CHECK(SodiumGetTextureWrap(texture) == SODIUM_TEXTURE_WRAP_REPEAT);
    if (font.id != 0) {
        CHECK(SodiumFontTexture(font).id == fontTextureBefore.id);
        CHECK(SodiumGetTextureFilter(fontTextureBefore) == SODIUM_TEXTURE_FILTER_POINT);
    }

    for (int index = 0; index < 16; index++) {
        CHECK(SodiumResizeRenderTarget(target, 64 + index % 3 * 16, 48 + index % 2 * 16));
    }
    CHECK(SodiumResizeRenderTarget(target, 128, 96));
    CHECK(SodiumRenderTargetTexture(target).id == targetTexture.id);
    for (int index = 0; index < 8; index++) {
        const SodiumRenderTarget temporary = SodiumLoadRenderTarget(32 + index, 24 + index);
        CHECK(temporary.id != 0);
        SodiumUnloadRenderTarget(temporary);
    }

    const unsigned char batchColor[3] = {12, 34, 56};
    check_pixel("sodium_batch.png", 20, 20, batchColor);
    remove("sodium_batch.png");

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){11, 22, 33, 255});
    CHECK(SodiumTakeScreenshot(SCREENSHOT_FILE));
    SodiumEndDrawing();
    const unsigned char background[3] = {11, 22, 33};
    check_pixel(SCREENSHOT_FILE, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, background);
    remove(SCREENSHOT_FILE);

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumDrawRectangleGradientVertical(0.0f, 0.0f, 64.0f, 64.0f,
                                        (SodiumColor){255, 0, 0, 255},
                                        (SodiumColor){0, 0, 255, 255});
    SodiumDrawRectangleGradientHorizontal(64.0f, 0.0f, 64.0f, 64.0f,
                                          (SodiumColor){0, 255, 0, 255},
                                          (SodiumColor){0, 0, 255, 255});
    CHECK(SodiumTakeScreenshot(SCREENSHOT_FILE));
    SodiumEndDrawing();
    check_pixel_channel(SCREENSHOT_FILE, 32, 1, 0, 2);
    check_pixel_channel(SCREENSHOT_FILE, 32, 62, 2, 0);
    check_pixel_channel(SCREENSHOT_FILE, 65, 32, 1, 2);
    check_pixel_channel(SCREENSHOT_FILE, 126, 32, 2, 1);
    remove(SCREENSHOT_FILE);

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    const SodiumCamera3D depthCamera = {
        {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
        SODIUM_PROJECTION_PERSPECTIVE};
    SodiumBeginMode3D(depthCamera);
    SodiumDrawBillboard(depthCamera, (SodiumTexture){0}, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                        (SodiumColor){240, 40, 40, 255});
    SodiumDrawBillboard(depthCamera, (SodiumTexture){0}, (SodiumVec3){0.0f, 0.0f, -2.0f}, 3.0f,
                        (SodiumColor){40, 240, 40, 255});
    SodiumEndMode3D();
    CHECK(SodiumTakeScreenshot("sodium_depth.png"));
    SodiumEndDrawing();
    const unsigned char frontColor[3] = {240, 40, 40};
    check_pixel("sodium_depth.png", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, frontColor);
    remove("sodium_depth.png");

    /* a custom clip range must keep the same depth ordering for the near object */
    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumBeginMode3DEx(depthCamera, 1.0f, 6.0f);
    SodiumDrawBillboard(depthCamera, (SodiumTexture){0}, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                        (SodiumColor){240, 40, 40, 255});
    SodiumDrawBillboard(depthCamera, (SodiumTexture){0}, (SodiumVec3){0.0f, 0.0f, -2.0f}, 3.0f,
                        (SodiumColor){40, 240, 40, 255});
    SodiumEndMode3D();
    CHECK(SodiumTakeScreenshot("sodium_depth_ex.png"));
    SodiumEndDrawing();
    check_pixel("sodium_depth_ex.png", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, frontColor);
    remove("sodium_depth_ex.png");

#ifndef SODIUM_NO_SHADERC
    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumBeginShaderMode(extraShader);
    SodiumDrawRectangle(0.0f, 0.0f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT,
                        (SodiumColor){255, 255, 255, 255});
    SodiumEndShaderMode();
    CHECK(SodiumTakeScreenshot("sodium_extra.png"));
    SodiumEndDrawing();
    check_pixel("sodium_extra.png", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, extraPixels);
    remove("sodium_extra.png");
#endif

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumDrawTexture(depthTexture, 0.0f, 0.0f, (SodiumColor){255, 255, 255, 255});
    CHECK(SodiumTakeScreenshot("sodium_depthtex.png"));
    SodiumEndDrawing();
    const unsigned char clearedDepth[3] = {255, 0, 0};
    check_pixel("sodium_depthtex.png", 1, 1, clearedDepth);
    remove("sodium_depthtex.png");

#ifndef SODIUM_NO_SHADERC
    CHECK(SodiumSetShaderTexture(extraShader, 1, depthTexture));
    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumBeginShaderMode(extraShader);
    SodiumDrawRectangle(0.0f, 0.0f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT,
                        (SodiumColor){255, 255, 255, 255});
    SodiumEndShaderMode();
    CHECK(SodiumTakeScreenshot("sodium_depthset.png"));
    SodiumEndDrawing();
    check_pixel("sodium_depthset.png", 1, 1, clearedDepth);
    remove("sodium_depthset.png");
#endif

    {
        FILE* instanceObj = fopen("sodium_test_instances.obj", "wb");
        if (instanceObj != NULL) {
            fputs("v -0.25 -0.25 0\nv 0.25 -0.25 0\nv 0 0.25 0\nvn 0 0 1\n"
                  "f 1//1 2//1 3//1\n",
                  instanceObj);
            fclose(instanceObj);
            const SodiumModel instanceModel = SodiumLoadModel("sodium_test_instances.obj");
            remove("sodium_test_instances.obj");
            CHECK(instanceModel.id != 0);
            CHECK(SodiumGetModelMeshCount(instanceModel) == 1);
            const SodiumCamera3D instanceCamera = {
                {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 2.0f,
                SODIUM_PROJECTION_ORTHOGRAPHIC};
            SodiumInstance3D instanceList[2];
            memset(instanceList, 0, sizeof instanceList);
            instanceList[0].position = (SodiumVec3){-0.5f, 0.0f, 0.0f};
            instanceList[0].scale = 1.0f;
            instanceList[0].tint = (SodiumColor){240, 40, 40, 255};
            instanceList[1].position = (SodiumVec3){0.5f, 0.0f, 0.0f};
            instanceList[1].scale = 1.0f;
            instanceList[1].tint = (SodiumColor){240, 40, 40, 255};
            SodiumInstance3D many[600];
            memset(many, 0, sizeof many);
            for (int index = 0; index < 600; index++) {
                many[index].position = (SodiumVec3){0.0f, 100.0f, 0.0f};
                many[index].scale = 1.0f;
                many[index].tint = (SodiumColor){240, 40, 40, 255};
            }
            CHECK(SodiumSetLightEnabled3D(0));
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(instanceCamera);
            SodiumDrawModelInstanced(instanceModel, NULL, 2);
            SodiumDrawModelInstanced(instanceModel, instanceList, 0);
            SodiumDrawModelInstanced(instanceModel, many, 600);
            SodiumDrawModelInstanced(instanceModel, instanceList, 2);
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_instances.png"));
            SodiumEndDrawing();
            CHECK(SodiumGetDrawCallCount() > 0);
            check_pixel("sodium_instances.png", 200, 240, extraPixels);
            check_pixel("sodium_instances.png", 440, 240, extraPixels);
            const unsigned char black[3] = {0, 0, 0};
            check_pixel("sodium_instances.png", 320, 240, black);
            remove("sodium_instances.png");
            CHECK(SodiumSetLightEnabled3D(1));
            SodiumUnloadModel(instanceModel);
        }
    }

    CHECK(SodiumSetLightEnabled3D(0));
    CHECK(!SodiumIsLightEnabled3D());
    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){0, 0, 0, 255});
    SodiumBeginMode3D(depthCamera);
    SodiumDrawCube((SodiumVec3){0.0f, 0.0f, 0.0f}, 2.0f, 2.0f, 2.0f,
                   (SodiumColor){240, 40, 40, 255});
    SodiumEndMode3D();
    CHECK(SodiumTakeScreenshot("sodium_unlit.png"));
    SodiumEndDrawing();
    check_pixel("sodium_unlit.png", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, frontColor);
    remove("sodium_unlit.png");
    CHECK(SodiumSetLightEnabled3D(1));
    CHECK(SodiumIsLightEnabled3D());
    SodiumResetLight3D();

    if (SodiumIsMeshShaderSupported()) {
#ifndef SODIUM_NO_SHADERC
        const SodiumShader meshShader = SodiumLoadMeshShader(kMeshShaderCode, kMeshFragmentCode);
        CHECK(meshShader.id != 0);
        CHECK(SodiumLoadMeshShader(kMeshShaderCode, NULL).id == 0);
        SodiumSetShaderValue(meshShader, 0, 1.0f, 0.0f, 0.0f, 0.0f);
        const SodiumCamera3D meshCamera = {
            {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
            SODIUM_PROJECTION_PERSPECTIVE};
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginMode3D(meshCamera);
        SodiumDrawMeshShaderTasks((SodiumShader){0}, (SodiumTexture){0}, 1, 1, 1);
        SodiumDrawMeshShaderTasks(meshShader, (SodiumTexture){0}, 0, 1, 1);
        SodiumDrawMeshShaderTasks(meshShader, (SodiumTexture){0}, 1, 1, 1);
        SodiumEndMode3D();
        CHECK(SodiumTakeScreenshot("sodium_mesh.png"));
        SodiumEndDrawing();
        const unsigned char meshColor[3] = {255, 0, 0};
        check_pixel("sodium_mesh.png", 320, 240, meshColor);
        remove("sodium_mesh.png");
        SodiumUnloadShader(meshShader);
#else
        CHECK(SodiumLoadMeshShader(NULL, NULL).id == 0);
#endif
    } else {
        CHECK(SodiumLoadMeshShader(NULL, NULL).id == 0);
    }

    {
        FILE* stateObj = fopen("sodium_test_states.obj", "wb");
        if (stateObj != NULL) {
            fputs("v -0.25 -0.25 0\nv 0.25 -0.25 0\nv 0 0.25 0\nvn 0 0 1\n"
                  "f 1//1 2//1 3//1\n",
                  stateObj);
            fclose(stateObj);
            const SodiumModel stateModel = SodiumLoadModel("sodium_test_states.obj");
            remove("sodium_test_states.obj");
            CHECK(stateModel.id != 0);
            const SodiumCamera3D stateCamera = {
                {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f,
                SODIUM_PROJECTION_PERSPECTIVE};
            const SodiumColor stateRed = {240, 40, 40, 255};
            const SodiumColor stateGreen = {40, 240, 40, 255};
            CHECK(SodiumSetLightEnabled3D(0));

            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumSetCullMode3D(SODIUM_CULL_NONE);
            SodiumDrawModelEx(stateModel, (SodiumVec3){-0.7f, 0.0f, 0.0f},
                              (SodiumVec3){0.0f, 1.0f, 0.0f}, 180.0f, 1.0f, stateRed);
            SodiumSetCullMode3D(SODIUM_CULL_BACK);
            SodiumDrawModelEx(stateModel, (SodiumVec3){0.7f, 0.0f, 0.0f},
                              (SodiumVec3){0.0f, 1.0f, 0.0f}, 180.0f, 1.0f, stateRed);
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_cull.png"));
            SodiumEndDrawing();
            const unsigned char black[3] = {0, 0, 0};
            check_pixel("sodium_cull.png", 240, 240, (const unsigned char*)&stateRed);
            check_pixel("sodium_cull.png", 400, 240, black);
            remove("sodium_cull.png");

            SodiumSetCullMode3D(SODIUM_CULL_NONE);
            SodiumSetDepthTest3D(1);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, 0.5f}, 1.0f, stateRed);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, -0.5f}, 1.0f, stateGreen);
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_depth_test.png"));
            SodiumEndDrawing();
            check_pixel("sodium_depth_test.png", 320, 240, (const unsigned char*)&stateRed);
            remove("sodium_depth_test.png");

            SodiumSetDepthTest3D(0);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, 0.5f}, 1.0f, stateRed);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, -0.5f}, 1.0f, stateGreen);
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_depth_off.png"));
            SodiumEndDrawing();
            check_pixel("sodium_depth_off.png", 320, 240, (const unsigned char*)&stateGreen);
            remove("sodium_depth_off.png");

            SodiumSetBlendMode3D(SODIUM_BLEND_NONE);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 240, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                            (SodiumColor){240, 40, 40, 128});
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_blend_none.png"));
            SodiumEndDrawing();
            check_pixel("sodium_blend_none.png", 320, 240, (const unsigned char*)&stateRed);
            remove("sodium_blend_none.png");

            SodiumSetBlendMode3D(SODIUM_BLEND_ADDITIVE);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 240, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                            (SodiumColor){240, 40, 40, 128});
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_blend_add.png"));
            SodiumEndDrawing();
            remove("sodium_blend_add.png");

            SodiumSetBlendMode3D(SODIUM_BLEND_MULTIPLY);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 240, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumDrawModel(stateModel, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                            (SodiumColor){240, 40, 40, 128});
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_blend_mul.png"));
            SodiumEndDrawing();
            remove("sodium_blend_mul.png");
            SodiumSetBlendMode3D(SODIUM_BLEND_ALPHA);

#ifndef SODIUM_NO_SHADERC
            const SodiumShader customShader =
                SodiumLoadShader3D(kCustomVertexFragment3D, kCustomVertexShader3D);
            CHECK(customShader.id != 0);
            SodiumSetDepthTest3D(1);
            SodiumBeginDrawing();
            SodiumClearBackground((SodiumColor){0, 0, 0, 255});
            SodiumBeginMode3D(stateCamera);
            SodiumBeginShaderMode3D(customShader);
            SodiumDrawModel(stateModel, (SodiumVec3){0.7f, 0.0f, 0.0f}, 1.0f, stateRed);
            SodiumEndShaderMode3D();
            SodiumEndMode3D();
            CHECK(SodiumTakeScreenshot("sodium_custom_vertex.png"));
            SodiumEndDrawing();
            const unsigned char customRed[3] = {255, 0, 0};
            check_pixel("sodium_custom_vertex.png", 400, 240, customRed);
            remove("sodium_custom_vertex.png");
            SodiumUnloadShader(customShader);
#endif

            SodiumResetRenderState3D();
            CHECK(SodiumSetLightEnabled3D(1));
            SodiumUnloadModel(stateModel);
        }
    }

    {
        const SodiumRenderTarget passTarget = SodiumLoadRenderTargetDepth(64, 64);
        CHECK(passTarget.id != 0);
        const SodiumColor passBlue = {0, 0, 240, 255};
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(passTarget);
        SodiumClearBackground(passBlue);
        SodiumEndRenderTarget();
        SodiumPassOptions loadOptions;
        loadOptions.clearColor = 0;
        loadOptions.color = (SodiumColor){0, 0, 0, 255};
        loadOptions.clearDepth = 0;
        loadOptions.depth = 1.0f;
        SodiumBeginRenderTargetEx(passTarget, loadOptions);
        SodiumEndRenderTarget();
        const SodiumTexture passTexture = SodiumRenderTargetTexture(passTarget);
        SodiumDrawTextureEx(passTexture, (SodiumRectangle){0.0f, 0.0f, 64.0f, 64.0f},
                            (SodiumRectangle){0.0f, 0.0f, (float)WINDOW_WIDTH,
                                              (float)WINDOW_HEIGHT},
                            (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0,
                            (SodiumColor){255, 255, 255, 255});
        CHECK(SodiumTakeScreenshot("sodium_pass_load.png"));
        SodiumEndDrawing();
        check_pixel("sodium_pass_load.png", 320, 240, (const unsigned char*)&passBlue);
        remove("sodium_pass_load.png");
        SodiumImage passRead = SodiumLoadImageFromTexture(passTexture);
        CHECK(passRead.pixels != NULL);
        CHECK(passRead.width == 64);
        CHECK(passRead.height == 64);
        const unsigned char* passCenter =
            passRead.pixels + ((size_t)(passRead.height / 2) * passRead.width +
                               passRead.width / 2) * 4u;
        CHECK(passCenter[0] == 0);
        CHECK(passCenter[1] == 0);
        CHECK(passCenter[2] == 240);
        CHECK(passCenter[3] == 255);
        SodiumUnloadImage(&passRead);
        SodiumUnloadRenderTarget(passTarget);
    }

    {
        SodiumRenderTargetDesc invalidDesc;
        invalidDesc.width = 0;
        invalidDesc.height = 64;
        invalidDesc.format = SODIUM_TARGET_RGBA16F;
        invalidDesc.colorCount = 1;
        CHECK(SodiumLoadRenderTargetEx(&invalidDesc).id == 0);
        invalidDesc.width = 64;
        invalidDesc.colorCount = 3;
        CHECK(SodiumLoadRenderTargetEx(&invalidDesc).id == 0);
        invalidDesc.colorCount = 2;
        invalidDesc.format = SODIUM_TARGET_RGBA8;
        CHECK(SodiumLoadRenderTargetEx(&invalidDesc).id == 0);
        invalidDesc.format = SODIUM_TARGET_R32F;
        CHECK(SodiumLoadRenderTargetEx(&invalidDesc).id == 0);
        CHECK(SodiumLoadRenderTargetEx(NULL).id == 0);

        SodiumRenderTargetDesc floatDesc;
        floatDesc.width = 64;
        floatDesc.height = 64;
        floatDesc.format = SODIUM_TARGET_RGBA16F;
        floatDesc.colorCount = 1;
        const SodiumRenderTarget floatTarget = SodiumLoadRenderTargetEx(&floatDesc);
        CHECK(floatTarget.id != 0);
        CHECK(SodiumRenderTargetColorCount(floatTarget) == 1);
        CHECK(SodiumRenderTargetColorTexture(floatTarget, 0).id == floatTarget.id);
        CHECK(SodiumRenderTargetColorTexture(floatTarget, 1).id == 0);
        SodiumUnloadRenderTarget(floatTarget);

        floatDesc.format = SODIUM_TARGET_RGBA16F;
        floatDesc.colorCount = 2;
        const SodiumRenderTarget mrtTarget = SodiumLoadRenderTargetEx(&floatDesc);
        CHECK(mrtTarget.id != 0);
        CHECK(SodiumResizeRenderTarget(mrtTarget, 32, 32));
        CHECK(SodiumRenderTargetColorCount(mrtTarget) == 2);
        const SodiumTexture mrtColor0 = SodiumRenderTargetColorTexture(mrtTarget, 0);
        const SodiumTexture mrtColor1 = SodiumRenderTargetColorTexture(mrtTarget, 1);
        CHECK(mrtColor0.id != 0);
        CHECK(mrtColor1.id != 0);
        CHECK(SodiumRenderTargetColorTexture(mrtTarget, 2).id == 0);
#ifndef SODIUM_NO_SHADERC
        const SodiumShader mrtShader = SodiumLoadShader(kMrtFragment, NULL);
        CHECK(mrtShader.id != 0);
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(mrtTarget);
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginShaderMode(mrtShader);
        SodiumDrawRectangle(0.0f, 0.0f, 64.0f, 64.0f, (SodiumColor){255, 255, 255, 255});
        SodiumEndShaderMode();
        SodiumEndRenderTarget();
        SodiumDrawTextureEx(mrtColor0, (SodiumRectangle){0.0f, 0.0f, 64.0f, 64.0f},
                            (SodiumRectangle){0.0f, 0.0f, (float)WINDOW_WIDTH / 2.0f,
                                              (float)WINDOW_HEIGHT},
                            (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0,
                            (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureEx(mrtColor1, (SodiumRectangle){0.0f, 0.0f, 64.0f, 64.0f},
                            (SodiumRectangle){(float)WINDOW_WIDTH / 2.0f, 0.0f,
                                              (float)WINDOW_WIDTH / 2.0f,
                                              (float)WINDOW_HEIGHT},
                            (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0,
                            (SodiumColor){255, 255, 255, 255});
        CHECK(SodiumTakeScreenshot("sodium_mrt.png"));
        SodiumEndDrawing();
        const unsigned char mrtRed[3] = {255, 0, 0};
        const unsigned char mrtGreen[3] = {0, 255, 0};
        check_pixel("sodium_mrt.png", WINDOW_WIDTH / 4, WINDOW_HEIGHT / 2, mrtRed);
        check_pixel("sodium_mrt.png", WINDOW_WIDTH * 3 / 4, WINDOW_HEIGHT / 2, mrtGreen);
        remove("sodium_mrt.png");
        SodiumImage mrtRead0 = SodiumLoadImageFromTexture(mrtColor0);
        SodiumImage mrtRead1 = SodiumLoadImageFromTexture(mrtColor1);
        CHECK(mrtRead0.pixels != NULL);
        CHECK(mrtRead1.pixels != NULL);
        CHECK(mrtRead0.width == 32);
        CHECK(mrtRead0.height == 32);
        const size_t mrtCenter =
            ((size_t)(mrtRead0.height / 2) * mrtRead0.width + mrtRead0.width / 2) * 4u;
        CHECK(mrtRead0.pixels[mrtCenter + 0u] == 255);
        CHECK(mrtRead0.pixels[mrtCenter + 1u] == 0);
        CHECK(mrtRead0.pixels[mrtCenter + 2u] == 0);
        CHECK(mrtRead0.pixels[mrtCenter + 3u] == 255);
        CHECK(mrtRead1.pixels[mrtCenter + 0u] == 0);
        CHECK(mrtRead1.pixels[mrtCenter + 1u] == 255);
        CHECK(mrtRead1.pixels[mrtCenter + 2u] == 0);
        CHECK(mrtRead1.pixels[mrtCenter + 3u] == 255);
        SodiumUnloadImage(&mrtRead0);
        SodiumUnloadImage(&mrtRead1);
        SodiumUnloadShader(mrtShader);
#endif
        SodiumUnloadRenderTarget(mrtTarget);

        floatDesc.format = SODIUM_TARGET_R32F;
        floatDesc.colorCount = 1;
        const SodiumRenderTarget r32Target = SodiumLoadRenderTargetEx(&floatDesc);
        CHECK(r32Target.id != 0);
        CHECK(SodiumRenderTargetColorCount(r32Target) == 1);
        const SodiumTexture r32Texture = SodiumRenderTargetColorTexture(r32Target, 0);
        CHECK(SodiumSetTextureFilter(r32Texture, SODIUM_TEXTURE_FILTER_LINEAR) == 0);
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumBeginRenderTarget(r32Target);
        SodiumClearBackground((SodiumColor){0, 0, 0, 255});
        SodiumDrawRectangle(0.0f, 0.0f, 64.0f, 64.0f, (SodiumColor){240, 40, 40, 255});
        SodiumEndRenderTarget();
        SodiumDrawTextureEx(r32Texture, (SodiumRectangle){0.0f, 0.0f, 64.0f, 64.0f},
                            (SodiumRectangle){0.0f, 0.0f, (float)WINDOW_WIDTH,
                                              (float)WINDOW_HEIGHT},
                            (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0,
                            (SodiumColor){255, 255, 255, 255});
        CHECK(SodiumTakeScreenshot("sodium_r32.png"));
        SodiumEndDrawing();
        const unsigned char r32Red[3] = {240, 0, 0};
        check_pixel("sodium_r32.png", 320, 240, r32Red);
        remove("sodium_r32.png");
        SodiumImage r32Read = SodiumLoadImageFromTexture(r32Texture);
        CHECK(r32Read.pixels != NULL);
        CHECK(r32Read.width == 64);
        CHECK(r32Read.height == 64);
        const size_t r32Center =
            ((size_t)(r32Read.height / 2) * r32Read.width + r32Read.width / 2) * 4u;
        CHECK(r32Read.pixels[r32Center + 0u] == 240);
        CHECK(r32Read.pixels[r32Center + 1u] == 0);
        CHECK(r32Read.pixels[r32Center + 2u] == 0);
        CHECK(r32Read.pixels[r32Center + 3u] == 255);
        SodiumUnloadImage(&r32Read);
        SodiumUnloadRenderTarget(r32Target);
    }

    if (model.id != 0) {
        SodiumUnloadModel(model);
    }
    if (gltfModel.id != 0) {
        SodiumUnloadModel(gltfModel);
    }
    if (skinnedModel.id != 0) {
        SodiumUnloadModel(skinnedModel);
    }
    if (cesiumModel.id != 0) {
        SodiumUnloadModel(cesiumModel);
    }
    if (morphModel.id != 0) {
        SodiumUnloadModel(morphModel);
    }
    if (proceduralModel.id != 0) {
        SodiumUnloadModel(proceduralModel);
    }
    SodiumUnloadShader(extraShader);
    SodiumUnloadTexture(extraTexture);
    SodiumUnloadRenderTarget(depthTarget);
    if (modelAnimation.id != 0) {
        SodiumUnloadModelAnimation(modelAnimation);
    }
    SodiumUnloadShader(shader3D);
    if (shader.id != 0) {
        SodiumUnloadShader(shader);
    }
    SodiumUnloadRenderTarget(target);
    SodiumUnloadTexture(texture);
    SodiumUnloadTexture(spriteSheet);
    if (font.id != 0) {
        SodiumUnloadFont(font);
    }
    if (codepointFont.id != 0) {
        SodiumUnloadFont(codepointFont);
    }
    SodiumDisableCursor();
    CHECK(SodiumIsCursorHidden());
    SodiumCloseWindow();

    SodiumContext* previous = SodiumGetCurrentContext();
    SodiumContext* context = SodiumCreateContext();
    CHECK(context != NULL);
    if (context != NULL) {
        SodiumSetCurrentContext(context);
        CHECK(SodiumInitWindow(160, 120, "sodium test context"));
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){40, 20, 10, 255});
        SodiumDrawRectangle(20.0f, 20.0f, 80.0f, 40.0f, (SodiumColor){200, 120, 60, 255});
        SodiumEndDrawing();
        SodiumDestroyContext(context);
        CHECK(SodiumGetCurrentContext() != context);
    }
    SodiumSetCurrentContext(previous);
    CHECK(SodiumGetCurrentContext() == previous);
    return test_finish("graphics");
}
