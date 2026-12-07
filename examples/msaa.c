#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 900
#define WINDOW_HEIGHT 600
#define RING_COUNT 18
#define SCREENSHOT_FILE "msaa.png"

static const int kSamples[] = {1, 4, 8};

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium msaa")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    int sampleIndex = 1;
    SodiumSetMSAA(kSamples[sampleIndex]);

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_M)) {
            sampleIndex = (sampleIndex + 1) % 3;
            SodiumSetMSAA(kSamples[sampleIndex]);
        }
        const float time = (float)SodiumGetTime();

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){12, 14, 20, 255});

        const float centerX = WINDOW_WIDTH * 0.5f;
        const float centerY = WINDOW_HEIGHT * 0.52f;
        const float rotation = time * 18.0f;
        SodiumDrawRectanglePro(centerX - 190.0f, centerY - 120.0f, 380.0f, 240.0f,
                               (SodiumVec2){190.0f, 120.0f}, rotation,
                               (SodiumColor){220, 90, 70, 255});
        SodiumDrawCircle(centerX, centerY, 118.0f, (SodiumColor){70, 160, 230, 255});

        for (int index = 0; index < RING_COUNT; index++) {
            const float angle = time * 0.8f + (float)index * 6.2831853f / (float)RING_COUNT;
            const float orbit = 220.0f + 14.0f * sinf(time * 2.0f + (float)index);
            SodiumDrawCircle(centerX + cosf(angle) * orbit, centerY + sinf(angle) * orbit, 13.0f,
                             (SodiumColor){240, 210, 100, 255});
        }

        for (int index = 0; index < 36; index++) {
            const float y = 40.0f + (float)index * 14.0f;
            SodiumDrawLine(40.0f, y, WINDOW_WIDTH - 40.0f, y + 26.0f, 1.0f,
                           (SodiumColor){90, 110, 150, 255});
        }

        SodiumDrawRectangle(0.0f, 0.0f, (float)WINDOW_WIDTH, 62.0f,
                            (SodiumColor){12, 14, 20, 230});
        SodiumDrawRectangle(0.0f, (float)WINDOW_HEIGHT - 48.0f, (float)WINDOW_WIDTH, 48.0f,
                            (SodiumColor){12, 14, 20, 230});

        char label[64];
        snprintf(label, sizeof label, "%dx MSAA, m cycles 1x, 4x, 8x", kSamples[sampleIndex]);
        SodiumDrawText(label, 24.0f, 22.0f, 15.0f, (SodiumColor){225, 230, 242, 255});
        SodiumDrawText("thin lines and small circles show the edge smoothing", 24.0f, 44.0f,
                       12.0f, (SodiumColor){140, 148, 165, 255});
        SodiumDrawText("s saves msaa.png", 24.0f, WINDOW_HEIGHT - 34.0f, 12.0f,
                       (SodiumColor){140, 148, 165, 255});

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    SodiumCloseWindow();
    return 0;
}
