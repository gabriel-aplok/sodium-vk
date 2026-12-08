#include <sodium.h>
#include "particles.h"
#include <sodium_audio.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 1100
#define WINDOW_HEIGHT 700
#define WORLD_WIDTH 2400.0f
#define WORLD_HEIGHT 1600.0f
#define WORLD_MARGIN 40.0f
#define GRID_STEP 200.0f
#define PLAYER_SPEED 390.0f
#define PLAYER_RADIUS 18.0f
#define PLAYER_ACCEL 10.0f
#define ORB_COUNT 16
#define ORB_MIN_RADIUS 9.0f
#define ORB_SPAN 7.0f
#define PARTICLE_CAPACITY 256
#define CAMERA_LERP 6.0f
#define ZOOM_MIN 0.7f
#define ZOOM_MAX 1.6f
#define ZOOM_STEP 0.1f
#define MAX_DELTA 0.05f
#define SCREENSHOT_FILE "demo.png"

typedef struct Orb {
    float x;
    float y;
    float radius;
    float phase;
    int active;
} Orb;

static unsigned int g_seed = 987654321u;

static float next_random(void) {
    g_seed = g_seed * 1664525u + 1013904223u;
    return (float)(g_seed >> 8) / 16777216.0f;
}

static float random_range(float low, float high) {
    return low + next_random() * (high - low);
}

static float ease(float speed, float delta) {
    return 1.0f - expf(-speed * delta);
}

static void spawn_orb(Orb* orb, float playerX, float playerY) {
    for (int attempt = 0; attempt < 16; attempt++) {
        orb->x = random_range(120.0f, WORLD_WIDTH - 120.0f);
        orb->y = random_range(120.0f, WORLD_HEIGHT - 120.0f);
        const float dx = orb->x - playerX;
        const float dy = orb->y - playerY;
        if (dx * dx + dy * dy > 260.0f * 260.0f) {
            break;
        }
    }
    orb->radius = ORB_MIN_RADIUS + next_random() * ORB_SPAN;
    orb->phase = next_random() * 6.28f;
    orb->active = 1;
}

static const char* find_music(int argc, char** argv) {
    if (argc > 1) {
        return argv[1];
    }
    static const char* candidates[] = {"examples/assets/music.ogg",
                                       "../examples/assets/music.ogg",
                                       "assets/music.ogg"};
    for (int index = 0; index < 3; index++) {
        FILE* file = fopen(candidates[index], "rb");
        if (file != NULL) {
            fclose(file);
            return candidates[index];
        }
    }
    return NULL;
}

