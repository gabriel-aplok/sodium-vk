#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 900
#define WINDOW_HEIGHT 700
#define CAMERA_DISTANCE 4.5f
#define CAMERA_HEIGHT 1.6f
#define SCREENSHOT_FILE "skinned.png"

static const char* find_asset(const char* name) {
    static char path[512];
    static const char* prefixes[] = {"examples/assets/", "../examples/assets/",
                                     "../../../../examples/assets/", "assets/"};
    for (int index = 0; index < 4; index++) {
        snprintf(path, sizeof path, "%s%s", prefixes[index], name);
        FILE* file = fopen(path, "rb");
        if (file != NULL) {
            fclose(file);
            return path;
        }
    }
    return NULL;
}

int main(int argc, char** argv) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium skinned")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    const char* path = argc > 1 ? argv[1] : find_asset("skinned.gltf");
    if (path == NULL) {
        fprintf(stderr, "cannot find skinned.gltf\n");
        SodiumCloseWindow();
        return 1;
    }
    const SodiumModel model = SodiumLoadModel(path);
    if (model.id == 0) {
        fprintf(stderr, "model failed: %s\n", SodiumGetLastError());
        SodiumCloseWindow();
        return 1;
    }
    const int animationCount = SodiumGetModelAnimationCount(model);
    const float animationLength =
        animationCount > 0 ? SodiumGetModelClipLength(model, 0) : 0.0f;

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (animationLength > 0.0f) {
            const float time = fmodf((float)SodiumGetTime(), animationLength);
            SodiumUpdateModelAnimation(model, 0, time);
        }
        SodiumCamera3D camera;
        camera.position = (SodiumVec3){0.5f, CAMERA_HEIGHT, CAMERA_DISTANCE};
        camera.target = (SodiumVec3){0.0f, 1.0f, 0.0f};
        camera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
        camera.fovy = 45.0f;
        camera.projection = SODIUM_PROJECTION_PERSPECTIVE;

        SodiumBeginDrawing();
        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumClearBackground((SodiumColor){12, 14, 20, 255});

        SodiumBeginMode3D(camera);
        SodiumDrawGrid(10, 0.5f);
        SodiumDrawModel(model, (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f,
                        (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();

        SodiumDrawText("skinned glTF model", 32.0f, 24.0f, 24.0f,
                       (SodiumColor){230, 235, 245, 255});
        char line[128];
        snprintf(line, sizeof line, "meshes %d  skins %d  joints %d  animations %d",
                 SodiumGetModelMeshCount(model), SodiumGetModelSkinCount(model),
                 SodiumGetModelJointCount(model, 0), animationCount);
        SodiumDrawText(line, 32.0f, 60.0f, 12.0f, (SodiumColor){150, 158, 175, 255});
        SodiumDrawText("s saves skinned.png", 32.0f, 80.0f, 12.0f,
                       (SodiumColor){150, 158, 175, 255});

        SodiumEndDrawing();
    }

    SodiumUnloadModel(model);
    SodiumCloseWindow();
    return 0;
}
