#include <sodium.h>

#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 400
#define FIELD_X 80.0f
#define FIELD_Y 160.0f
#define FIELD_WIDTH 640.0f
#define FIELD_HEIGHT 44.0f
#define FIELD_PADDING 10.0f
#define TEXT_SIZE 20.0f
#define SCREENSHOT_FILE "textinput.png"

static int point_in_rectangle(SodiumVec2 point, float x, float y, float width, float height) {
    return point.x >= x && point.x <= x + width && point.y >= y && point.y <= y + height;
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium textinput")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    char buffer[256];
    SodiumTextInput input;
    SodiumInitTextInput(&input, buffer, (int)sizeof buffer, 0);
    SodiumSetTextInputFocus(&input, 1);
    SodiumStartTextInput();
    char submitted[256] = "";

    const SodiumTextInputStyle style = {
        .font = {0},
        .fontSize = TEXT_SIZE,
        .padding = FIELD_PADDING,
        .borderWidth = 2.0f,
        .background = {26, 30, 40, 255},
        .border = {70, 76, 92, 255},
        .focusedBorder = {90, 170, 240, 255},
        .text = {230, 235, 245, 255},
        .placeholderColor = {110, 118, 136, 255},
        .selection = {60, 110, 170, 160},
        .caret = {120, 200, 255, 255},
    };

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_TAB)) {
            SodiumSetTextInputFocus(&input, !input.focused);
            if (input.focused) {
                SodiumStartTextInput();
            } else {
                SodiumStopTextInput();
            }
        }
        if (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT)) {
            const SodiumVec2 mouse = SodiumGetMousePosition();
            const int inside = point_in_rectangle(mouse, FIELD_X, FIELD_Y, FIELD_WIDTH,
                                                  FIELD_HEIGHT);
            SodiumSetTextInputFocus(&input, inside);
            if (inside) {
                SodiumStartTextInput();
                SodiumSetTextInputCaretAt(&input, style.font, style.fontSize,
                                          mouse.x - FIELD_X - FIELD_PADDING + input.scrollX,
                                          mouse.y - FIELD_Y - FIELD_PADDING + input.scrollY,
                                          SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT));
            } else {
                SodiumStopTextInput();
            }
        }
        if (SodiumUpdateTextInput(&input)) {
            snprintf(submitted, sizeof submitted, "%s", buffer);
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){14, 16, 22, 255});
        SodiumDrawText("Text input", 40.0f, 40.0f, 24.0f, (SodiumColor){235, 240, 250, 255});
        SodiumDrawText("click to place the caret, tab toggles focus, enter submits",
                       40.0f, 78.0f, 12.0f, (SodiumColor){145, 153, 170, 255});

        const SodiumRectangle field = {FIELD_X, FIELD_Y, FIELD_WIDTH, FIELD_HEIGHT};
        SodiumDrawTextInput(&input, field, style, "type here");

        char status[160];
        snprintf(status, sizeof status, "length %d  caret %d  scroll %.1f  %s", input.length,
                 input.caret, input.scrollX, input.focused ? "focused" : "unfocused");
        SodiumDrawText(status, FIELD_X, FIELD_Y + FIELD_HEIGHT + 12.0f, 12.0f,
                       (SodiumColor){145, 153, 170, 255});
        char submittedLine[300];
        snprintf(submittedLine, sizeof submittedLine, "submitted: %s", submitted);
        SodiumDrawText(submittedLine, FIELD_X, FIELD_Y + FIELD_HEIGHT + 36.0f, 12.0f,
                       (SodiumColor){190, 200, 220, 255});

        SodiumDrawText("ctrl+s saves textinput.png", 40.0f, WINDOW_HEIGHT - 32.0f, 12.0f,
                       (SodiumColor){145, 153, 170, 255});
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) && SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumEndDrawing();
    }

    SodiumStopTextInput();
    SodiumCloseWindow();
    return 0;
}