int main(int argc, char** argv) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium demo")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    SodiumSetTargetFPS(60);
    SodiumSetMSAA(4);

    int audioReady = SodiumAudioInit();
    if (!audioReady) {
        fprintf(stderr, "audio unavailable: %s\n", SodiumAudioGetLastError());
    }
    SodiumMusic music;
    music.id = 0;
    const char* musicPath = find_music(argc, argv);
    if (audioReady && musicPath != NULL) {
        music = SodiumLoadMusic(musicPath);
        if (music.id != 0) {
            SodiumSetMusicLooping(music, 1);
            SodiumSetMusicVolume(music, 0.6f);
            SodiumFadeMusicIn(music, 1.5);
        } else {
            fprintf(stderr, "music failed: %s\n", SodiumAudioGetLastError());
        }
    }
    int musicPlaying = music.id != 0;

    Orb orbs[ORB_COUNT];
    ExampleParticleSystem* particles = example_create_particles(PARTICLE_CAPACITY);

    float playerX = WORLD_WIDTH * 0.5f;
    float playerY = WORLD_HEIGHT * 0.5f;
    float playerVX = 0.0f;
    float playerVY = 0.0f;
    float playerAngle = 0.0f;
    int score = 0;

    for (int index = 0; index < ORB_COUNT; index++) {
        spawn_orb(&orbs[index], playerX, playerY);
    }

    SodiumCamera camera = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f},
                           {playerX, playerY},
                           0.0f,
                           1.1f};
    int msaaIndex = 1;

    while (!SodiumWindowShouldClose()) {
        float delta = (float)SodiumGetFrameTime();
        if (delta > MAX_DELTA) {
            delta = MAX_DELTA;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        float moveX = 0.0f;
        float moveY = 0.0f;
        if (SodiumIsKeyDown(SODIUM_KEY_A) || SodiumIsKeyDown(SODIUM_KEY_LEFT)) {
            moveX -= 1.0f;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_D) || SodiumIsKeyDown(SODIUM_KEY_RIGHT)) {
            moveX += 1.0f;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_W) || SodiumIsKeyDown(SODIUM_KEY_UP)) {
            moveY -= 1.0f;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_S) || SodiumIsKeyDown(SODIUM_KEY_DOWN)) {
            moveY += 1.0f;
        }
        if (SodiumIsGamepadAvailable()) {
            const float axisX = SodiumGetGamepadAxis(SODIUM_GAMEPAD_LEFT_X);
            const float axisY = SodiumGetGamepadAxis(SODIUM_GAMEPAD_LEFT_Y);
            if (fabsf(axisX) > 0.2f) {
                moveX += axisX;
            }
            if (fabsf(axisY) > 0.2f) {
                moveY += axisY;
            }
        }
        const float moveLength = sqrtf(moveX * moveX + moveY * moveY);
        if (moveLength > 0.001f) {
            moveX /= moveLength;
            moveY /= moveLength;
            playerAngle = atan2f(moveY, moveX) * 57.29578f;
        }
        const float blend = ease(PLAYER_ACCEL, delta);
        playerVX += (moveX * PLAYER_SPEED - playerVX) * blend;
        playerVY += (moveY * PLAYER_SPEED - playerVY) * blend;
        playerX += playerVX * delta;
        playerY += playerVY * delta;
        if (playerX < WORLD_MARGIN) {
            playerX = WORLD_MARGIN;
        }
        if (playerX > WORLD_WIDTH - WORLD_MARGIN) {
            playerX = WORLD_WIDTH - WORLD_MARGIN;
        }
        if (playerY < WORLD_MARGIN) {
            playerY = WORLD_MARGIN;
        }
        if (playerY > WORLD_HEIGHT - WORLD_MARGIN) {
            playerY = WORLD_HEIGHT - WORLD_MARGIN;
        }

        ExampleParticleEmitter emitter;
        memset(&emitter, 0, sizeof emitter);
        if (moveLength > 0.001f || fabsf(playerVX) + fabsf(playerVY) > 20.0f) {
            emitter.position.x = playerX - cosf(playerAngle * 0.0174533f) * 12.0f;
            emitter.position.y = playerY - sinf(playerAngle * 0.0174533f) * 12.0f;
            emitter.velocity = (SodiumVec2){-playerVX * 0.25f, -playerVY * 0.25f};
            emitter.spread = (SodiumVec2){30.0f, 30.0f};
            emitter.rate = 90.0f;
            emitter.lifeMin = 0.35f;
            emitter.lifeMax = 0.9f;
            emitter.sizeMin = 2.0f;
            emitter.sizeMax = 6.0f;
            emitter.color = (SodiumColor){255, 150, 70, 220};
        } else {
            emitter.position = (SodiumVec2){playerX, playerY};
            emitter.spread = (SodiumVec2){65.0f, 65.0f};
            emitter.rate = 40.0f;
            emitter.lifeMin = 0.5f;
            emitter.lifeMax = 1.1f;
            emitter.sizeMin = 1.5f;
            emitter.sizeMax = 4.5f;
            emitter.color = (SodiumColor){90, 180, 255, 210};
        }
        example_set_particle_emitter(particles, emitter);
        example_update_particles(particles, delta);

        for (int index = 0; index < ORB_COUNT; index++) {
            Orb* orb = &orbs[index];
            if (SodiumCirclesOverlap((SodiumVec2){playerX, playerY}, PLAYER_RADIUS,
                                     (SodiumVec2){orb->x, orb->y}, orb->radius)) {
                score++;
                spawn_orb(orb, playerX, playerY);
            }
        }

        const float wheel = SodiumGetMouseWheel();
        if (wheel != 0.0f) {
            camera.zoom += wheel * ZOOM_STEP;
            if (camera.zoom < ZOOM_MIN) {
                camera.zoom = ZOOM_MIN;
            }
            if (camera.zoom > ZOOM_MAX) {
                camera.zoom = ZOOM_MAX;
            }
        }

        if (SodiumIsKeyPressed(SODIUM_KEY_M) && music.id != 0) {
            musicPlaying = !musicPlaying;
            if (musicPlaying) {
                SodiumPlayMusic(music);
            } else {
                SodiumStopMusic(music);
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_F)) {
            msaaIndex = msaaIndex == 1 ? 0 : 1;
            SodiumSetMSAA(msaaIndex == 1 ? 4 : 1);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_R)) {
            playerX = WORLD_WIDTH * 0.5f;
            playerY = WORLD_HEIGHT * 0.5f;
            playerVX = 0.0f;
            playerVY = 0.0f;
            score = 0;
            for (int index = 0; index < ORB_COUNT; index++) {
                spawn_orb(&orbs[index], playerX, playerY);
            }
        }

        camera = SodiumFollowCamera(camera, (SodiumVec2){playerX, playerY}, CAMERA_LERP,
                                    delta);
        const float halfWidth = (float)WINDOW_WIDTH * 0.5f / camera.zoom;
        const float halfHeight = (float)WINDOW_HEIGHT * 0.5f / camera.zoom;
        if (camera.target.x < halfWidth) {
            camera.target.x = halfWidth;
        }
        if (camera.target.x > WORLD_WIDTH - halfWidth) {
            camera.target.x = WORLD_WIDTH - halfWidth;
        }
        if (camera.target.y < halfHeight) {
            camera.target.y = halfHeight;
        }
        if (camera.target.y > WORLD_HEIGHT - halfHeight) {
            camera.target.y = WORLD_HEIGHT - halfHeight;
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){8, 10, 14, 255});

        SodiumBeginCamera(camera);
        SodiumDrawRectangle(0.0f, 0.0f, WORLD_WIDTH, WORLD_HEIGHT,
                            (SodiumColor){17, 20, 28, 255});
        for (float offset = 0.0f; offset <= WORLD_WIDTH; offset += GRID_STEP) {
            SodiumDrawLine(offset, 0.0f, offset, WORLD_HEIGHT, 1.0f,
                           (SodiumColor){30, 34, 45, 255});
        }
        for (float offset = 0.0f; offset <= WORLD_HEIGHT; offset += GRID_STEP) {
            SodiumDrawLine(0.0f, offset, WORLD_WIDTH, offset, 1.0f,
                           (SodiumColor){30, 34, 45, 255});
        }
        SodiumDrawRectangleLines(0.0f, 0.0f, WORLD_WIDTH, WORLD_HEIGHT, 3.0f,
                                 (SodiumColor){60, 68, 90, 255});

        SodiumSetBlendMode(SODIUM_BLEND_ADDITIVE);
        example_draw_particles(particles);
        const float time = (float)SodiumGetTime();
        for (int index = 0; index < ORB_COUNT; index++) {
            const Orb* orb = &orbs[index];
            const float pulse = 1.0f + 0.12f * sinf(time * 3.0f + orb->phase);
            SodiumColor glow = {80, 200, 255, 35};
            if (index % 3 == 1) {
                glow = (SodiumColor){255, 180, 80, 35};
            } else if (index % 3 == 2) {
                glow = (SodiumColor){200, 120, 255, 35};
            }
            SodiumDrawCircle(orb->x, orb->y, orb->radius * 2.6f * pulse, glow);
            SodiumDrawCircle(orb->x, orb->y, orb->radius * 1.6f * pulse,
                             (SodiumColor){glow.r, glow.g, glow.b, 80});
        }
        SodiumSetBlendMode(SODIUM_BLEND_ALPHA);
        for (int index = 0; index < ORB_COUNT; index++) {
            const Orb* orb = &orbs[index];
            SodiumColor core = {120, 220, 255, 255};
            if (index % 3 == 1) {
                core = (SodiumColor){255, 200, 110, 255};
            } else if (index % 3 == 2) {
                core = (SodiumColor){220, 150, 255, 255};
            }
            SodiumDrawCircle(orb->x, orb->y, orb->radius, core);
        }

        const float radians = playerAngle * 0.0174533f;
        const float forwardX = cosf(radians);
        const float forwardY = sinf(radians);
        SodiumMeshVertex ship[3];
        ship[0].x = playerX + forwardX * 24.0f;
        ship[0].y = playerY + forwardY * 24.0f;
        ship[1].x = playerX - forwardX * 14.0f - forwardY * 14.0f;
        ship[1].y = playerY - forwardY * 14.0f + forwardX * 14.0f;
        ship[2].x = playerX - forwardX * 14.0f + forwardY * 14.0f;
        ship[2].y = playerY - forwardY * 14.0f - forwardX * 14.0f;
        const SodiumColor shipColors[3] = {
            {240, 250, 255, 255}, {90, 160, 220, 255}, {90, 160, 220, 255}};
        for (int index = 0; index < 3; index++) {
            ship[index].u = 0.5f;
            ship[index].v = 0.5f;
            ship[index].color = shipColors[index];
        }
        SodiumDrawMesh(ship, 3, (SodiumTexture){0}, (SodiumColor){255, 255, 255, 255});
        SodiumEndCamera();

        char text[128];
        snprintf(text, sizeof text, "SCORE %d", score);
        SodiumDrawText(text, 24.0f, 22.0f, 18.0f, (SodiumColor){235, 240, 250, 255});
        snprintf(text, sizeof text, "FPS %d   MSAA %dx", SodiumGetFPS(),
                 msaaIndex == 1 ? 4 : 1);
        const SodiumVec2 statusSize = SodiumMeasureText(text, 12.0f);
        SodiumDrawText(text, (float)WINDOW_WIDTH - 24.0f - statusSize.x, 24.0f, 12.0f,
                       (SodiumColor){150, 158, 175, 255});
        SodiumDrawText("wasd or stick moves, wheel zooms, m music, f msaa, r reset, p shot",
                       24.0f, WINDOW_HEIGHT - 50.0f, 12.0f,
                       (SodiumColor){150, 158, 175, 255});
        if (music.id == 0) {
            SodiumDrawText("music: none, pass an ogg or wav path", 24.0f,
                           WINDOW_HEIGHT - 30.0f, 12.0f, (SodiumColor){170, 120, 120, 255});
        } else {
            snprintf(text, sizeof text, "music: %s", musicPlaying ? "playing" : "stopped");
            SodiumDrawText(text, 24.0f, WINDOW_HEIGHT - 30.0f, 12.0f,
                           (SodiumColor){120, 170, 140, 255});
        }

        if (SodiumIsKeyPressed(SODIUM_KEY_P)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    if (music.id != 0) {
        SodiumUnloadMusic(music);
    }
    example_destroy_particles(particles);
    if (audioReady) {
        SodiumAudioShutdown();
    }
    SodiumCloseWindow();
    return 0;
}
