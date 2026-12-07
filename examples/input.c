#include <sodium.h>

#include <stdio.h>

#define WINDOW_WIDTH 900
#define WINDOW_HEIGHT 600
#define PANEL_X 40.0f
#define PANEL_Y 100.0f
#define PANEL_WIDTH 390.0f
#define PANEL_HEIGHT 390.0f
#define PANEL_GAP 40.0f
#define PANEL_PADDING 16.0f
#define LINE_STEP 24.0f
#define TRACKED_KEY_COUNT 6
#define MAX_TOUCHES 5
#define DELTA_SCALE 4.0f
#define SCREENSHOT_FILE "input.png"

static const SodiumColor kBackground = {14, 16, 22, 255};
static const SodiumColor kPanel = {22, 25, 34, 255};
static const SodiumColor kBorder = {48, 54, 70, 255};
static const SodiumColor kTitle = {230, 235, 245, 255};
static const SodiumColor kHint = {150, 158, 175, 255};
static const SodiumColor kValue = {205, 212, 228, 255};
static const SodiumColor kAccent = {120, 200, 255, 255};

static const SodiumKey kTrackedKeys[TRACKED_KEY_COUNT] = {
    SODIUM_KEY_SPACE, SODIUM_KEY_ENTER, SODIUM_KEY_TAB,
    SODIUM_KEY_UP, SODIUM_KEY_DOWN, SODIUM_KEY_LEFT_SHIFT};
static const char* const kTrackedKeyNames[TRACKED_KEY_COUNT] = {
    "space", "enter", "tab", "up", "down", "lshift"};

static void draw_panel(float x, float y, float width, float height, const char* title) {
    SodiumDrawRectangle(x, y, width, height, kPanel);
    SodiumDrawRectangleLines(x, y, width, height, 1.0f, kBorder);
    SodiumDrawText(title, x + PANEL_PADDING, y + PANEL_PADDING - 2.0f, 15.0f, kTitle);
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium input")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    int keyReleases[TRACKED_KEY_COUNT] = {0};
    int mouseReleases[SODIUM_MOUSE_COUNT] = {0};

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        for (int index = 0; index < TRACKED_KEY_COUNT; index++) {
            if (SodiumIsKeyReleased(kTrackedKeys[index])) {
                keyReleases[index]++;
            }
        }
        for (int index = 0; index < SODIUM_MOUSE_COUNT; index++) {
            if (SodiumIsMouseButtonReleased((SodiumMouseButton)index)) {
                mouseReleases[index]++;
            }
        }

        int queuedCount = 0;
        SodiumKey queuedKey = SODIUM_KEY_UNKNOWN;
        SodiumKey key = SodiumGetKeyPressed();
        while (key != SODIUM_KEY_UNKNOWN) {
            queuedKey = key;
            queuedCount++;
            key = SodiumGetKeyPressed();
        }

        const SodiumVec2 mouse = SodiumGetMousePosition();
        const SodiumVec2 delta = SodiumGetMouseDelta();
        const float wheel = SodiumGetMouseWheel();
        int touchCount = SodiumGetTouchCount();
        if (touchCount > MAX_TOUCHES) {
            touchCount = MAX_TOUCHES;
        }

        SodiumBeginDrawing();
        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumClearBackground(kBackground);

        SodiumDrawText("Input events", PANEL_X, 30.0f, 24.0f, kTitle);
        SodiumDrawText("key edges, queue, mouse, wheel, delta, touch", PANEL_X, 64.0f, 12.0f,
                       kHint);

        draw_panel(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, "Keyboard");
        char line[160];
        float y = PANEL_Y + 50.0f;
        for (int index = 0; index < TRACKED_KEY_COUNT; index++) {
            snprintf(line, sizeof line, "%s  down %s  releases %d", kTrackedKeyNames[index],
                     SodiumIsKeyDown(kTrackedKeys[index]) ? "yes" : "no", keyReleases[index]);
            SodiumDrawText(line, PANEL_X + PANEL_PADDING, y, 13.0f, kValue);
            y += LINE_STEP;
        }
        snprintf(line, sizeof line, "queued this frame %d", queuedCount);
        SodiumDrawText(line, PANEL_X + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "last queued key %d", (int)queuedKey);
        SodiumDrawText(line, PANEL_X + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "wheel %.2f", wheel);
        SodiumDrawText(line, PANEL_X + PANEL_PADDING, y, 13.0f, kValue);

        const float rightX = PANEL_X + PANEL_WIDTH + PANEL_GAP;
        draw_panel(rightX, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, "Mouse and touch");
        y = PANEL_Y + 50.0f;
        snprintf(line, sizeof line, "position %.0f %.0f", mouse.x, mouse.y);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "delta %.1f %.1f", delta.x, delta.y);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "left %s  releases %d",
                 SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT) ? "down" : "up", mouseReleases[0]);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "middle %s  releases %d",
                 SodiumIsMouseButtonDown(SODIUM_MOUSE_MIDDLE) ? "down" : "up", mouseReleases[1]);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "right %s  releases %d",
                 SodiumIsMouseButtonDown(SODIUM_MOUSE_RIGHT) ? "down" : "up", mouseReleases[2]);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        snprintf(line, sizeof line, "touch count %d", touchCount);
        SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
        y += LINE_STEP;
        for (int index = 0; index < touchCount; index++) {
            const SodiumVec2 touch = SodiumGetTouchPosition(index);
            snprintf(line, sizeof line, "touch %d at %.0f %.0f", index, touch.x, touch.y);
            SodiumDrawText(line, rightX + PANEL_PADDING, y, 13.0f, kValue);
            y += LINE_STEP;
            SodiumDrawCircle(touch.x, touch.y, 8.0f, kAccent);
        }

        SodiumDrawCircle(mouse.x, mouse.y, 4.0f, kAccent);
        SodiumDrawLine(mouse.x, mouse.y, mouse.x + delta.x * DELTA_SCALE,
                       mouse.y + delta.y * DELTA_SCALE, 2.0f, kAccent);

        SodiumDrawText("s saves input.png   esc quits   move and click to see events", PANEL_X,
                       WINDOW_HEIGHT - 44.0f, 12.0f, kHint);

        SodiumEndDrawing();
    }

    SodiumCloseWindow();
    return 0;
}
