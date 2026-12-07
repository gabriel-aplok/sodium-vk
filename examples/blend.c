#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define PANEL_WIDTH 460.0f
#define PANEL_HEIGHT 280.0f
#define PANEL_GAP 32.0f
#define PANEL_LEFT 24.0f
#define PANEL_TOP 84.0f
#define SCREENSHOT_FILE "blend.png"

static void draw_panel(float x, float y, SodiumBlendMode mode, float time) {
    SodiumBeginScissor(x, y, PANEL_WIDTH, PANEL_HEIGHT);
    SodiumSetBlendMode(SODIUM_BLEND_ALPHA);
    SodiumDrawRectangle(x, y, PANEL_WIDTH, PANEL_HEIGHT, (SodiumColor){24, 27, 36, 255});
    SodiumDrawRectangle(x + 20.0f, y + 20.0f, PANEL_WIDTH - 40.0f, PANEL_HEIGHT - 40.0f,
                        (SodiumColor){34, 38, 50, 255});

    SodiumSetBlendMode(mode);
    SodiumDrawCircle(x + PANEL_WIDTH * 0.42f, y + PANEL_HEIGHT * 0.48f, 78.0f,
                     (SodiumColor){240, 90, 60, 190});
    SodiumDrawCircle(x + PANEL_WIDTH * 0.58f, y + PANEL_HEIGHT * 0.55f, 78.0f,
                     (SodiumColor){50, 150, 250, 190});
    const float glowX = x + 40.0f + (PANEL_WIDTH - 80.0f) *
                                          (0.5f + 0.5f * sinf(time * 1.7f));
    SodiumDrawRectangle(glowX, y + PANEL_HEIGHT * 0.5f - 26.0f, 52.0f, 52.0f,
                        (SodiumColor){255, 240, 180, 150});

    SodiumSetBlendMode(SODIUM_BLEND_ALPHA);
    SodiumEndScissor();
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium blend")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    static const SodiumBlendMode modes[4] = {SODIUM_BLEND_ALPHA, SODIUM_BLEND_ADDITIVE,
                                             SODIUM_BLEND_MULTIPLY, SODIUM_BLEND_NONE};
    static const char* names[4] = {"ALPHA", "ADDITIVE", "MULTIPLY", "NONE"};

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float time = (float)SodiumGetTime();

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){13, 15, 21, 255});

        SodiumDrawText("SodiumSetBlendMode", PANEL_LEFT, 30.0f, 16.0f,
                       (SodiumColor){230, 235, 245, 255});
        SodiumDrawText("same three shapes, four blend modes, s saves blend.png",
                       PANEL_LEFT, 54.0f, 12.0f, (SodiumColor){140, 148, 165, 255});

        for (int index = 0; index < 4; index++) {
            const float x = PANEL_LEFT + (float)(index % 2) * (PANEL_WIDTH + PANEL_GAP);
            const float y = PANEL_TOP + (float)(index / 2) * (PANEL_HEIGHT + PANEL_GAP + 20.0f);
            draw_panel(x, y, modes[index], time + (float)index * 0.7f);
            SodiumSetBlendMode(SODIUM_BLEND_ALPHA);
            SodiumDrawText(names[index], x + 14.0f, y + PANEL_HEIGHT - 32.0f, 13.0f,
                           (SodiumColor){220, 225, 240, 255});
        }

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    SodiumCloseWindow();
    return 0;
}
