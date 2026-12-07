#include <sodium.h>

#include <math.h>
#include <stdio.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 640
#define GRID_COLUMNS 48
#define GRID_ROWS 28
#define GRID_WIDTH 900.0f
#define GRID_HEIGHT 500.0f
#define SCREENSHOT_FILE "mesh.png"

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

typedef struct Grid {
    SodiumMeshVertex vertices[GRID_COLUMNS * GRID_ROWS * 6];
    int count;
} Grid;

static void append_vertex(Grid* grid, float x, float y, float u, float v, SodiumColor color) {
    SodiumMeshVertex* vertex = &grid->vertices[grid->count++];
    vertex->x = x;
    vertex->y = y;
    vertex->u = u;
    vertex->v = v;
    vertex->color = color;
}

static SodiumVec2 wave_point(float x, float y, float time) {
    SodiumVec2 point;
    point.x = x;
    point.y = y + sinf(x * 0.018f + time) * cosf(y * 0.02f - time * 0.7f) * 26.0f;
    return point;
}

static void build_grid(Grid* grid, float time) {
    grid->count = 0;
    const float cellWidth = GRID_WIDTH / (float)GRID_COLUMNS;
    const float cellHeight = GRID_HEIGHT / (float)GRID_ROWS;
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int column = 0; column < GRID_COLUMNS; column++) {
            const float x0 = -GRID_WIDTH * 0.5f + (float)column * cellWidth;
            const float y0 = -GRID_HEIGHT * 0.5f + (float)row * cellHeight;
            const float x1 = x0 + cellWidth;
            const float y1 = y0 + cellHeight;
            const float u0 = (float)column / (float)GRID_COLUMNS;
            const float v0 = (float)row / (float)GRID_ROWS;
            const float u1 = (float)(column + 1) / (float)GRID_COLUMNS;
            const float v1 = (float)(row + 1) / (float)GRID_ROWS;

            const SodiumVec2 p00 = wave_point(x0, y0, time);
            const SodiumVec2 p10 = wave_point(x1, y0, time);
            const SodiumVec2 p11 = wave_point(x1, y1, time);
            const SodiumVec2 p01 = wave_point(x0, y1, time);

            const float lift0 = (p00.y - y0) / 26.0f;
            const float lift1 = (p10.y - y0) / 26.0f;
            const float lift2 = (p11.y - y1) / 26.0f;
            const float lift3 = (p01.y - y1) / 26.0f;
            const unsigned char b0 = (unsigned char)(200 + 30 * lift0);
            const unsigned char b1 = (unsigned char)(200 + 30 * lift1);
            const unsigned char b2 = (unsigned char)(200 + 30 * lift2);
            const unsigned char b3 = (unsigned char)(200 + 30 * lift3);
            const SodiumColor c0 = {b0, b0, b0, 255};
            const SodiumColor c1 = {b1, b1, b1, 255};
            const SodiumColor c2 = {b2, b2, b2, 255};
            const SodiumColor c3 = {b3, b3, b3, 255};

            append_vertex(grid, p00.x, p00.y, u0, v0, c0);
            append_vertex(grid, p10.x, p10.y, u1, v0, c1);
            append_vertex(grid, p11.x, p11.y, u1, v1, c2);
            append_vertex(grid, p00.x, p00.y, u0, v0, c0);
            append_vertex(grid, p11.x, p11.y, u1, v1, c2);
            append_vertex(grid, p01.x, p01.y, u0, v1, c3);
        }
    }
}

int main(void) {
    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium mesh")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    const char* checkerPath = find_asset("checker.png");
    const SodiumTexture checker =
        checkerPath != NULL ? SodiumLoadTexture(checkerPath) : (SodiumTexture){0};
    if (checker.id == 0) {
        fprintf(stderr, "texture failed: %s\n", SodiumGetLastError());
    }

    static Grid grid;
    const SodiumCamera camera = {{WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f}, {0.0f, 0.0f},
                                 0.0f, 1.0f};

    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float time = (float)SodiumGetTime();

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){10, 12, 18, 255});

        SodiumBeginCamera(camera);
        build_grid(&grid, time);
        if (checker.id != 0) {
            SodiumDrawMesh(grid.vertices, grid.count, checker,
                           (SodiumColor){200, 220, 255, 255});
        }

        const SodiumVec2 center = {0.0f, 0.0f};
        const float angle = time * 1.4f;
        SodiumMeshVertex triangle[3];
        const SodiumColor colors[3] = {
            {255, 90, 90, 255}, {90, 255, 140, 255}, {90, 140, 255, 255}};
        for (int index = 0; index < 3; index++) {
            const float localAngle = angle + (float)index * 2.0943951f;
            const float radius = index == 0 ? 90.0f : 70.0f;
            triangle[index].x = center.x + cosf(localAngle) * radius;
            triangle[index].y = center.y + sinf(localAngle) * radius - 230.0f;
            triangle[index].u = 0.5f;
            triangle[index].v = 0.5f;
            triangle[index].color = colors[index];
        }
        SodiumDrawMesh(triangle, 3, (SodiumTexture){0}, (SodiumColor){255, 255, 255, 255});
        SodiumEndCamera();

        SodiumDrawRectangle(0.0f, 0.0f, (float)WINDOW_WIDTH, 64.0f,
                            (SodiumColor){10, 12, 18, 230});
        SodiumDrawRectangle(0.0f, (float)WINDOW_HEIGHT - 50.0f, (float)WINDOW_WIDTH, 50.0f,
                            (SodiumColor){10, 12, 18, 230});
        SodiumDrawText("SodiumDrawMesh: one textured grid and one vertex colored triangle",
                       24.0f, 24.0f, 13.0f, (SodiumColor){220, 225, 240, 255});
        SodiumDrawText("the grid is rebuilt every frame from 8064 vertices", 24.0f, 44.0f,
                       12.0f, (SodiumColor){140, 148, 165, 255});
        SodiumDrawText("s saves mesh.png", 24.0f, WINDOW_HEIGHT - 36.0f, 12.0f,
                       (SodiumColor){140, 148, 165, 255});

        if (SodiumIsKeyPressed(SODIUM_KEY_S)) {
            SodiumTakeScreenshot(SCREENSHOT_FILE);
        }

        SodiumEndDrawing();
    }

    if (checker.id != 0) {
        SodiumUnloadTexture(checker);
    }
    SodiumCloseWindow();
    return 0;
}
