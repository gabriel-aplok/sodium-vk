#include <sodium.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 640
#define SHEET_COLUMNS 4
#define SHEET_ROWS 2
#define PANEL_SIZE 64
#define PANEL_BORDER 8
#define PARTICLE_CAPACITY 320
#define STRESS_TRIANGLES 40000
#define SCREENSHOT_FILE "effects.png"

static const SodiumRectangle kClipFrames[] = {{0.0f, 0.0f, 96.0f, 64.0f},
                                              {96.0f, 0.0f, 48.0f, 64.0f},
                                              {144.0f, 0.0f, 112.0f, 64.0f}};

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
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium effects")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    SodiumSetMSAA(4);

    char atlasPath[512] = "";
    char panelPath[512] = "";
    const char* found = find_asset("effects.atlas");
    if (found != NULL) {
        snprintf(atlasPath, sizeof atlasPath, "%s", found);
    }
    found = find_asset("panel.png");
    if (found != NULL) {
        snprintf(panelPath, sizeof panelPath, "%s", found);
    }
    SodiumAtlas* atlas = atlasPath[0] != '\0' ? SodiumLoadAtlas(atlasPath) : NULL;
    const SodiumTexture sheet = SodiumAtlasTexture(atlas);
    const SodiumTexture panel =
        panelPath[0] != '\0' ? SodiumLoadTexture(panelPath) : (SodiumTexture){0};
    if (sheet.id == 0 || panel.id == 0) {
        fprintf(stderr, "texture failed: %s\n", SodiumGetLastError());
    }

    SodiumSpriteAnimation animation = {{SHEET_COLUMNS, SHEET_ROWS}, 0, 8, 0.12f, 1};
    SodiumSpritePlayer player;
    SodiumPlaySpriteAnimation(&player, &animation);
    const SodiumSpriteClip clip = {kClipFrames, 3, 0.2f, 1};
    SodiumSpritePlayer clipPlayer;
    SodiumPlaySpriteClip(&clipPlayer, &clip);

    SodiumParticleSystem* particles = SodiumCreateParticleSystem(PARTICLE_CAPACITY);
    if (particles != NULL) {
        SodiumParticleEmitter emitter;
        memset(&emitter, 0, sizeof emitter);
        emitter.position = (SodiumVec2){500.0f, 560.0f};
        emitter.velocity = (SodiumVec2){0.0f, -60.0f};
        emitter.spread = (SodiumVec2){150.0f, 70.0f};
        emitter.rate = 160.0f;
        emitter.lifeMin = 1.0f;
        emitter.lifeMax = 2.2f;
        emitter.sizeMin = 2.0f;
        emitter.sizeMax = 7.0f;
        emitter.color = (SodiumColor){245, 160, 80, 220};
        SodiumSetParticleEmitter(particles, emitter);
        SodiumSetParticlePhysics(particles, (SodiumVec2){0.0f, 180.0f}, 0.7f);
    }
    int stress = 0;

    while (!SodiumWindowShouldClose()) {
        float delta = (float)SodiumGetFrameTime();
        if (delta > 0.05f) {
            delta = 0.05f;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_B)) {
            stress = !stress;
        }

        SodiumUpdateSpriteAnimation(&player, &animation, delta);
        SodiumUpdateSpriteClip(&clipPlayer, &clip, delta);
        SodiumUpdateParticleSystem(particles, delta);

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){12, 14, 20, 255});

        SodiumDrawText("Sprite animation, nine-slice, and particles", 24.0f, 22.0f, 16.0f,
                       (SodiumColor){230, 235, 245, 255});
        SodiumDrawText("b toggles a large vertex batch, s saves effects.png", 24.0f, 46.0f,
                       12.0f, (SodiumColor){140, 148, 165, 255});

        if (sheet.id != 0) {
            SodiumDrawSpriteAnimation(sheet, &animation, &player,
                                      (SodiumRectangle){60.0f, 110.0f, 256.0f, 128.0f},
                                      (SodiumVec2){128.0f, 64.0f}, -8.0f, 0, 0,
                                      (SodiumColor){255, 255, 255, 255});
            SodiumDrawSprite(sheet, (SodiumSpriteSheet){SHEET_COLUMNS, SHEET_ROWS}, 3,
                             (SodiumRectangle){80.0f, 270.0f, 128.0f, 64.0f},
                             (SodiumVec2){64.0f, 32.0f}, 0.0f, 1, 0,
                             (SodiumColor){255, 255, 255, 255});
            SodiumDrawText("frame 3, flipped", 80.0f, 342.0f, 12.0f,
                           (SodiumColor){150, 158, 175, 255});
            SodiumDrawSpriteClip(sheet, &clip, &clipPlayer,
                                 (SodiumRectangle){240.0f, 270.0f, 130.0f, 64.0f},
                                 (SodiumVec2){65.0f, 32.0f}, 0.0f, 0, 0,
                                 (SodiumColor){255, 255, 255, 255});
            SodiumDrawText("atlas clip", 240.0f, 360.0f, 12.0f,
                           (SodiumColor){150, 158, 175, 255});
            SodiumDrawText("rotated looping animation", 60.0f, 250.0f, 12.0f,
                           (SodiumColor){150, 158, 175, 255});
        }

        if (panel.id != 0) {
            SodiumDrawNineSlice(panel, (SodiumRectangle){430.0f, 100.0f, 480.0f, 240.0f},
                                (float)PANEL_BORDER, (SodiumColor){255, 255, 255, 255});
            SodiumDrawNineSliceEx(panel, (SodiumRectangle){0.0f, 0.0f, (float)PANEL_SIZE,
                                                          (float)PANEL_SIZE},
                                  (SodiumRectangle){700.0f, 380.0f, 200.0f, 80.0f}, 16.0f,
                                  8.0f, 12.0f, 6.0f, (SodiumVec2){100.0f, 40.0f}, 10.0f,
                                  (SodiumColor){255, 255, 255, 255});
        }
        SodiumDrawText("rotated per-edge panel", 700.0f, 470.0f, 12.0f,
                       (SodiumColor){150, 158, 175, 255});
        SodiumDrawText("NINE-SLICE PANEL", 470.0f, 140.0f, 18.0f,
                       (SodiumColor){225, 230, 245, 255});
        const SodiumTextStyle panelStyle = {12.0f, 400.0f, 4.0f, SODIUM_TEXT_LEFT};
        SodiumDrawTextStyle("The border keeps its pixel size while the middle stretches, so "
                            "panels stay crisp.",
                            470.0f, 180.0f, panelStyle, (SodiumColor){170, 178, 195, 255});
        char info[64];
        snprintf(info, sizeof info, "frame %d of 8", player.frame + 1);
        SodiumDrawText(info, 470.0f, 300.0f, 12.0f, (SodiumColor){150, 158, 175, 255});

        SodiumSetBlendMode(SODIUM_BLEND_ADDITIVE);
        SodiumDrawParticleSystem(particles);
        SodiumSetBlendMode(SODIUM_BLEND_ALPHA);

        if (stress) {
            for (int index = 0; index < STRESS_TRIANGLES; index++) {
                const float x = 20.0f + (float)(index % 200) * 4.0f;
                const float y = 270.0f + (float)((index / 200) % 90) * 2.0f;
                const SodiumColor color = {40, 90, 140, 90};
                SodiumDrawTriangle((SodiumVec2){x, y}, (SodiumVec2){x + 2.0f, y},
                                   (SodiumVec2){x + 1.0f, y + 2.0f}, color);
            }
            SodiumDrawText("batch: 120000 vertices", 700.0f, 580.0f, 12.0f,
                           (SodiumColor){200, 220, 240, 255});
        }

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    SodiumUnloadAtlas(atlas);
    if (panel.id != 0) {
        SodiumUnloadTexture(panel);
    }
    SodiumDestroyParticleSystem(particles);
    SodiumCloseWindow();
    return 0;
}
