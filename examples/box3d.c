#include <sodium.h>

#include <box3d/box3d.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 800
#define WINDOW_TITLE "sodium box3d"
#define SCREENSHOT_FILE "box3d.png"
#define SCREENSHOT_DELAY 180

#define FIXED_STEP (1.0f / 60.0f)
#define SUB_STEP_COUNT 4
#define MAX_STEPS_PER_FRAME 4

#define FIELD_OF_VIEW 55.0f
#define CAMERA_MOVE_SPEED 9.0f
#define CAMERA_LOOK_SENSITIVITY 0.0025f
#define CAMERA_START_POSITION {9.5f, 7.5f, 12.5f}
#define CAMERA_START_TARGET {0.0f, 1.2f, 0.0f}

#define CUBE_HALF 0.5f
#define CUBE_DENSITY 1.0f
#define CUBE_FRICTION 0.6f
#define CUBE_SPAWN_HEIGHT 1.4f
#define STACK_SPACING 1.05f

#define SHOT_RADIUS 0.22f
#define SHOT_SPEED 24.0f
#define SHOT_ORIGIN_OFFSET 0.8f
#define SHOT_DENSITY 2.0f
#define SHOT_RESTITUTION 0.75f
#define MAX_PROJECTILES 24

#define GROUND_HALF 7.0f
#define GROUND_THICKNESS 0.5f
#define LEDGE_HALF 1.5f
#define LEDGE_HEIGHT 0.75f

static const SodiumColor kBackground = {12, 14, 20, 255};
static const SodiumColor kTitle = {230, 235, 245, 255};
static const SodiumColor kHint = {150, 158, 175, 255};
static const SodiumColor kGround = {62, 72, 92, 255};
static const SodiumColor kLedge = {82, 94, 118, 255};
static const SodiumColor kCube = {222, 132, 72, 255};
static const SodiumColor kProjectile = {92, 206, 236, 255};

typedef struct Block {
    b3Vec3 center;
    b3Vec3 half;
    SodiumColor color;
} Block;

typedef struct Projectile {
    b3BodyId body;
    int active;
} Projectile;

static const Block kBlocks[] = {
    {{0.0f, -GROUND_THICKNESS, 0.0f},
     {GROUND_HALF, GROUND_THICKNESS, GROUND_HALF},
     kGround},
    {{3.5f, LEDGE_HEIGHT, 3.5f}, {LEDGE_HALF, LEDGE_HEIGHT, LEDGE_HALF}, kLedge},
    {{-3.5f, LEDGE_HEIGHT, -3.5f}, {LEDGE_HALF, LEDGE_HEIGHT, LEDGE_HALF}, kLedge},
};
#define BLOCK_COUNT ((int)(sizeof kBlocks / sizeof kBlocks[0]))

static const b3Vec3 kCubeSpawns[] = {
    {0.0f, CUBE_SPAWN_HEIGHT, 0.0f},
    {STACK_SPACING, CUBE_SPAWN_HEIGHT, 0.0f},
    {STACK_SPACING * 2.0f, CUBE_SPAWN_HEIGHT, 0.0f},
    {-2.4f, CUBE_SPAWN_HEIGHT, 1.6f},
    {2.2f, CUBE_SPAWN_HEIGHT, -2.0f},
    {-2.0f, CUBE_SPAWN_HEIGHT, -2.4f},
    {0.0f, CUBE_SPAWN_HEIGHT + STACK_SPACING, 0.0f},
    {0.0f, CUBE_SPAWN_HEIGHT + STACK_SPACING * 2.0f, 0.0f},
};
#define CUBE_COUNT ((int)(sizeof kCubeSpawns / sizeof kCubeSpawns[0]))

static SodiumVec3 sodium_from_b3(b3Vec3 v) {
    return (SodiumVec3){v.x, v.y, v.z};
}

static b3Vec3 b3_from_sodium(SodiumVec3 v) {
    return (b3Vec3){v.x, v.y, v.z};
}

/* rotation comes from the solver, so the cube is drawn through a model with an axis angle */
static SodiumModel kCubeModel;

static void draw_rotated_cube(b3BodyId body, SodiumColor color) {
    const b3Pos position = b3Body_GetPosition(body);
    const b3Quat rotation = b3Body_GetRotation(body);
    const float sine = sqrtf(rotation.v.x * rotation.v.x + rotation.v.y * rotation.v.y +
                             rotation.v.z * rotation.v.z);
    SodiumVec3 axis = {0.0f, 1.0f, 0.0f};
    float angle = 0.0f;
    if (sine > 0.00001f) {
        axis = (SodiumVec3){rotation.v.x / sine, rotation.v.y / sine, rotation.v.z / sine};
        angle = 2.0f * atan2f(sine, rotation.s) * (180.0f / 3.14159265358979f);
    }
    SodiumDrawModelEx(kCubeModel, sodium_from_b3(position), axis, angle, CUBE_HALF * 2.0f,
                      color);
}

