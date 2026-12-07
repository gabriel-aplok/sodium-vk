#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 640
#define GRID_EXTENT 1200.0f
#define GRID_STEP 100.0f
#define ZOOM_MIN 0.4f
#define ZOOM_MAX 3.0f
#define ZOOM_STEP 0.12f
#define ROTATE_SPEED 90.0f
#define SCREENSHOT_FILE "camera.png"

static SodiumColor shade(unsigned char value, unsigned char alpha) {
    SodiumColor color = {value, value, (unsigned char)(value + 8), alpha};
    return color;
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium camera")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumCamera camera = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f}, {0.0f, 0.0f}, 0.0f,
                           1.0f};
    SodiumVec2 previousMouse = SodiumGetMousePosition();
    int dragging = 0;

    while (!SodiumWindowShouldClose()) {
        float delta = (float)SodiumGetFrameTime();
        if (delta > 0.05f) {
            delta = 0.05f;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        const SodiumVec2 mouse = SodiumGetMousePosition();
        if (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT)) {
            dragging = 1;
        }
        if (!SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT)) {
            dragging = 0;
        }
        if (dragging) {
            const SodiumVec2 before = SodiumScreenToWorld(camera, previousMouse);
            const SodiumVec2 after = SodiumScreenToWorld(camera, mouse);
            camera.target.x -= after.x - before.x;
            camera.target.y -= after.y - before.y;
        }
        previousMouse = mouse;

        const float pan = 420.0f * delta / camera.zoom;
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT)) {
            camera.target.x -= pan;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_RIGHT)) {
            camera.target.x += pan;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_UP)) {
            camera.target.y -= pan;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_DOWN)) {
            camera.target.y += pan;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_Q)) {
            camera.rotation -= ROTATE_SPEED * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_E)) {
            camera.rotation += ROTATE_SPEED * delta;
        }
        const float wheel = SodiumGetMouseWheel();
        if (wheel != 0.0f) {
            camera.zoom += wheel * ZOOM_STEP;
            if (camera.zoom < ZOOM_MIN) {
                camera.zoom = ZOOM_MIN;
            }
            if (camera.zoom > ZOOM_MAX) {
                camera.zoom = ZOOM_MAX;
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_R)) {
            camera.target.x = 0.0f;
            camera.target.y = 0.0f;
            camera.rotation = 0.0f;
            camera.zoom = 1.0f;
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){14, 16, 22, 255});

        SodiumBeginCamera(camera);

        for (float offset = -GRID_EXTENT; offset <= GRID_EXTENT; offset += GRID_STEP) {
            const int axis = fabsf(offset) < 0.5f;
            SodiumColor color = axis ? (SodiumColor){80, 92, 120, 255} : shade(42, 255);
            SodiumDrawLine(offset, -GRID_EXTENT, offset, GRID_EXTENT, axis ? 2.0f : 1.0f,
                           color);
            SodiumDrawLine(-GRID_EXTENT, offset, GRID_EXTENT, offset, axis ? 2.0f : 1.0f,
                           color);
        }

        const float pulse = 1.0f + 0.08f * sinf((float)SodiumGetTime() * 3.0f);
        SodiumDrawRectanglePro(-420.0f, -260.0f, 220.0f, 140.0f, (SodiumVec2){110.0f, 70.0f},
                               (float)SodiumGetTime() * 30.0f,
                               (SodiumColor){220, 90, 70, 255});
        SodiumDrawCircle(320.0f, -180.0f, 70.0f * pulse, (SodiumColor){70, 170, 230, 255});
        SodiumDrawPolygon((SodiumVec2){-260.0f, 280.0f}, 5, 90.0f,
                          (float)SodiumGetTime() * 20.0f, (SodiumColor){130, 210, 130, 255});
        SodiumDrawRectangleRounded(260.0f, 220.0f, 240.0f, 120.0f, 28.0f,
                                   (SodiumColor){190, 150, 70, 255});

        SodiumBeginScissorWorld(-600.0f, -420.0f, 360.0f, 240.0f);
        for (int index = 0; index < 12; index++) {
            const unsigned char red = (unsigned char)(60 + index * 16);
            SodiumDrawRectangle(-640.0f + (float)index * 44.0f, -440.0f, 30.0f, 280.0f,
                                (SodiumColor){red, 70, 200, 255});
        }
        SodiumEndScissor();

        const SodiumVec2 worldMouse = SodiumScreenToWorld(camera, mouse);
        SodiumDrawCircle(worldMouse.x, worldMouse.y, 14.0f / camera.zoom,
                         (SodiumColor){255, 255, 255, 255});
        SodiumDrawCircleLines(worldMouse.x, worldMouse.y, 26.0f / camera.zoom,
                              2.0f / camera.zoom, (SodiumColor){255, 120, 200, 255});

        SodiumEndCamera();

        SodiumDrawRectangle(0.0f, 0.0f, (float)WINDOW_WIDTH, 70.0f,
                            (SodiumColor){14, 16, 22, 225});
        SodiumDrawRectangle(0.0f, (float)WINDOW_HEIGHT - 64.0f, (float)WINDOW_WIDTH, 64.0f,
                            (SodiumColor){14, 16, 22, 225});
        SodiumDrawText("drag or arrows pan, q/e rotate, wheel zoom, r reset", 24.0f, 24.0f,
                       12.0f, (SodiumColor){190, 195, 210, 255});
        SodiumDrawText("the striped block is clipped in world space", 24.0f, 42.0f, 12.0f,
                       (SodiumColor){140, 148, 165, 255});

        char info[128];
        snprintf(info, sizeof info, "target %.0f %.0f  rotation %.0f  zoom %.2f",
                 camera.target.x, camera.target.y, camera.rotation, camera.zoom);
        SodiumDrawText(info, 24.0f, WINDOW_HEIGHT - 54.0f, 14.0f,
                       (SodiumColor){210, 215, 230, 255});
        snprintf(info, sizeof info, "world mouse %.0f %.0f  s saves %s", worldMouse.x,
                 worldMouse.y, SCREENSHOT_FILE);
        SodiumDrawText(info, 24.0f, WINDOW_HEIGHT - 32.0f, 12.0f,
                       (SodiumColor){140, 148, 165, 255});

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    SodiumCloseWindow();
    return 0;
}
