#include <sodium.h>

#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 480
#define SCREENSHOT_FILE "atlas.png"
#define GRID_COLUMNS 4
#define CELL_SIZE 72.0f
#define GRID_X 80.0f
#define GRID_Y 140.0f
#define RELOAD_SECONDS 0.5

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

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium atlas")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    const char* path = find_asset("effects.atlas");
    if (path == NULL) {
        fprintf(stderr, "atlas asset not found\n");
        SodiumCloseWindow();
        return 1;
    }

    SodiumAssetManager* assets = SodiumCreateAssetManager();
    SodiumAtlas* atlas = SodiumGetAtlasAsset(assets, path);
    if (assets == NULL || atlas == NULL) {
        fprintf(stderr, "atlas failed: %s\n", SodiumGetLastError());
        SodiumDestroyAssetManager(assets);
        SodiumCloseWindow();
        return 1;
    }

    char status[128] = "watching for changes";
    double lastCheck = SodiumGetTime();
    int reloads = 0;
    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_R)) {
            const int reloaded = SodiumReloadAssets(assets);
            snprintf(status, sizeof status, "manual reload: %d asset(s)", reloaded);
            reloads += reloaded;
        }
        const double now = SodiumGetTime();
        if (now - lastCheck >= RELOAD_SECONDS) {
            lastCheck = now;
            const int reloaded = SodiumUpdateAssets(assets);
            if (reloaded > 0) {
                snprintf(status, sizeof status, "hot reload: %d asset(s)", reloaded);
                reloads += reloaded;
            }
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){14, 16, 22, 255});
        SodiumDrawText("Atlas asset", 40.0f, 40.0f, 24.0f, (SodiumColor){235, 240, 250, 255});
        SodiumDrawText("asset manager, refcount and hot reload, press r to reload",
                       40.0f, 78.0f, 12.0f, (SodiumColor){145, 153, 170, 255});

        const int frames = SodiumGetAtlasFrameCount(atlas);
        for (int index = 0; index < frames; index++) {
            const int column = index % GRID_COLUMNS;
            const int row = index / GRID_COLUMNS;
            const float x = GRID_X + (float)column * (CELL_SIZE + 24.0f);
            const float y = GRID_Y + (float)row * (CELL_SIZE + 40.0f);
            SodiumDrawRectangle(x - 2.0f, y - 2.0f, CELL_SIZE + 4.0f, CELL_SIZE + 4.0f,
                                (SodiumColor){40, 46, 60, 255});
            const char* name = SodiumGetAtlasFrameName(atlas, index);
            SodiumDrawAtlasFrame(atlas, name, (SodiumRectangle){x, y, CELL_SIZE, CELL_SIZE},
                                 (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0,
                                 (SodiumColor){255, 255, 255, 255});
            SodiumDrawText(name, x, y + CELL_SIZE + 6.0f, 11.0f,
                           (SodiumColor){150, 160, 180, 255});
        }

        char line[160];
        snprintf(line, sizeof line, "frames %d  reloads %d  %s", frames, reloads, status);
        SodiumDrawText(line, GRID_X, GRID_Y + 2.0f * (CELL_SIZE + 40.0f) + 8.0f, 12.0f,
                       (SodiumColor){145, 153, 170, 255});
        SodiumDrawText("ctrl+s saves atlas.png", 40.0f, WINDOW_HEIGHT - 32.0f, 12.0f,
                       (SodiumColor){145, 153, 170, 255});
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) && SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }
        SodiumEndDrawing();
    }

    SodiumReleaseAtlasAsset(assets, path);
    SodiumDestroyAssetManager(assets);
    SodiumCloseWindow();
    return 0;
}
