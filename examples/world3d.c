#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1100
#define WINDOW_HEIGHT 720
#define WINDOW_TITLE "sodium 3d"
#define CAMERA_DISTANCE 7.0f
#define CAMERA_MIN_DISTANCE 3.0f
#define CAMERA_MAX_DISTANCE 14.0f
#define CAMERA_HEIGHT 3.0f
#define CAMERA_TARGET_Y 0.5f
#define ORBIT_SPEED 0.35f
#define TURN_SPEED 90.0f
#define HEIGHT_SPEED 2.0f
#define FIELD_OF_VIEW 45.0f
#define ORTHO_HEIGHT 12.0f
#define GRID_SLICES 10
#define GRID_SPACING 1.0f
#define DEGREES_TO_RADIANS (3.14159265358979f / 180.0f)
#define SCREENSHOT_FILE "world3d.png"

static const SodiumColor kBackground = {12, 14, 20, 255};
static const SodiumColor kTitle = {230, 235, 245, 255};
static const SodiumColor kHint = {150, 158, 175, 255};
static const SodiumColor kCube = {220, 130, 70, 255};
static const SodiumColor kSphere = {90, 170, 230, 255};
static const SodiumColor kLine = {240, 210, 90, 255};
static const SodiumColor kSecondCube = {110, 200, 130, 255};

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

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE)) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    float angle = 0.0f;
    float height = CAMERA_HEIGHT;
    float distance = CAMERA_DISTANCE;
    int orthographic = 0;
    int spherePicked = 0;

    SodiumTexture texture;
    texture.id = 0;
    const char* texturePath = find_asset("checker.png");
    if (texturePath != NULL) {
        texture = SodiumLoadTexture(texturePath);
        if (texture.id == 0) {
            fprintf(stderr, "texture failed: %s\n", SodiumGetLastError());
        }
    } else {
        fprintf(stderr, "cannot find checker.png\n");
    }

    SodiumModel model;
    model.id = 0;
    const char* modelPath = find_asset("model.obj");
    if (modelPath != NULL) {
        model = SodiumLoadModel(modelPath);
        if (model.id == 0) {
            fprintf(stderr, "model failed: %s\n", SodiumGetLastError());
        }
    } else {
        fprintf(stderr, "cannot find model.obj\n");
    }

    SodiumModelAnimation modelAnimation;
    modelAnimation.id = 0;
    const char* animationPath = find_asset("model.anim");
    if (animationPath != NULL && model.id != 0) {
        modelAnimation = SodiumLoadModelAnimation(animationPath, model);
        if (modelAnimation.id == 0) {
            fprintf(stderr, "animation failed: %s\n", SodiumGetLastError());
        }
    } else if (animationPath == NULL) {
        fprintf(stderr, "cannot find model.anim\n");
    }

    SodiumSetLightAmbient3D(0.3f);

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float delta = (float)SodiumGetFrameTime();
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT)) {
            angle -= TURN_SPEED * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_RIGHT)) {
            angle += TURN_SPEED * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_UP)) {
            height += HEIGHT_SPEED * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_DOWN)) {
            height -= HEIGHT_SPEED * delta;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_P)) {
            orthographic = !orthographic;
        }
        const float wheel = SodiumGetMouseWheel();
        distance -= wheel;
        if (distance < CAMERA_MIN_DISTANCE) {
            distance = CAMERA_MIN_DISTANCE;
        }
        if (distance > CAMERA_MAX_DISTANCE) {
            distance = CAMERA_MAX_DISTANCE;
        }

        const float time = (float)SodiumGetTime();
        const float orbit = angle * DEGREES_TO_RADIANS + time * ORBIT_SPEED;
        SodiumCamera3D camera;
        camera.position = (SodiumVec3){cosf(orbit) * distance, height, sinf(orbit) * distance};
        camera.target = (SodiumVec3){0.0f, CAMERA_TARGET_Y, 0.0f};
        camera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
        camera.fovy = orthographic ? ORTHO_HEIGHT : FIELD_OF_VIEW;
        camera.projection = orthographic ? SODIUM_PROJECTION_ORTHOGRAPHIC
                                         : SODIUM_PROJECTION_PERSPECTIVE;

        const SodiumVec3 sphereCenter = {1.7f, 0.8f, 0.0f};
        if (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT)) {
            const SodiumRay3D ray = SodiumGetScreenToWorldRay(SodiumGetMousePosition(), camera);
            float distance = 0.0f;
            spherePicked = SodiumRay3DSphereHit(ray, sphereCenter, 0.8f, &distance);
        }

        SodiumBeginDrawing();
        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumClearBackground(kBackground);

        SodiumBeginMode3D(camera);
        SodiumDrawGrid(GRID_SLICES, GRID_SPACING);
        const SodiumVec3 cubeCenter = {-1.7f, 0.6f, 0.0f};
        const SodiumVec3 secondCenter = {0.0f, 0.5f, -2.2f};
        SodiumDrawCube(cubeCenter, 1.2f, 1.2f, 1.2f, kCube);
        SodiumDrawSphere(sphereCenter, 0.8f, kSphere);
        SodiumDrawCube(secondCenter, 1.0f, 1.0f, 1.0f, kSecondCube);
        SodiumDrawCubeWires(secondCenter, 1.0f, 1.0f, 1.0f,
                            (SodiumColor){210, 230, 255, 255});
        SodiumDrawSphereWires(sphereCenter, 0.82f, 12, 18,
                              (SodiumColor){200, 225, 255, 255});
        SodiumDrawPoint3D((SodiumVec3){0.0f, 0.05f, 2.6f}, kLine);
        if (modelAnimation.id != 0) {
            SodiumDrawModelAnimated(model, modelAnimation, time, (SodiumVec3){-4.0f, 0.5f, -2.0f},
                                    (SodiumVec3){0.0f, 1.0f, 0.0f}, 0.0f, 0.5f,
                                    (SodiumColor){255, 255, 255, 255});
        } else {
            SodiumDrawModelEx(model, (SodiumVec3){-4.0f, 0.5f, -2.0f},
                              (SodiumVec3){0.0f, 1.0f, 0.0f}, (float)time * 40.0f, 0.5f,
                              (SodiumColor){255, 255, 255, 255});
        }
        SodiumDrawLine3D(cubeCenter, sphereCenter, kLine);
        SodiumDrawLine3D(cubeCenter, secondCenter, kLine);
        SodiumDrawPlane3D((SodiumVec3){4.2f, 1.2f, -2.8f}, (SodiumVec2){3.0f, 3.0f}, texture,
                          (SodiumColor){255, 255, 255, 255});
        SodiumDrawBillboard(camera, texture, (SodiumVec3){0.0f, 2.0f, 0.0f}, 0.8f,
                            (SodiumColor){255, 255, 255, 255});
        SodiumEndMode3D();

        SodiumDrawText("3D primitives, textures, models", 32.0f, 24.0f, 24.0f, kTitle);
        SodiumDrawText("left and right orbit   up and down change height   wheel zooms",
                       32.0f, 60.0f, 12.0f, kHint);
        SodiumDrawText("p toggles projection   s saves world3d.png   esc quits", 32.0f, 80.0f,
                       12.0f, kHint);
        SodiumDrawText(spherePicked ? "sphere picked" : "click the sphere to pick it", 32.0f,
                       100.0f, 12.0f, spherePicked ? kLine : kHint);

        SodiumEndDrawing();
    }

    if (texture.id != 0) {
        SodiumUnloadTexture(texture);
    }
    if (model.id != 0) {
        SodiumUnloadModel(model);
    }
    if (modelAnimation.id != 0) {
        SodiumUnloadModelAnimation(modelAnimation);
    }
    SodiumCloseWindow();
    return 0;
}
