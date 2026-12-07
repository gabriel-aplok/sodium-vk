#include <sodium.h>

#include <stdio.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define COLUMN_LEFT 40.0f
#define COLUMN_RIGHT 520.0f
#define COLUMN_WIDTH 420.0f
#define WRAP_SIZE 12.0f
#define WRAP_WIDTH 420.0f
#define SCREENSHOT_FILE "text.png"

static const char* kParagraph =
    "Sodium wraps text at spaces, keeps explicit newlines, and aligns every line inside the "
    "width you pass in the style. This paragraph is centered.";

static const char* kWrapSource =
    "Wrap returns a new string with newlines at word boundaries.";

static void draw_caption(const char* text, float x, float y) {
    SodiumDrawText(text, x, y, 11.0f, (SodiumColor){130, 138, 160, 255});
}

int main(int argc, char** argv) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium text")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumFont font;
    font.id = 0;
    if (argc > 1) {
        font = SodiumLoadFont(argv[1], 30);
        if (font.id == 0) {
            fprintf(stderr, "font failed: %s\n", SodiumGetLastError());
        }
    } else {
        printf("pass a ttf path to see the font variants\n");
    }

    const SodiumTextStyle centered = {17.0f, COLUMN_WIDTH, 6.0f, SODIUM_TEXT_CENTER};
    const SodiumTextStyle right = {15.0f, COLUMN_WIDTH, 4.0f, SODIUM_TEXT_RIGHT};
    const SodiumTextStyle narrow = {15.0f, 190.0f, 4.0f, SODIUM_TEXT_LEFT};

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){14, 16, 22, 255});

        SodiumDrawText("Text layout", COLUMN_LEFT, 28.0f, 22.0f,
                       (SodiumColor){230, 235, 245, 255});
        SodiumDrawText("built-in font, wrapped at spaces, centered", COLUMN_LEFT, 66.0f,
                       12.0f, (SodiumColor){150, 158, 175, 255});

        const SodiumVec2 paragraphSize = SodiumMeasureTextStyle(kParagraph, centered);
        SodiumDrawRectangleLines(COLUMN_LEFT, 104.0f, COLUMN_WIDTH, paragraphSize.y, 1.0f,
                                 (SodiumColor){48, 54, 70, 255});
        SodiumDrawTextStyle(kParagraph, COLUMN_LEFT, 104.0f, centered,
                            (SodiumColor){215, 220, 235, 255});
        char info[96];
        snprintf(info, sizeof info, "centered %.0f x %.0f", paragraphSize.x, paragraphSize.y);
        draw_caption(info, COLUMN_LEFT, 116.0f + paragraphSize.y);

        const char* aligned =
            "Right aligned text ends on the same edge.\nAn explicit newline starts a new line.";
        const SodiumVec2 rightSize = SodiumMeasureTextStyle(aligned, right);
        SodiumDrawRectangleLines(COLUMN_RIGHT, 104.0f, COLUMN_WIDTH, rightSize.y, 1.0f,
                                 (SodiumColor){48, 54, 70, 255});
        SodiumDrawTextStyle(aligned, COLUMN_RIGHT, 104.0f, right,
                            (SodiumColor){215, 220, 235, 255});
        snprintf(info, sizeof info, "right aligned %.0f x %.0f", rightSize.x, rightSize.y);
        draw_caption(info, COLUMN_RIGHT, 116.0f + rightSize.y);

        SodiumDrawTextStyle("supercalifragilisticexpialidocious", COLUMN_LEFT, 380.0f, narrow,
                            (SodiumColor){240, 190, 120, 255});
        draw_caption("long words break inside the width", COLUMN_LEFT, 470.0f);

        if (font.id != 0) {
            SodiumDrawText("TTF, sizes, and UTF-8", COLUMN_RIGHT, 380.0f, 16.0f,
                           (SodiumColor){230, 235, 245, 255});
            SodiumDrawTextFont(font, "Sodium font", COLUMN_RIGHT, 408.0f,
                               (SodiumColor){120, 210, 240, 255});
            SodiumDrawTextFontStyle(font, "Olá, ação, coração", COLUMN_RIGHT, 452.0f, right,
                                    (SodiumColor){240, 220, 160, 255});
            const SodiumTextStyle ttfStyle = {16.0f, 360.0f, 5.0f, SODIUM_TEXT_LEFT};
            SodiumDrawTextFontStyle(
                font, "Font styles wrap and align just like the built-in font.", COLUMN_RIGHT,
                504.0f, ttfStyle, (SodiumColor){200, 206, 222, 255});
        } else {
            SodiumDrawText("no ttf passed, so only the built-in font is shown", COLUMN_RIGHT,
                           380.0f, 12.0f, (SodiumColor){160, 120, 120, 255});
        }

        char wrapped[512];
        const int wrapBytes = SodiumWrapText(kWrapSource, WRAP_SIZE, WRAP_WIDTH, wrapped,
                                             (int)sizeof wrapped);
        char wrapInfo[96];
        snprintf(wrapInfo, sizeof wrapInfo, "SodiumWrapText at %.0f px needs %d bytes",
                 WRAP_WIDTH, wrapBytes);
        SodiumDrawText(wrapInfo, COLUMN_LEFT, 500.0f, 12.0f,
                       (SodiumColor){130, 138, 160, 255});
        const SodiumTextStyle wrappedStyle = {WRAP_SIZE, 0.0f, 4.0f, SODIUM_TEXT_LEFT};
        SodiumDrawTextStyle(wrapped, COLUMN_LEFT, 522.0f, wrappedStyle,
                            (SodiumColor){215, 220, 235, 255});

        SodiumDrawText("s saves text.png", COLUMN_LEFT, WINDOW_HEIGHT - 36.0f, 12.0f,
                       (SodiumColor){140, 148, 165, 255});

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    if (font.id != 0) {
        SodiumUnloadFont(font);
    }
    SodiumCloseWindow();
    return 0;
}
