#if defined(__ANDROID__)
#include <SDL3/SDL_main.h>
#endif

#include <sodium.h>
#include <sodium_audio.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846f
#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 540
#define ORBIT_SPEED 0.6f
#define FIELD_OF_VIEW 50.0f
#define CUBE_ROWS 12
#define CUBE_SPACING 0.85f
#define RUN_SECONDS 30.0
#define TARGET_FPS 60
#define HUD_SIZE 20.0f
#define HUD_LINE 26.0f
#define HUD_PADDING 12.0f
#define UI_SCALE_MIN 1.0f
#define UI_SCALE_MAX 3.0f
#define FRAME_SAMPLES 256
#define SOUND_ASSET "tone.wav"

static SodiumColor hue(int index) {
    const float t = (float)index / (float)(CUBE_ROWS * CUBE_ROWS);
    return SodiumColorFromHSV(t * 360.0f, 0.55f, 0.95f);
}

/* keeps the HUD inside the safe area on notched screens */
static float hud_scale(const SodiumRectangle* safe) {
    const float width = safe->width > 0.0f ? safe->width : (float)SodiumGetScreenWidth();
    const float height = (float)SodiumGetScreenHeight();
    if (width <= 0.0f || height <= 0.0f) {
        return UI_SCALE_MIN;
    }
    float scale = width / 1280.0f;
    const float tallScale = height / 720.0f;
    if (tallScale < scale) {
        scale = tallScale;
    }
    const float density = SodiumGetWindowScale();
    if (density > 1.0f) {
        scale *= density;
    }
    if (scale < UI_SCALE_MIN) {
        scale = UI_SCALE_MIN;
    }
    if (scale > UI_SCALE_MAX) {
        scale = UI_SCALE_MAX;
    }
    return scale;
}

