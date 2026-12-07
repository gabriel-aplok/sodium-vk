#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1100
#define WINDOW_HEIGHT 720
#define COLUMNS 3
#define ROWS 2
#define MARGIN 32.0f
#define CELL_GAP 16.0f
#define HEADER_HEIGHT 96.0f
#define FOOTER_HEIGHT 44.0f
#define CELL_PADDING 14.0f
#define LABEL_HEIGHT 24.0f
#define RESIZE_WIDTH 192
#define RESIZE_HEIGHT 96
#define CROP_X 64
#define CROP_Y 32
#define CROP_WIDTH 128
#define CROP_HEIGHT 64
#define ROTATE_DEGREES 90
#define SCREENSHOT_FILE "image.png"

static const SodiumColor kBackground = {14, 16, 22, 255};
static const SodiumColor kCellBackground = {22, 25, 34, 255};
static const SodiumColor kBorder = {48, 54, 70, 255};
static const SodiumColor kTitle = {230, 235, 245, 255};
static const SodiumColor kHint = {150, 158, 175, 255};
static const SodiumColor kTint = {140, 190, 255, 255};

typedef enum Edit {
    EDIT_NONE,
    EDIT_RESIZE,
    EDIT_CROP,
    EDIT_FLIP,
    EDIT_ROTATE,
    EDIT_TINT,
} Edit;

typedef struct Variant {
    SodiumTexture texture;
    int width;
    int height;
    const char* label;
} Variant;

static const char* find_asset(const char* name) {
    static char path[512];
    static const char* prefixes[] = {"examples/assets/", "../examples/assets/",
                                     "../../../../examples/assets/", "assets/"};
    for (int index = 0; index < 4; index++) {
        snprintf(path, sizeof path, "%s%s", prefixes[index], name);
        FILE* file = fopen(path, "rb");
        if (file != NULL) {
            fclose(file);
            return path;
        }
    }
    return NULL;
}

static Variant build_variant(const char* path, Edit edit, const char* label) {
    Variant variant = {(SodiumTexture){0}, 0, 0, label};
    SodiumImage image = SodiumLoadImage(path);
    if (image.pixels == NULL) {
        return variant;
    }

    int ok = 1;
    switch (edit) {
        case EDIT_NONE:
            break;
        case EDIT_RESIZE:
            ok = SodiumResizeImage(&image, RESIZE_WIDTH, RESIZE_HEIGHT);
            break;
        case EDIT_CROP:
            ok = SodiumCropImage(&image, CROP_X, CROP_Y, CROP_WIDTH, CROP_HEIGHT);
            break;
        case EDIT_FLIP:
            ok = SodiumFlipImage(&image, 1, 0);
            break;
        case EDIT_ROTATE:
            ok = SodiumRotateImage(&image, ROTATE_DEGREES);
            break;
        case EDIT_TINT:
            ok = SodiumTintImage(&image, kTint);
            break;
    }

    if (ok) {
        variant.texture = SodiumLoadTextureFromImage(image);
        variant.width = image.width;
        variant.height = image.height;
    }
    SodiumUnloadImage(&image);
    return variant;
}

static void draw_variant(const Variant* variant, float x, float y, float width, float height) {
    SodiumDrawRectangle(x, y, width, height, kCellBackground);
    SodiumDrawRectangleLines(x, y, width, height, 1.0f, kBorder);

    if (variant->texture.id != 0 && variant->width > 0 && variant->height > 0) {
        const float availWidth = width - 2.0f * CELL_PADDING;
        const float availHeight = height - 2.0f * CELL_PADDING - LABEL_HEIGHT;
        const float fitWidth = availWidth / (float)variant->width;
        const float fitHeight = availHeight / (float)variant->height;
        const float scale = fminf(1.0f, fminf(fitWidth, fitHeight));
        const float drawWidth = (float)variant->width * scale;
        const float drawHeight = (float)variant->height * scale;
        SodiumDrawTexturePro(variant->texture, x + (width - drawWidth) * 0.5f,
                             y + CELL_PADDING + (availHeight - drawHeight) * 0.5f, drawWidth,
                             drawHeight, (SodiumColor){255, 255, 255, 255});
    }

    char caption[96];
    snprintf(caption, sizeof caption, "%s %dx%d", variant->label, variant->width,
             variant->height);
    const SodiumTextStyle style = {12.0f, width - 2.0f * CELL_PADDING, 4.0f, SODIUM_TEXT_CENTER};
    SodiumDrawTextStyle(caption, x + CELL_PADDING, y + height - LABEL_HEIGHT + 4.0f, style,
                        kHint);
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium image")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    const char* path = find_asset("sprite_sheet.png");
    if (path == NULL) {
        fprintf(stderr, "cannot find sprite_sheet.png\n");
        SodiumCloseWindow();
        return 1;
    }

    const Edit edits[] = {EDIT_NONE, EDIT_RESIZE, EDIT_CROP,
                          EDIT_FLIP, EDIT_ROTATE, EDIT_TINT};
    const char* labels[] = {"original", "resize", "crop", "flip", "rotate", "tint"};
    Variant variants[COLUMNS * ROWS];
    for (int index = 0; index < COLUMNS * ROWS; index++) {
        variants[index] = build_variant(path, edits[index], labels[index]);
    }

    const float gridWidth = (float)WINDOW_WIDTH - 2.0f * MARGIN;
    const float gridHeight = (float)WINDOW_HEIGHT - HEADER_HEIGHT - FOOTER_HEIGHT;
    const float cellWidth = (gridWidth - CELL_GAP * (COLUMNS - 1)) / COLUMNS;
    const float cellHeight = (gridHeight - CELL_GAP * (ROWS - 1)) / ROWS;

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        SodiumBeginDrawing();
        SodiumClearBackground(kBackground);

        SodiumDrawText("Image edits", MARGIN, 28.0f, 22.0f, kTitle);
        SodiumDrawText("load, resize, crop, flip, rotate, tint, then upload to a texture",
                       MARGIN, 62.0f, 12.0f, kHint);

        for (int index = 0; index < COLUMNS * ROWS; index++) {
            const int column = index % COLUMNS;
            const int row = index / COLUMNS;
            const float x = MARGIN + (float)column * (cellWidth + CELL_GAP);
            const float y = HEADER_HEIGHT + (float)row * (cellHeight + CELL_GAP);
            draw_variant(&variants[index], x, y, cellWidth, cellHeight);
        }

        SodiumDrawText("s saves image.png", MARGIN,
                       (float)WINDOW_HEIGHT - FOOTER_HEIGHT + 12.0f, 12.0f, kHint);

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    for (int index = 0; index < COLUMNS * ROWS; index++) {
        if (variants[index].texture.id != 0) {
            SodiumUnloadTexture(variants[index].texture);
        }
    }
    SodiumCloseWindow();
    return 0;
}
