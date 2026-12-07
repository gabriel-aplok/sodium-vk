#include <sodium.h>

#include <stdio.h>

#define SQUARE_COUNT 12
#define PADDLE_SPEED 520.0f
#define MAX_DELTA 0.05f

typedef struct Square {
    float x;
    float y;
    float size;
    float speed;
    int active;
} Square;

static unsigned int g_seed = 12345u;

static float next_random(void) {
    g_seed = g_seed * 1664525u + 1013904223u;
    return (float)(g_seed >> 8) / 16777216.0f;
}

int main(void) {
    if (!SodiumInitWindow(960, 640, "sodium game")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    Square squares[SQUARE_COUNT];
    for (int index = 0; index < SQUARE_COUNT; index++) {
        squares[index].active = 0;
    }

    const float paddleWidth = 120.0f;
    const float paddleHeight = 18.0f;
    const float paddleY = 600.0f;
    const float spawnInterval = 0.75f;
    float paddleX = 420.0f;
    float spawnTimer = 0.0f;
    int score = 0;
    int gameOver = 0;

    while (!SodiumWindowShouldClose()) {
        float delta = (float)SodiumGetFrameTime();
        if (delta > MAX_DELTA) {
            delta = MAX_DELTA;
        }

        const float width = (float)SodiumGetScreenWidth();

        if (!gameOver) {
            if (SodiumIsKeyDown(SODIUM_KEY_LEFT)) {
                paddleX -= PADDLE_SPEED * delta;
            }
            if (SodiumIsKeyDown(SODIUM_KEY_RIGHT)) {
                paddleX += PADDLE_SPEED * delta;
            }
            if (SodiumIsGamepadAvailable()) {
                const float axis = SodiumGetGamepadAxis(SODIUM_GAMEPAD_LEFT_X);
                if (axis < -0.2f || axis > 0.2f) {
                    paddleX += axis * PADDLE_SPEED * delta;
                }
                if (SodiumIsGamepadButtonDown(SODIUM_GAMEPAD_DPAD_LEFT)) {
                    paddleX -= PADDLE_SPEED * delta;
                }
                if (SodiumIsGamepadButtonDown(SODIUM_GAMEPAD_DPAD_RIGHT)) {
                    paddleX += PADDLE_SPEED * delta;
                }
            }
            if (paddleX < 0.0f) {
                paddleX = 0.0f;
            }
            if (paddleX > width - paddleWidth) {
                paddleX = width - paddleWidth;
            }

            spawnTimer -= delta;
            if (spawnTimer <= 0.0f) {
                spawnTimer = spawnInterval;
                for (int index = 0; index < SQUARE_COUNT; index++) {
                    if (squares[index].active) {
                        continue;
                    }
                    squares[index].size = 24.0f + next_random() * 26.0f;
                    squares[index].x = 20.0f + next_random() * (width - 40.0f - squares[index].size);
                    squares[index].y = -squares[index].size;
                    squares[index].speed = 110.0f + next_random() * 130.0f;
                    squares[index].active = 1;
                    break;
                }
            }

            for (int index = 0; index < SQUARE_COUNT; index++) {
                Square* square = &squares[index];
                if (!square->active) {
                    continue;
                }
                square->y += square->speed * delta;
                if (square->y > paddleY && square->y < paddleY + paddleHeight &&
                    square->x + square->size > paddleX && square->x < paddleX + paddleWidth) {
                    square->active = 0;
                    score++;
                } else if (square->y > 640.0f) {
                    square->active = 0;
                    gameOver = 1;
                }
            }
        }

        if (gameOver && (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT) ||
                         SodiumIsKeyPressed(SODIUM_KEY_SPACE))) {
            gameOver = 0;
            score = 0;
            spawnTimer = 0.0f;
            for (int index = 0; index < SQUARE_COUNT; index++) {
                squares[index].active = 0;
            }
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){16, 18, 26, 255});

        for (int index = 0; index < SQUARE_COUNT; index++) {
            if (!squares[index].active) {
                continue;
            }
            SodiumDrawRectangle(squares[index].x, squares[index].y, squares[index].size,
                                squares[index].size, (SodiumColor){230, 120, 80, 255});
        }
        SodiumDrawRectangle(paddleX, paddleY, paddleWidth, paddleHeight,
                            (SodiumColor){220, 230, 240, 255});

        char scoreText[32];
        snprintf(scoreText, sizeof scoreText, "SCORE %d", score);
        SodiumDrawText(scoreText, 24.0f, 20.0f, 16.0f, (SodiumColor){200, 205, 215, 255});

        char fpsText[32];
        snprintf(fpsText, sizeof fpsText, "FPS %d%s", SodiumGetFPS(),
                 SodiumIsGamepadAvailable() ? " PAD" : "");
        SodiumDrawText(fpsText, width - 100.0f, 20.0f, 12.0f, (SodiumColor){150, 155, 170, 255});

        if (gameOver) {
            const char* title = "GAME OVER";
            const SodiumVec2 titleSize = SodiumMeasureText(title, 40.0f);
            SodiumDrawText(title, (width - titleSize.x) * 0.5f, 240.0f, 40.0f,
                           (SodiumColor){240, 90, 80, 255});
            const char* hint = "CLICK OR SPACE TO RESTART";
            const SodiumVec2 hintSize = SodiumMeasureText(hint, 14.0f);
            SodiumDrawText(hint, (width - hintSize.x) * 0.5f, 300.0f, 14.0f,
                           (SodiumColor){170, 175, 190, 255});
        }

        SodiumEndDrawing();
    }

    SodiumCloseWindow();
    return 0;
}