static int compare_float(const void* left, const void* right) {
    const float a = *(const float*)left;
    const float b = *(const float*)right;
    return a < b ? -1 : (a > b ? 1 : 0);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium android")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumSetTargetFPS(TARGET_FPS);
    SodiumSetLightAmbient3D(0.35f);
    SodiumSetLightDirection3D(SodiumVec3Normalize((SodiumVec3){0.4f, 0.9f, 0.3f}));

    const int audioReady = SodiumAudioInit();
    SodiumSound sound;
    sound.id = 0;
    if (audioReady) {
        SodiumSetMasterVolume(0.5f);
        sound = SodiumLoadSound(SOUND_ASSET);
        if (sound.id != 0) {
            SodiumSetSoundVolume(sound, 0.8f);
            SodiumPlaySound(sound);
        }
    }

    SodiumMesh cubeMesh = SodiumGenMeshCube(CUBE_SPACING, CUBE_SPACING, CUBE_SPACING);
    SodiumModel cubeModel = SodiumLoadModelFromMesh(cubeMesh);
    SodiumUnloadMesh(&cubeMesh);
    if (cubeModel.id == 0) {
        fprintf(stderr, "model failed: %s\n", SodiumGetLastError());
        SodiumCloseWindow();
        return 1;
    }

    SodiumInstance3D instances[CUBE_ROWS * CUBE_ROWS];
    for (int row = 0; row < CUBE_ROWS; row++) {
        for (int column = 0; column < CUBE_ROWS; column++) {
            const int index = row * CUBE_ROWS + column;
            SodiumInstance3D* instance = &instances[index];
            instance->position = (SodiumVec3){((float)row - CUBE_ROWS * 0.5f) * CUBE_SPACING,
                                              0.0f,
                                              ((float)column - CUBE_ROWS * 0.5f) * CUBE_SPACING};
            instance->rotationAxis = (SodiumVec3){0.0f, 1.0f, 0.0f};
            instance->rotationAngle = 0.0f;
            instance->scale = 0.8f;
            instance->tint = hue(index);
        }
    }

    float frameTimes[FRAME_SAMPLES];
    int frameCount = 0;

    float angle = 0.0f;
    float cameraDistance = 11.0f;
    int resizes = 0;
    int keyboardOpen = 0;
    char typedChars[64] = {0};
    int typedCount = 0;
    const int startFrame = 0;
    (void)startFrame;
    const double start = SodiumGetTime();

    while (!SodiumWindowShouldClose()) {
        const double frameStart = SodiumGetTime();
        if (SodiumIsWindowResized()) {
            resizes++;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_K)) {
            keyboardOpen = keyboardOpen ? 0 : 1;
            if (keyboardOpen) {
                SodiumStartTextInput();
            } else {
                SodiumStopTextInput();
            }
        }
        int typed = 0;
        int incoming = 0;
        while ((incoming = SodiumGetCharPressed()) > 0) {
            if (typedCount < (int)(sizeof typedChars) - 1) {
                typedChars[typedCount++] = (char)incoming;
                typedChars[typedCount] = '\0';
            }
            typed = 1;
        }
        (void)typed;

        const int touchCount = SodiumGetTouchCount();
        if (touchCount > 0) {
            const SodiumVec2 touch = SodiumGetTouchPosition(0);
            const SodiumRectangle safe = SodiumGetWindowSafeArea();
            if (safe.width > 0.0f && safe.height > 0.0f) {
                const float relative = (touch.y - safe.y) / safe.height - 0.5f;
                cameraDistance = 11.0f + relative * 6.0f;
            }
        }

        const float delta = (float)SodiumGetFrameTime();
        angle += delta * ORBIT_SPEED * 60.0f;

        const float radians = angle * PI / 180.0f;
        SodiumCamera3D camera;
        camera.position = (SodiumVec3){sinf(radians) * cameraDistance, 5.5f,
                                       cosf(radians) * cameraDistance};
        camera.target = (SodiumVec3){0.0f, 0.0f, 0.0f};
        camera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
        camera.fovy = FIELD_OF_VIEW;
        camera.projection = SODIUM_PROJECTION_PERSPECTIVE;

        const SodiumRectangle safe = SodiumGetWindowSafeArea();
        const float scale = hud_scale(&safe);
        const int width = SodiumGetScreenWidth();
        const int height = SodiumGetScreenHeight();

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){12, 14, 20, 255});
        SodiumBeginMode3D(camera);
        SodiumDrawModelInstanced(cubeModel, instances, CUBE_ROWS * CUBE_ROWS);
        SodiumEndMode3D();

        char text[200];
        float penX = safe.x + HUD_PADDING * scale;
        float penY = safe.y + HUD_PADDING * scale;
        snprintf(text, sizeof text, "sodium android  %d fps", SodiumGetFPS());
        SodiumDrawText(text, penX, penY, HUD_SIZE * scale, (SodiumColor){235, 240, 250, 255});
        penY += HUD_LINE * scale;
        snprintf(text, sizeof text, "%dx%d  touches %d", width, height, touchCount);
        SodiumDrawText(text, penX, penY, 14.0f * scale, (SodiumColor){150, 180, 210, 255});
        penY += HUD_LINE * scale;
        snprintf(text, sizeof text, "audio %s  sound %s", audioReady ? "ok" : "fail",
                 sound.id != 0 ? "ok" : "fail");
        SodiumDrawText(text, penX, penY, 14.0f * scale, (SodiumColor){150, 210, 170, 255});
        penY += HUD_LINE * scale;
        snprintf(text, sizeof text, "kbd %s  resizes %d", SodiumIsTextInputActive() ? "on" : "off",
                 resizes);
        SodiumDrawText(text, penX, penY, 14.0f * scale, (SodiumColor){150, 180, 210, 255});
        penY += HUD_LINE * scale;
        snprintf(text, sizeof text, "typed [%s]", typedChars);
        SodiumDrawText(text, penX, penY, 14.0f * scale, (SodiumColor){220, 200, 140, 255});
        SodiumEndDrawing();

        /* keep the frame time samples, drop the first second of warmup */
        const double elapsed = SodiumGetTime() - frameStart;
        if (SodiumGetTime() - start > 1.0 && frameCount < FRAME_SAMPLES) {
            frameTimes[frameCount++] = (float)(elapsed * 1000.0);
        }
        if (SodiumGetTime() - start > RUN_SECONDS) {
            break;
        }
    }

    if (frameCount >= 2) {
        qsort(frameTimes, (size_t)frameCount, sizeof(float), compare_float);
        const float p50 = frameTimes[frameCount / 2];
        const float p99 = frameTimes[(int)((float)frameCount * 0.99f)];
        printf("frametime ms: p50 %.2f p99 %.2f samples %d\n", p50, p99, frameCount);
        fflush(stdout);
        /* logcat only shows stdout when the app writes to it directly */
        fprintf(stderr, "sodium frametime ms: p50 %.2f p99 %.2f samples %d\n", p50, p99,
                frameCount);
        fflush(stderr);
        const char* directory = SodiumGetPrefPath("sodium", "test");
        if (directory != NULL) {
            char path[512];
            snprintf(path, sizeof path, "%sframetime.txt", directory);
            FILE* file = fopen(path, "w");
            if (file != NULL) {
                fprintf(file, "p50 %.2f\np99 %.2f\nsamples %d\n", p50, p99, frameCount);
                fclose(file);
            }
        }
    }

    SodiumUnloadModel(cubeModel);
    if (sound.id != 0) {
        SodiumUnloadSound(sound);
    }
    if (audioReady) {
        SodiumAudioShutdown();
    }
    SodiumCloseWindow();
    return 0;
}