static b3BodyId create_block(b3WorldId world, const Block* block) {
    b3BodyDef bodyDef = b3DefaultBodyDef();
    bodyDef.position = block->center;
    const b3BodyId body = b3CreateBody(world, &bodyDef);

    b3BoxHull hull = b3MakeBoxHull(block->half.x, block->half.y, block->half.z);
    b3ShapeDef shapeDef = b3DefaultShapeDef();
    shapeDef.baseMaterial.friction = CUBE_FRICTION;
    b3CreateHullShape(body, &shapeDef, &hull.base);
    return body;
}

static b3BodyId create_cube(b3WorldId world, b3Vec3 position) {
    b3BodyDef bodyDef = b3DefaultBodyDef();
    bodyDef.type = b3_dynamicBody;
    bodyDef.position = position;
    const b3BodyId body = b3CreateBody(world, &bodyDef);

    b3BoxHull hull = b3MakeCubeHull(CUBE_HALF);
    b3ShapeDef shapeDef = b3DefaultShapeDef();
    shapeDef.density = CUBE_DENSITY;
    shapeDef.baseMaterial.friction = CUBE_FRICTION;
    b3CreateHullShape(body, &shapeDef, &hull.base);
    return body;
}

static void destroy_projectile(Projectile* projectile) {
    if (projectile->active) {
        b3DestroyBody(projectile->body);
        projectile->active = 0;
    }
}

static void spawn_projectile(b3WorldId world, Projectile* projectiles, int* cursor,
                             SodiumVec3 origin, SodiumVec3 direction) {
    Projectile* projectile = &projectiles[*cursor];
    destroy_projectile(projectile);

    b3BodyDef bodyDef = b3DefaultBodyDef();
    bodyDef.type = b3_dynamicBody;
    bodyDef.position = b3_from_sodium(origin);
    bodyDef.linearVelocity = b3_from_sodium(SodiumVec3Scale(direction, SHOT_SPEED));
    bodyDef.isBullet = true;
    projectile->body = b3CreateBody(world, &bodyDef);
    projectile->active = 1;

    b3Sphere sphere = {{0.0f, 0.0f, 0.0f}, SHOT_RADIUS};
    b3ShapeDef shapeDef = b3DefaultShapeDef();
    shapeDef.density = SHOT_DENSITY;
    shapeDef.baseMaterial.friction = CUBE_FRICTION;
    shapeDef.baseMaterial.restitution = SHOT_RESTITUTION;
    b3CreateSphereShape(projectile->body, &shapeDef, &sphere);

    *cursor = (*cursor + 1) % MAX_PROJECTILES;
}

