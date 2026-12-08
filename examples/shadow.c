#include <sodium.h>

#include "common.h"
#include "shadow.h"

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1100
#define WINDOW_HEIGHT 720
#define SHADOW_SIZE 1024
#define SHADOW_EXTENT 9.0f
/* tight clip range around the light distance keeps depth values spread out */
#define SHADOW_NEAR 1.0f
#define SHADOW_FAR 40.0f
#define SCREENSHOT_DELAY 20
#define MODEL_COUNT 3

static const SodiumColor kBackground = {12, 14, 20, 255};
static const SodiumColor kHint = {150, 158, 175, 255};
static const SodiumColor kWhite = {255, 255, 255, 255};
static const SodiumColor kCube = {220, 130, 70, 255};
static const SodiumColor kSphere = {90, 170, 230, 255};
static const SodiumVec3 kLightPosition = {-9.0f, 4.5f, -3.0f};
static const SodiumVec3 kLightTarget = {0.0f, 0.0f, 0.0f};

static void draw_scene(const SodiumModel* models) {
    SodiumDrawModel(models[0], (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, kWhite);
    SodiumDrawModel(models[1], (SodiumVec3){-2.4f, 0.6f, 0.0f}, 1.2f, kCube);
    SodiumDrawModel(models[1], (SodiumVec3){2.2f, 0.5f, -1.8f}, 1.0f, kWhite);
    SodiumDrawModelEx(models[1], (SodiumVec3){0.6f, 1.4f, 2.0f},
                      (SodiumVec3){0.0f, 1.0f, 0.0f}, 32.0f, 0.8f, kCube);
    SodiumDrawModel(models[2], (SodiumVec3){-0.8f, 0.75f, 2.4f}, 0.75f, kSphere);
}

int main(int argc, char** argv) {
    const char* screenshotPath = argc > 1 ? argv[1] : NULL;
    if (screenshotPath != NULL) {
        remove(screenshotPath);
    }

    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium shadow mapping")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    SodiumSetTargetFPS(60);

    SodiumMesh planeMesh = SodiumGenMeshPlane(20.0f, 20.0f, 1, 1);
    SodiumMesh cubeMesh = SodiumGenMeshCube(1.0f, 1.0f, 1.0f);
    SodiumMesh sphereMesh = SodiumGenMeshSphere(0.75f, 12, 24);
    const SodiumModel models[MODEL_COUNT] = {
        SodiumLoadModelFromMesh(planeMesh),
        SodiumLoadModelFromMesh(cubeMesh),
        SodiumLoadModelFromMesh(sphereMesh),
    };
    for (int index = 0; index < MODEL_COUNT; index++) {
        if (models[index].id == 0) {
            fprintf(stderr, "model %d failed: %s\n", index, SodiumGetLastError());
        }
    }

    SodiumTexture checker = {0};
    const char* checkerPath = find_asset("checker.png");
    if (checkerPath != NULL) {
        checker = SodiumLoadTexture(checkerPath);
        if (checker.id != 0 && models[0].id != 0) {
            SodiumMaterial material = SodiumGetModelMaterial(models[0], 0);
            material.texture = checker;
            SodiumSetModelMaterial(models[0], 0, material);
        }
    }

    ExampleShadowMap shadow;
    if (!example_shadow_create(&shadow, SHADOW_SIZE, kLightPosition, kLightTarget,
                               SHADOW_EXTENT, SHADOW_NEAR, SHADOW_FAR)) {
        fprintf(stderr, "shadow map failed: %s\n", SodiumGetLastError());
    }

    SodiumSetLightDirection3D(SodiumVec3Normalize(
        SodiumVec3Subtract(kLightTarget, kLightPosition)));
    SodiumSetLightAmbient3D(0.25f);

    int frame = 0;
    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float time = (float)SodiumGetTime();
        const float orbit = time * 0.18f;
        SodiumCamera3D camera;
        camera.position = (SodiumVec3){cosf(orbit) * 10.0f, 5.5f, sinf(orbit) * 10.0f};
        camera.target = (SodiumVec3){0.0f, 0.8f, 0.0f};
        camera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
        camera.fovy = 45.0f;
        camera.projection = SODIUM_PROJECTION_PERSPECTIVE;

        SodiumBeginDrawing();
        SodiumClearBackground(kBackground);

        if (shadow.shader.id != 0) {
            example_shadow_begin(&shadow);
            draw_scene(models);
            example_shadow_end();
        }

        SodiumBeginMode3D(camera);
        if (shadow.shader.id != 0) {
            example_shadow_bind(&shadow);
            example_shadow_unbind();
            example_shadow_bind(&shadow);
        }
        draw_scene(models);
        if (shadow.shader.id != 0) {
            example_shadow_unbind();
        }
        SodiumEndMode3D();

        SodiumDrawText("shadow mapping: depth pass, PCF, bias", 24.0f, 20.0f, 18.0f, kHint);
        SodiumDrawText("esc closes, s saves shadow.png", 24.0f, 46.0f, 12.0f, kHint);
        if (SodiumIsKeyPressed(SODIUM_KEY_S) ||
            (screenshotPath != NULL && frame == SCREENSHOT_DELAY)) {
            if (!SodiumTakeScreenshot(screenshotPath != NULL ? screenshotPath : "shadow.png")) {
                fprintf(stderr, "screenshot failed: %s\n", SodiumGetLastError());
            }
        }
        SodiumEndDrawing();

        if (screenshotPath != NULL && SodiumFileExists(screenshotPath)) {
            break;
        }
        frame++;
    }

    if (shadow.shader.id != 0) {
        example_shadow_destroy(&shadow);
    }
    for (int index = 0; index < MODEL_COUNT; index++) {
        SodiumUnloadModel(models[index]);
    }
    if (checker.id != 0) {
        SodiumUnloadTexture(checker);
    }
    SodiumCloseWindow();
    return 0;
}
