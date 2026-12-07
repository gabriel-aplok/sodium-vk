#include <sodium.h>

#include <stdio.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 480
#define MIN_WIDTH 640
#define MIN_HEIGHT 400
#define OPACITY_STEPS 4
#define SCREENSHOT_FILE "window.png"

static const float kOpacities[OPACITY_STEPS] = {1.0f, 0.85f, 0.6f, 0.35f};

static const char* const kCursorNames[SODIUM_MOUSE_CURSOR_COUNT] = {
    "arrow", "ibeam", "crosshair", "hand", "resize ew", "resize ns", "resize all",
    "not allowed"};

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium window")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumSetWindowMinimumSize(MIN_WIDTH, MIN_HEIGHT);

    int opacityIndex = 0;
    int cursorIndex = 0;
    int minimumEnabled = 1;
    char clipboard[96] = "";
    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_F)) {
            SodiumToggleFullscreen();
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_C)) {
            if (SodiumIsCursorHidden()) {
                SodiumShowCursor();
            } else {
                SodiumHideCursor();
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_R)) {
            SodiumSetWindowSize(1024, 640);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_T)) {
            SodiumSetWindowTitle("sodium window demo");
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_V)) {
            if ((SodiumGetWindowState() & SODIUM_WINDOW_STATE_RESIZABLE) != 0) {
                SodiumClearWindowState(SODIUM_WINDOW_STATE_RESIZABLE);
            } else {
                SodiumSetWindowState(SODIUM_WINDOW_STATE_RESIZABLE);
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_B)) {
            SodiumSetWindowBorderless(!SodiumIsWindowBorderless());
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_A)) {
            SodiumSetWindowAlwaysOnTop(!SodiumIsWindowAlwaysOnTop());
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_O)) {
            opacityIndex = (opacityIndex + 1) % OPACITY_STEPS;
            SodiumSetWindowOpacity(kOpacities[opacityIndex]);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_K)) {
            cursorIndex = (cursorIndex + 1) % (int)SODIUM_MOUSE_CURSOR_COUNT;
            SodiumSetMouseCursor((SodiumMouseCursor)cursorIndex);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_N)) {
            minimumEnabled = !minimumEnabled;
            SodiumSetWindowMinimumSize(minimumEnabled ? MIN_WIDTH : 0,
                                       minimumEnabled ? MIN_HEIGHT : 0);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_Y)) {
            SodiumSetClipboardText("sodium window clipboard");
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_U)) {
            snprintf(clipboard, sizeof clipboard, "%s", SodiumGetClipboardText());
        }

        SodiumBeginDrawing();
        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumClearBackground((SodiumColor){16, 18, 26, 255});
        SodiumDrawText("Window controls", 40.0f, 32.0f, 24.0f,
                       (SodiumColor){235, 240, 250, 255});
        SodiumDrawText("f fullscreen  c cursor  r resize  t title  s screenshot",
                       40.0f, 66.0f, 11.0f, (SodiumColor){145, 153, 170, 255});
        SodiumDrawText("v resizable  b borderless  a on top  y copy  u paste",
                       40.0f, 84.0f, 11.0f, (SodiumColor){145, 153, 170, 255});
        SodiumDrawText("o opacity  k cursor shape  n minimum size", 40.0f, 102.0f, 11.0f,
                       (SodiumColor){145, 153, 170, 255});

        char line[200];
        snprintf(line, sizeof line, "size %d x %d  fullscreen %s", SodiumGetScreenWidth(),
                 SodiumGetScreenHeight(), SodiumIsWindowFullscreen() ? "yes" : "no");
        SodiumDrawText(line, 40.0f, 130.0f, 16.0f, (SodiumColor){200, 210, 230, 255});
        snprintf(line, sizeof line, "cursor %s  focused %s",
                 SodiumIsCursorHidden() ? "hidden" : "visible",
                 SodiumIsWindowFocused() ? "yes" : "no");
        SodiumDrawText(line, 40.0f, 154.0f, 16.0f, (SodiumColor){200, 210, 230, 255});

        const int monitor = SodiumGetCurrentMonitor();
        const int monitorCount = SodiumGetMonitorCount();
        if (monitor >= 0) {
            const SodiumRectangle bounds = SodiumGetMonitorBounds(monitor);
            snprintf(line, sizeof line, "monitor %d of %d  %.0f x %.0f  scale %.2f  %d Hz",
                     monitor + 1, monitorCount, bounds.width, bounds.height,
                     SodiumGetMonitorScale(monitor), SodiumGetMonitorRefreshRate(monitor));
        } else {
            snprintf(line, sizeof line, "monitor unknown of %d", monitorCount);
        }
        SodiumDrawText(line, 40.0f, 184.0f, 13.0f, (SodiumColor){180, 190, 210, 255});
        const char* monitorName = monitor >= 0 ? SodiumGetMonitorName(monitor) : NULL;
        snprintf(line, sizeof line, "display %.20s  window scale %.2f",
                 monitorName != NULL ? monitorName : "unknown", SodiumGetWindowScale());
        SodiumDrawText(line, 40.0f, 206.0f, 13.0f, (SodiumColor){180, 190, 210, 255});
        const unsigned int state = SodiumGetWindowState();
        snprintf(line, sizeof line, "state 0x%x  resizable %s  borderless %s  on top %s", state,
                 (state & SODIUM_WINDOW_STATE_RESIZABLE) != 0 ? "yes" : "no",
                 (state & SODIUM_WINDOW_STATE_BORDERLESS) != 0 ? "yes" : "no",
                 (state & SODIUM_WINDOW_STATE_ALWAYS_ON_TOP) != 0 ? "yes" : "no");
        SodiumDrawText(line, 40.0f, 228.0f, 13.0f, (SodiumColor){160, 170, 190, 255});
        snprintf(line, sizeof line, "focused %s  minimized %s  maximized %s",
                 SodiumIsWindowFocused() ? "yes" : "no",
                 SodiumIsWindowMinimized() ? "yes" : "no",
                 SodiumIsWindowMaximized() ? "yes" : "no");
        SodiumDrawText(line, 40.0f, 250.0f, 13.0f, (SodiumColor){160, 170, 190, 255});
        snprintf(line, sizeof line, "clipboard: %s", clipboard[0] != '\0' ? clipboard : "(empty)");
        SodiumDrawText(line, 40.0f, 272.0f, 13.0f, (SodiumColor){160, 170, 190, 255});

        int minWidth = 0;
        int minHeight = 0;
        SodiumGetWindowMinimumSize(&minWidth, &minHeight);
        snprintf(line, sizeof line, "opacity %.2f  minimum %d x %d", SodiumGetWindowOpacity(),
                 minWidth, minHeight);
        SodiumDrawText(line, 40.0f, 294.0f, 13.0f, (SodiumColor){160, 170, 190, 255});

        const SodiumMouseCursor cursor = SodiumGetMouseCursor();
        const char* cursorName = (unsigned)cursor < (unsigned)SODIUM_MOUSE_CURSOR_COUNT
                                     ? kCursorNames[cursor]
                                     : "unknown";
        snprintf(line, sizeof line, "cursor shape %s", cursorName);
        SodiumDrawText(line, 40.0f, 316.0f, 13.0f, (SodiumColor){160, 170, 190, 255});
        SodiumEndDrawing();
    }

    SodiumShowCursor();
    SodiumCloseWindow();
    return 0;
}
