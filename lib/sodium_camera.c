#include "sodium.h"

#include <math.h>

#define SODIUM_CAMERA_PI 3.14159265358979323846f
#define SODIUM_CAMERA3D_MAX_PITCH 1.48352986f
#define SODIUM_CAMERA_MIN_LENGTH 0.000001f
#define SODIUM_CAMERA3D_MIN_DISTANCE 0.01f
#define SODIUM_CAMERA3D_DEFAULT_DISTANCE 1.0f
#define SODIUM_CAMERA3D_BOOST 2.0f

static int sodium_camera2d_valid(const SodiumCamera* camera) {
    return isfinite(camera->offset.x) && isfinite(camera->offset.y) &&
           isfinite(camera->target.x) && isfinite(camera->target.y) &&
           isfinite(camera->rotation) && isfinite(camera->zoom);
}

static int sodium_camera3d_valid(const SodiumCamera3D* camera) {
    return isfinite(camera->position.x) && isfinite(camera->position.y) &&
           isfinite(camera->position.z) && isfinite(camera->target.x) &&
           isfinite(camera->target.y) && isfinite(camera->target.z) &&
           isfinite(camera->up.x) && isfinite(camera->up.y) && isfinite(camera->up.z) &&
           isfinite(camera->fovy);
}

static int sodium_camera3d_input_valid(const SodiumCamera3DInput* input) {
    return isfinite(input->mouseDelta.x) && isfinite(input->mouseDelta.y) &&
           isfinite(input->wheel) && isfinite(input->forward) && isfinite(input->right) &&
           isfinite(input->up);
}

static int sodium_camera3d_params_valid(float deltaTime, float moveSpeed,
                                        float lookSensitivity) {
    return isfinite(deltaTime) && deltaTime >= 0.0f && isfinite(moveSpeed) &&
           moveSpeed >= 0.0f && isfinite(lookSensitivity) && lookSensitivity >= 0.0f;
}

static SodiumVec3 sodium_camera3d_up(const SodiumCamera3D* camera) {
    SodiumVec3 up = SodiumVec3Normalize(camera->up);
    if (!(SodiumVec3LengthSquared(up) > SODIUM_CAMERA_MIN_LENGTH)) {
        up = (SodiumVec3){0.0f, 1.0f, 0.0f};
    }
    return up;
}

static SodiumVec3 sodium_camera3d_forward(float yaw, float pitch) {
    const SodiumVec3 forward = {-cosf(pitch) * sinf(yaw), -sinf(pitch),
                                -cosf(pitch) * cosf(yaw)};
    return forward;
}

static SodiumVec3 sodium_camera3d_offset(float yaw, float pitch, float distance) {
    const SodiumVec3 offset = {cosf(pitch) * sinf(yaw) * distance, sinf(pitch) * distance,
                               cosf(pitch) * cosf(yaw) * distance};
    return offset;
}

static float sodium_camera3d_view(const SodiumCamera3D* camera, SodiumVec3* forward) {
    const SodiumVec3 delta = SodiumVec3Subtract(camera->target, camera->position);
    const float distance = SodiumVec3Length(delta);
    if (!(distance > SODIUM_CAMERA_MIN_LENGTH)) {
        *forward = (SodiumVec3){0.0f, 0.0f, -1.0f};
        return SODIUM_CAMERA3D_DEFAULT_DISTANCE;
    }
    *forward = SodiumVec3Scale(delta, 1.0f / distance);
    return distance;
}

static void sodium_camera3d_angles(SodiumVec3 forward, float* yaw, float* pitch) {
    forward = SodiumVec3Normalize(forward);
    *pitch = asinf(SodiumClamp(-forward.y, -1.0f, 1.0f));
    *yaw = atan2f(-forward.x, -forward.z);
}

static void sodium_camera3d_rotate(float* yaw, float* pitch, SodiumVec2 delta,
                                   float sensitivity) {
    *yaw -= delta.x * sensitivity;
    *pitch += delta.y * sensitivity;
    *pitch = SodiumClamp(*pitch, -SODIUM_CAMERA3D_MAX_PITCH, SODIUM_CAMERA3D_MAX_PITCH);
    if (*yaw > SODIUM_CAMERA_PI) {
        *yaw -= 2.0f * SODIUM_CAMERA_PI;
    } else if (*yaw < -SODIUM_CAMERA_PI) {
        *yaw += 2.0f * SODIUM_CAMERA_PI;
    }
}

static float sodium_camera3d_step(const SodiumCamera3DInput* input, float deltaTime,
                                  float moveSpeed) {
    const float boost = input->boost ? SODIUM_CAMERA3D_BOOST : 1.0f;
    return moveSpeed * deltaTime * boost;
}

SodiumCamera SodiumPanCamera(SodiumCamera camera, SodiumVec2 delta) {
    if (!sodium_camera2d_valid(&camera) || !isfinite(delta.x) || !isfinite(delta.y)) {
        return camera;
    }
    camera.target.x += delta.x;
    camera.target.y += delta.y;
    return camera;
}

