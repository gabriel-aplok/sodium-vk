#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define CAMERA_DISTANCE 6.5f
#define CAMERA_HEIGHT 3.0f
#define ORBIT_SPEED 0.4f
#define DEGREES_TO_RADIANS (3.14159265358979f / 180.0f)
#define SCREENSHOT_FILE "gltf.png"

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
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium gltf")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    const char* path = argc > 1 ? argv[1] : find_asset("model.gltf");
    if (path == NULL) {
        fprintf(stderr, "cannot find model.gltf\n");
        SodiumCloseWindow();
        return 1;
    }
    const SodiumModel model = SodiumLoadModel(path);
    if (model.id == 0) {
        fprintf(stderr, "model failed: %s\n", SodiumGetLastError());
        SodiumCloseWindow();
        return 1;
    }

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float time = (float)SodiumGetTime();
        const float orbit = time * ORBIT_SPEED;
        SodiumCamera3D camera;
        camera.position = (SodiumVec3){cosf(orbit) * CAMERA_DISTANCE, CAMERA_HEIGHT,
                                       sinf(orbit) * CAMERA_DISTANCE};
        camera.target = (SodiumVec3){0.0f, 0.5f, 0.0f};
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
        SodiumDrawModelEx(model, (SodiumVec3){0.0f, 0.5f, 0.0f}, (SodiumVec3){0.0f, 1.0f, 0.0f},
                          time * 20.0f, 1.0f, (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();

        SodiumDrawText("glTF model", 32.0f, 24.0f, 24.0f, (SodiumColor){230, 235, 245, 255});
        char line[96];
        snprintf(line, sizeof line, "meshes %d   s saves gltf.png   esc quits",
                 SodiumGetModelMeshCount(model));
        SodiumDrawText(line, 32.0f, 60.0f, 12.0f, (SodiumColor){150, 158, 175, 255});

        SodiumEndDrawing();
    }

    SodiumUnloadModel(model);
    SodiumCloseWindow();
    return 0;
}
