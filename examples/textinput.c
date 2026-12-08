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
#define CARET_WIDTH 2.0f
#define BORDER_WIDTH 2.0f
#define SCREENSHOT_FILE "textinput.png"

static const SodiumColor kBackground = {14, 16, 22, 255};
static const SodiumColor kField = {26, 30, 40, 255};
static const SodiumColor kBorder = {70, 76, 92, 255};
static const SodiumColor kFocusedBorder = {90, 170, 240, 255};
static const SodiumColor kText = {230, 235, 245, 255};
static const SodiumColor kHint = {145, 153, 170, 255};
static const SodiumColor kPlaceholder = {110, 118, 136, 255};
static const SodiumColor kSelection = {60, 110, 170, 160};
static const SodiumColor kCaret = {120, 200, 255, 255};

static int point_in_rectangle(SodiumVec2 point, float x, float y, float width, float height) {
    return point.x >= x && point.x <= x + width && point.y >= y && point.y <= y + height;
}

static int next_codepoint(const char* text, int offset, int length) {
    if (offset >= length) {
        return length;
    }
    offset++;
    while (offset < length && ((unsigned char)text[offset] & 0xC0) == 0x80) {
        offset++;
    }
    return offset;
}

static float text_width(const char* text, int length, float size) {
    if (length <= 0) {
        return 0.0f;
    }
    char copy[256];
    if ((size_t)length >= sizeof copy) {
        return 0.0f;
    }
    memcpy(copy, text, (size_t)length);
    copy[length] = '\0';
    return SodiumMeasureText(copy, size).x;
}

static int caret_at(const SodiumTextInput* input, float x) {
    int best = 0;
    float bestDistance = x > 0.0f ? x : -x;
    for (int index = 0; index <= input->length;) {
        const float distance = text_width(input->buffer, index, TEXT_SIZE) - x;
        const float magnitude = distance > 0.0f ? distance : -distance;
        if (magnitude < bestDistance) {
            best = index;
            bestDistance = magnitude;
        }
        const int next = next_codepoint(input->buffer, index, input->length);
        if (next == index) {
            break;
        }
        index = next;
    }
    return best;
}

static void draw_field(const SodiumTextInput* input) {
    const float textX = FIELD_X + FIELD_PADDING;
    const float textY = FIELD_Y + FIELD_PADDING;
    SodiumDrawRectangle(FIELD_X, FIELD_Y, FIELD_WIDTH, FIELD_HEIGHT, kField);
    SodiumDrawRectangleLines(FIELD_X, FIELD_Y, FIELD_WIDTH, FIELD_HEIGHT, BORDER_WIDTH,
                             input->focused ? kFocusedBorder : kBorder);

    if (input->length == 0) {
        SodiumDrawText("type here", textX, textY, TEXT_SIZE, kPlaceholder);
    } else {
        const int start = input->anchor < input->caret ? input->anchor : input->caret;
        const int end = input->anchor < input->caret ? input->caret : input->anchor;
        if (start < end) {
            const float left = textX + text_width(input->buffer, start, TEXT_SIZE);
            const float width = text_width(input->buffer + start, end - start, TEXT_SIZE);
            SodiumDrawRectangle(left, textY, width, TEXT_SIZE, kSelection);
        }
        SodiumDrawText(input->buffer, textX, textY, TEXT_SIZE, kText);
    }

    if (input->focused) {
        const float caretX = textX + text_width(input->buffer, input->caret, TEXT_SIZE);
        SodiumDrawRectangle(caretX, textY, CARET_WIDTH, TEXT_SIZE, kCaret);

        int editingCursor = 0;
        const char* editing = SodiumGetTextEditing(&editingCursor);
        if (editing != NULL && editing[0] != '\0') {
            const int length = (int)strlen(editing);
            if (editingCursor < 0) {
                editingCursor = 0;
            } else if (editingCursor > length) {
                editingCursor = length;
            }
            SodiumDrawText(editing, caretX, textY, TEXT_SIZE, kText);
            SodiumDrawRectangle(caretX, textY + TEXT_SIZE,
                                text_width(editing, editingCursor, TEXT_SIZE), 1.0f, kCaret);
        }
    }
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
                const int select = SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT);
                const int index = caret_at(&input, mouse.x - FIELD_X - FIELD_PADDING);
                SodiumMoveTextInputCaret(&input, index - input.caret, select);
            } else {
                SodiumStopTextInput();
            }
        }
        if (SodiumUpdateTextInput(&input)) {
            snprintf(submitted, sizeof submitted, "%s", buffer);
        }

        SodiumBeginDrawing();
        SodiumClearBackground(kBackground);
        SodiumDrawText("Text input", 40.0f, 40.0f, 24.0f, kText);
        SodiumDrawText("click: caret   tab: focus   enter: submit",
                       40.0f, 78.0f, 12.0f, kHint);

        draw_field(&input);

        char status[160];
        snprintf(status, sizeof status, "length %d  caret %d  %s", input.length, input.caret,
                 input.focused ? "focused" : "unfocused");
        SodiumDrawText(status, FIELD_X, FIELD_Y + FIELD_HEIGHT + 12.0f, 12.0f, kHint);
        char submittedLine[300];
        snprintf(submittedLine, sizeof submittedLine, "submitted: %s", submitted);
        SodiumDrawText(submittedLine, FIELD_X, FIELD_Y + FIELD_HEIGHT + 36.0f, 12.0f, kText);

        SodiumDrawText("ctrl+s saves textinput.png", 40.0f, WINDOW_HEIGHT - 32.0f, 12.0f, kHint);
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) && SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumEndDrawing();
    }

    SodiumStopTextInput();
    SodiumCloseWindow();
    return 0;
}