SodiumCamera SodiumZoomCamera(SodiumCamera camera, SodiumVec2 screenPoint, float amount,
                              float minZoom, float maxZoom) {
    if (!sodium_camera2d_valid(&camera) || !isfinite(screenPoint.x) ||
        !isfinite(screenPoint.y) || !isfinite(amount) || !(amount > 0.0f) ||
        !isfinite(minZoom) || !isfinite(maxZoom) || !(minZoom > 0.0f) ||
        !(maxZoom > 0.0f)) {
        return camera;
    }
    if (minZoom > maxZoom) {
        const float temporary = minZoom;
        minZoom = maxZoom;
        maxZoom = temporary;
    }
    const float previousZoom = camera.zoom != 0.0f ? camera.zoom : 1.0f;
    const float nextZoom = SodiumClamp(previousZoom * amount, minZoom, maxZoom);
    if (nextZoom == previousZoom) {
        return camera;
    }
    const SodiumVec2 world = SodiumScreenToWorld(camera, screenPoint);
    const float ratio = previousZoom / nextZoom;
    camera.target.x = world.x + (camera.target.x - world.x) * ratio;
    camera.target.y = world.y + (camera.target.y - world.y) * ratio;
    camera.zoom = nextZoom;
    return camera;
}

SodiumCamera SodiumClampCamera(SodiumCamera camera, SodiumRectangle bounds, SodiumVec2 viewport) {
    if (!sodium_camera2d_valid(&camera) || !isfinite(bounds.x) || !isfinite(bounds.y) ||
        !isfinite(bounds.width) || !isfinite(bounds.height) || !isfinite(viewport.x) ||
        !isfinite(viewport.y) || !(viewport.x > 0.0f) || !(viewport.y > 0.0f)) {
        return camera;
    }
    float left = bounds.x;
    float top = bounds.y;
    float width = bounds.width;
    float height = bounds.height;
    if (width < 0.0f) {
        left += width;
        width = -width;
    }
    if (height < 0.0f) {
        top += height;
        height = -height;
    }
    const float zoom = fabsf(camera.zoom) > SODIUM_CAMERA_MIN_LENGTH ? fabsf(camera.zoom) : 1.0f;
    const float halfWidth = viewport.x / (2.0f * zoom);
    const float halfHeight = viewport.y / (2.0f * zoom);
    const float radians = camera.rotation * (SODIUM_CAMERA_PI / 180.0f);
    const float cosine = fabsf(cosf(radians));
    const float sine = fabsf(sinf(radians));
    const float extentX = halfWidth * cosine + halfHeight * sine;
    const float extentY = halfWidth * sine + halfHeight * cosine;
    if (width <= 2.0f * extentX) {
        camera.target.x = left + width * 0.5f;
    } else {
        camera.target.x = SodiumClamp(camera.target.x, left + extentX, left + width - extentX);
    }
    if (height <= 2.0f * extentY) {
        camera.target.y = top + height * 0.5f;
    } else {
        camera.target.y = SodiumClamp(camera.target.y, top + extentY, top + height - extentY);
    }
    return camera;
}

SodiumCamera3D SodiumUpdateCameraFree(SodiumCamera3D camera, SodiumCamera3DInput input,
                                      float deltaTime, float moveSpeed, float lookSensitivity) {
    if (!sodium_camera3d_valid(&camera) || !sodium_camera3d_input_valid(&input) ||
        !sodium_camera3d_params_valid(deltaTime, moveSpeed, lookSensitivity)) {
        return camera;
    }
    SodiumVec3 forward;
    const float distance = sodium_camera3d_view(&camera, &forward);
    float yaw;
    float pitch;
    sodium_camera3d_angles(forward, &yaw, &pitch);
    sodium_camera3d_rotate(&yaw, &pitch, input.mouseDelta, lookSensitivity);
    forward = sodium_camera3d_forward(yaw, pitch);
    const SodiumVec3 up = sodium_camera3d_up(&camera);
    SodiumVec3 right = SodiumVec3Normalize(SodiumVec3Cross(forward, up));
    if (!(SodiumVec3LengthSquared(right) > SODIUM_CAMERA_MIN_LENGTH)) {
        right = SodiumVec3Normalize(SodiumVec3Cross(forward, (SodiumVec3){1.0f, 0.0f, 0.0f}));
    }
    SodiumVec3 upAxis = SodiumVec3Normalize(SodiumVec3Cross(right, forward));
    if (!(SodiumVec3LengthSquared(upAxis) > SODIUM_CAMERA_MIN_LENGTH)) {
        upAxis = up;
    }
    const float step = sodium_camera3d_step(&input, deltaTime, moveSpeed);
    SodiumVec3 movement = SodiumVec3Scale(forward, input.forward * step);
    movement = SodiumVec3Add(movement, SodiumVec3Scale(right, input.right * step));
    movement = SodiumVec3Add(movement, SodiumVec3Scale(upAxis, input.up * step));
    movement = SodiumVec3Add(movement, SodiumVec3Scale(forward, input.wheel));
    camera.position = SodiumVec3Add(camera.position, movement);
    camera.target = SodiumVec3Add(camera.position, SodiumVec3Scale(forward, distance));
    camera.up = up;
    return camera;
}