int main(int argc, char** argv) {
    const char* screenshotPath = argc > 1 ? argv[1] : NULL;
    if (screenshotPath != NULL) {
        remove(screenshotPath);
    }

    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE)) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }
    SodiumSetTargetFPS(60);

    b3WorldDef worldDef = b3DefaultWorldDef();
    worldDef.gravity = (b3Vec3){0.0f, -10.0f, 0.0f};
    const b3WorldId world = b3CreateWorld(&worldDef);

    for (int index = 0; index < BLOCK_COUNT; index++) {
        create_block(world, &kBlocks[index]);
    }
    b3BodyId cubeBodies[CUBE_COUNT];
    for (int index = 0; index < CUBE_COUNT; index++) {
        cubeBodies[index] = create_cube(world, kCubeSpawns[index]);
    }

    SodiumMesh cubeMesh = SodiumGenMeshCube(1.0f, 1.0f, 1.0f);
    kCubeModel = SodiumLoadModelFromMesh(cubeMesh);
    if (kCubeModel.id == 0) {
        fprintf(stderr, "cube model failed: %s\n", SodiumGetLastError());
    }

    Projectile projectiles[MAX_PROJECTILES];
    memset(projectiles, 0, sizeof projectiles);
    int projectileCursor = 0;

    SodiumCamera3D camera;
    camera.position = (SodiumVec3)CAMERA_START_POSITION;
    camera.target = (SodiumVec3)CAMERA_START_TARGET;
    camera.up = (SodiumVec3){0.0f, 1.0f, 0.0f};
    camera.fovy = FIELD_OF_VIEW;
    camera.projection = SODIUM_PROJECTION_PERSPECTIVE;
    SodiumDisableCursor();

    SodiumSetLightDirection3D(SodiumVec3Normalize((SodiumVec3){-0.4f, -1.0f, -0.35f}));
    SodiumSetLightAmbient3D(0.35f);

    float accumulator = 0.0f;
    int frame = 0;
    while (!SodiumWindowShouldClose()) {
        if (SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }
        const float delta = (float)SodiumGetFrameTime();
        accumulator += delta;
        int steps = 0;
        while (accumulator >= FIXED_STEP && steps < MAX_STEPS_PER_FRAME) {
            b3World_Step(world, FIXED_STEP, SUB_STEP_COUNT);
            accumulator -= FIXED_STEP;
            steps++;
        }
        if (steps == MAX_STEPS_PER_FRAME) {
            accumulator = 0.0f;
        }

        SodiumCamera3DInput input = {0};
        input.mouseDelta = SodiumGetMouseDelta();
        input.forward = (float)(SodiumIsKeyDown(SODIUM_KEY_W) ? 1 : 0) -
                        (float)(SodiumIsKeyDown(SODIUM_KEY_S) ? 1 : 0);
        input.right = (float)(SodiumIsKeyDown(SODIUM_KEY_D) ? 1 : 0) -
                      (float)(SodiumIsKeyDown(SODIUM_KEY_A) ? 1 : 0);
        input.up = (float)(SodiumIsKeyDown(SODIUM_KEY_SPACE) ? 1 : 0) -
                   (float)(SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) ? 1 : 0);
        input.boost = SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT);
        camera = SodiumUpdateCameraFree(camera, input, delta, CAMERA_MOVE_SPEED,
                                        CAMERA_LOOK_SENSITIVITY);

        const SodiumVec3 forward =
            SodiumVec3Normalize(SodiumVec3Subtract(camera.target, camera.position));
        if (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT)) {
            const SodiumVec3 origin =
                SodiumVec3Add(camera.position, SodiumVec3Scale(forward, SHOT_ORIGIN_OFFSET));
            spawn_projectile(world, projectiles, &projectileCursor, origin, forward);
        }

        int projectileCount = 0;
        for (int index = 0; index < MAX_PROJECTILES; index++) {
            if (projectiles[index].active) {
                projectileCount++;
            }
        }

        SodiumBeginDrawing();
        SodiumClearBackground(kBackground);
        SodiumBeginMode3D(camera);

        for (int index = 0; index < BLOCK_COUNT; index++) {
            const Block* block = &kBlocks[index];
            SodiumDrawCube(sodium_from_b3(block->center), block->half.x * 2.0f,
                           block->half.y * 2.0f, block->half.z * 2.0f, block->color);
            SodiumDrawCubeWires(sodium_from_b3(block->center), block->half.x * 2.0f,
                                block->half.y * 2.0f, block->half.z * 2.0f, kHint);
        }

        for (int index = 0; index < CUBE_COUNT; index++) {
            draw_rotated_cube(cubeBodies[index], kCube);
        }

        for (int index = 0; index < MAX_PROJECTILES; index++) {
            if (!projectiles[index].active) {
                continue;
            }
            const b3Pos position = b3Body_GetPosition(projectiles[index].body);
            SodiumDrawSphere(sodium_from_b3(position), SHOT_RADIUS, kProjectile);
        }

        SodiumEndMode3D();

        const int bodyCount = BLOCK_COUNT + CUBE_COUNT + projectileCount;
        char line[128];
        SodiumDrawText("box3d physics playground", 32.0f, 24.0f, 24.0f, kTitle);
        SodiumDrawText("wasd move  mouse look  space and ctrl move up and down  shift boosts",
                       32.0f, 58.0f, 14.0f, kHint);
        SodiumDrawText("left click shoots a sphere  s saves a screenshot  esc quits", 32.0f,
                       80.0f, 14.0f, kHint);
        snprintf(line, sizeof line, "bodies %d  projectiles %d", bodyCount, projectileCount);
        SodiumDrawText(line, 32.0f, 106.0f, 14.0f, kTitle);

        if (SodiumIsKeyPressed(SODIUM_KEY_S) ||
            (screenshotPath != NULL && frame == SCREENSHOT_DELAY)) {
            if (!SodiumTakeScreenshot(screenshotPath != NULL ? screenshotPath : SCREENSHOT_FILE)) {
                fprintf(stderr, "screenshot failed: %s\n", SodiumGetLastError());
            }
        }
        SodiumEndDrawing();

        if (screenshotPath != NULL && SodiumFileExists(screenshotPath)) {
            break;
        }
        frame++;
    }

    b3DestroyWorld(world);
    if (kCubeModel.id != 0) {
        SodiumUnloadModel(kCubeModel);
    }
    SodiumCloseWindow();
    return 0;
}