SodiumCamera3D SodiumUpdateCameraFirstPerson(SodiumCamera3D camera, SodiumCamera3DInput input,
                                             float deltaTime, float moveSpeed,
                                             float lookSensitivity) {
    if (!sodium_camera3d_valid(&camera) || !sodium_camera3d_input_valid(&input) ||
        !sodium_camera3d_params_valid(deltaTime, moveSpeed, lookSensitivity)) {
        return camera;
    }
    SodiumVec3 forward;
    const float distance = sodium_camera3d_view(&camera, &forward);
    float yaw;
    float pitch;
    sodium_camera3d_angles(forward, &yaw, &pitch);
    sodium_camera3d_rotate(&yaw, &pitch, input.mouseDelta, lookSensitivity);
    forward = sodium_camera3d_forward(yaw, pitch);
    const SodiumVec3 up = sodium_camera3d_up(&camera);
    SodiumVec3 horizontal = SodiumVec3Normalize((SodiumVec3){forward.x, 0.0f, forward.z});
    if (!(SodiumVec3LengthSquared(horizontal) > SODIUM_CAMERA_MIN_LENGTH)) {
        horizontal = (SodiumVec3){0.0f, 0.0f, -1.0f};
    }
    SodiumVec3 right = SodiumVec3Normalize(SodiumVec3Cross(horizontal, up));
    if (!(SodiumVec3LengthSquared(right) > SODIUM_CAMERA_MIN_LENGTH)) {
        right = (SodiumVec3){-horizontal.z, 0.0f, horizontal.x};
    }
    const float step = sodium_camera3d_step(&input, deltaTime, moveSpeed);
    SodiumVec3 movement = SodiumVec3Scale(horizontal, input.forward * step);
    movement = SodiumVec3Add(movement, SodiumVec3Scale(right, input.right * step));
    movement = SodiumVec3Add(movement, SodiumVec3Scale(up, input.up * step));
    movement = SodiumVec3Add(movement, SodiumVec3Scale(horizontal, input.wheel));
    camera.position = SodiumVec3Add(camera.position, movement);
    camera.target = SodiumVec3Add(camera.position, SodiumVec3Scale(forward, distance));
    camera.up = up;
    return camera;
}

SodiumCamera3D SodiumUpdateCameraThirdPerson(SodiumCamera3D camera, SodiumCamera3DInput input,
                                             float deltaTime, float moveSpeed,
                                             float lookSensitivity) {
    if (!sodium_camera3d_valid(&camera) || !sodium_camera3d_input_valid(&input) ||
        !sodium_camera3d_params_valid(deltaTime, moveSpeed, lookSensitivity)) {
        return camera;
    }
    SodiumVec3 forward;
    float distance = sodium_camera3d_view(&camera, &forward);
    float yaw;
    float pitch;
    sodium_camera3d_angles(forward, &yaw, &pitch);
    sodium_camera3d_rotate(&yaw, &pitch, input.mouseDelta, lookSensitivity);
    const SodiumVec3 up = sodium_camera3d_up(&camera);
    const SodiumVec3 horizontal = {-sinf(yaw), 0.0f, -cosf(yaw)};
    const SodiumVec3 right = {-horizontal.z, 0.0f, horizontal.x};
    const float step = sodium_camera3d_step(&input, deltaTime, moveSpeed);
    SodiumVec3 movement = SodiumVec3Scale(horizontal, input.forward * step);
    movement = SodiumVec3Add(movement, SodiumVec3Scale(right, input.right * step));
    movement = SodiumVec3Add(movement, SodiumVec3Scale(up, input.up * step));
    camera.target = SodiumVec3Add(camera.target, movement);
    distance = fmaxf(SODIUM_CAMERA3D_MIN_DISTANCE, distance - input.wheel);
    camera.position =
        SodiumVec3Add(camera.target, sodium_camera3d_offset(yaw, pitch, distance));
    camera.up = up;
    return camera;
}

SodiumCamera3D SodiumUpdateCameraOrbital(SodiumCamera3D camera, SodiumCamera3DInput input,
                                         float lookSensitivity) {
    if (!sodium_camera3d_valid(&camera) || !sodium_camera3d_input_valid(&input) ||
        !isfinite(lookSensitivity) || lookSensitivity < 0.0f) {
        return camera;
    }
    SodiumVec3 forward;
    float distance = sodium_camera3d_view(&camera, &forward);
    float yaw;
    float pitch;
    sodium_camera3d_angles(forward, &yaw, &pitch);
    sodium_camera3d_rotate(&yaw, &pitch, input.mouseDelta, lookSensitivity);
    distance = fmaxf(SODIUM_CAMERA3D_MIN_DISTANCE, distance - input.wheel);
    camera.position =
        SodiumVec3Add(camera.target, sodium_camera3d_offset(yaw, pitch, distance));
    camera.up = sodium_camera3d_up(&camera);
    return camera;
}
