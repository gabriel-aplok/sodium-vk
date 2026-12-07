#include <sodium.h>

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SODIUM_TIMER_EPSILON 1.0e-9
#define SODIUM_SEGMENT_EPSILON 1.0e-5f

static SodiumRectangle sodium_normalized_rect(SodiumRectangle rectangle) {
    if (rectangle.width < 0.0f) {
        rectangle.x += rectangle.width;
        rectangle.width = -rectangle.width;
    }
    if (rectangle.height < 0.0f) {
        rectangle.y += rectangle.height;
        rectangle.height = -rectangle.height;
    }
    return rectangle;
}

static float sodium_clamp_unit(float value) {
    if (!(value > 0.0f)) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

int SodiumRectsOverlap(SodiumRectangle a, SodiumRectangle b) {
    a = sodium_normalized_rect(a);
    b = sodium_normalized_rect(b);
    return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
           b.y < a.y + a.height;
}

int SodiumCirclesOverlap(SodiumVec2 a, float radiusA, SodiumVec2 b, float radiusB) {
    if (!(radiusA >= 0.0f) || !(radiusB >= 0.0f)) {
        return 0;
    }
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float radius = radiusA + radiusB;
    return dx * dx + dy * dy <= radius * radius;
}

int SodiumCircleRectangleOverlap(SodiumVec2 center, float radius, SodiumRectangle rectangle) {
    if (!(radius >= 0.0f)) {
        return 0;
    }
    rectangle = sodium_normalized_rect(rectangle);
    const float right = rectangle.x + rectangle.width;
    const float bottom = rectangle.y + rectangle.height;
    float closestX = center.x;
    float closestY = center.y;
    if (closestX < rectangle.x) {
        closestX = rectangle.x;
    } else if (closestX > right) {
        closestX = right;
    }
    if (closestY < rectangle.y) {
        closestY = rectangle.y;
    } else if (closestY > bottom) {
        closestY = bottom;
    }
    const float dx = center.x - closestX;
    const float dy = center.y - closestY;
    return dx * dx + dy * dy <= radius * radius;
}

int SodiumPointInRectangle(SodiumVec2 point, SodiumRectangle rectangle) {
    if (!isfinite(point.x) || !isfinite(point.y) || !isfinite(rectangle.x) ||
        !isfinite(rectangle.y) || !isfinite(rectangle.width) || !isfinite(rectangle.height)) {
        return 0;
    }
    rectangle = sodium_normalized_rect(rectangle);
    return point.x >= rectangle.x && point.x <= rectangle.x + rectangle.width &&
           point.y >= rectangle.y && point.y <= rectangle.y + rectangle.height;
}

int SodiumPointInCircle(SodiumVec2 point, SodiumVec2 center, float radius) {
    if (!(radius >= 0.0f) || !isfinite(point.x) || !isfinite(point.y) ||
        !isfinite(center.x) || !isfinite(center.y)) {
        return 0;
    }
    const float dx = point.x - center.x;
    const float dy = point.y - center.y;
    return dx * dx + dy * dy <= radius * radius;
}

static float sodium_collision_side(SodiumVec2 a, SodiumVec2 b, SodiumVec2 point) {
    return (b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x);
}

int SodiumPointInTriangle(SodiumVec2 point, SodiumVec2 a, SodiumVec2 b, SodiumVec2 c) {
    if (!isfinite(point.x) || !isfinite(point.y) || !isfinite(a.x) || !isfinite(a.y) ||
        !isfinite(b.x) || !isfinite(b.y) || !isfinite(c.x) || !isfinite(c.y)) {
        return 0;
    }
    const float first = sodium_collision_side(a, b, point);
    const float second = sodium_collision_side(b, c, point);
    const float third = sodium_collision_side(c, a, point);
    const int allPositive = first >= 0.0f && second >= 0.0f && third >= 0.0f;
    const int allNegative = first <= 0.0f && second <= 0.0f && third <= 0.0f;
    return allPositive || allNegative;
}

int SodiumPointNearLine(SodiumVec2 point, SodiumVec2 start, SodiumVec2 end, float threshold) {
    if (!(threshold >= 0.0f) || !isfinite(point.x) || !isfinite(point.y) ||
        !isfinite(start.x) || !isfinite(start.y) || !isfinite(end.x) || !isfinite(end.y)) {
        return 0;
    }
    const SodiumVec2 delta = {end.x - start.x, end.y - start.y};
    const float lengthSquared = delta.x * delta.x + delta.y * delta.y;
    float closestX = start.x;
    float closestY = start.y;
    if (lengthSquared > 0.0f) {
        float amount = ((point.x - start.x) * delta.x + (point.y - start.y) * delta.y) /
                       lengthSquared;
        amount = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
        closestX = start.x + delta.x * amount;
        closestY = start.y + delta.y * amount;
    }
    const float dx = point.x - closestX;
    const float dy = point.y - closestY;
    return dx * dx + dy * dy <= threshold * threshold;
}

SodiumRectangle SodiumGetCollisionRectangle(SodiumRectangle a, SodiumRectangle b) {
    const SodiumRectangle empty = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!isfinite(a.x) || !isfinite(a.y) || !isfinite(a.width) || !isfinite(a.height) ||
        !isfinite(b.x) || !isfinite(b.y) || !isfinite(b.width) || !isfinite(b.height)) {
        return empty;
    }
    a = sodium_normalized_rect(a);
    b = sodium_normalized_rect(b);
    const float left = fmaxf(a.x, b.x);
    const float top = fmaxf(a.y, b.y);
    const float right = fminf(a.x + a.width, b.x + b.width);
    const float bottom = fminf(a.y + a.height, b.y + b.height);
    if (right <= left || bottom <= top) {
        return empty;
    }
    const SodiumRectangle result = {left, top, right - left, bottom - top};
    return result;
}

int SodiumRayRectangleHit(SodiumRay ray, SodiumRectangle rectangle, float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!isfinite(ray.origin.x) || !isfinite(ray.origin.y) || !isfinite(ray.direction.x) ||
        !isfinite(ray.direction.y)) {
        return 0;
    }
    rectangle = sodium_normalized_rect(rectangle);
    const float right = rectangle.x + rectangle.width;
    const float bottom = rectangle.y + rectangle.height;
    if (ray.origin.x >= rectangle.x && ray.origin.x <= right && ray.origin.y >= rectangle.y &&
        ray.origin.y <= bottom) {
        return 1;
    }

    float tMin = 0.0f;
    float tMax = INFINITY;
    const float origins[2] = {ray.origin.x, ray.origin.y};
    const float directions[2] = {ray.direction.x, ray.direction.y};
    const float minimums[2] = {rectangle.x, rectangle.y};
    const float maximums[2] = {right, bottom};
    for (int axis = 0; axis < 2; axis++) {
        if (fabsf(directions[axis]) < 0.000001f) {
            if (origins[axis] < minimums[axis] || origins[axis] > maximums[axis]) {
                return 0;
            }
            continue;
        }
        float first = (minimums[axis] - origins[axis]) / directions[axis];
        float second = (maximums[axis] - origins[axis]) / directions[axis];
        if (first > second) {
            const float swap = first;
            first = second;
            second = swap;
        }
        if (first > tMin) {
            tMin = first;
        }
        if (second < tMax) {
            tMax = second;
        }
        if (tMin > tMax) {
            return 0;
        }
    }
    if (tMax < 0.0f) {
        return 0;
    }
    if (distance != NULL) {
        *distance = tMin >= 0.0f ? tMin : tMax;
    }
    return 1;
}

int SodiumRayCircleHit(SodiumRay ray, SodiumVec2 center, float radius, float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!(radius >= 0.0f) || !isfinite(ray.origin.x) || !isfinite(ray.origin.y) ||
        !isfinite(ray.direction.x) || !isfinite(ray.direction.y)) {
        return 0;
    }
    const float offsetX = ray.origin.x - center.x;
    const float offsetY = ray.origin.y - center.y;
    if (offsetX * offsetX + offsetY * offsetY <= radius * radius) {
        return 1;
    }
    const float a = ray.direction.x * ray.direction.x + ray.direction.y * ray.direction.y;
    if (a <= 0.000001f) {
        return 0;
    }
    const float b = 2.0f * (offsetX * ray.direction.x + offsetY * ray.direction.y);
    const float c = offsetX * offsetX + offsetY * offsetY - radius * radius;
    const float discriminant = b * b - 4.0f * a * c;
    if (discriminant < 0.0f) {
        return 0;
    }
    const float root = sqrtf(discriminant);
    const float first = (-b - root) / (2.0f * a);
    const float second = (-b + root) / (2.0f * a);
    if (first >= 0.0f) {
        if (distance != NULL) {
            *distance = first;
        }
        return 1;
    }
    if (second >= 0.0f) {
        if (distance != NULL) {
            *distance = second;
        }
        return 1;
    }
    return 0;
}

int SodiumSegmentRectangleHit(SodiumVec2 start, SodiumVec2 end, SodiumRectangle rectangle,
                              float* fraction) {
    if (fraction != NULL) {
        *fraction = 0.0f;
    }
    const SodiumRay ray = {start, {end.x - start.x, end.y - start.y}};
    float distance = 0.0f;
    if (!SodiumRayRectangleHit(ray, rectangle, &distance) ||
        distance > 1.0f + SODIUM_SEGMENT_EPSILON) {
        return 0;
    }
    if (fraction != NULL) {
        *fraction = distance < 0.0f ? 0.0f : (distance > 1.0f ? 1.0f : distance);
    }
    return 1;
}

int SodiumSegmentCircleHit(SodiumVec2 start, SodiumVec2 end, SodiumVec2 center, float radius,
                           float* fraction) {
    if (fraction != NULL) {
        *fraction = 0.0f;
    }
    const SodiumRay ray = {start, {end.x - start.x, end.y - start.y}};
    float distance = 0.0f;
    if (!SodiumRayCircleHit(ray, center, radius, &distance) ||
        distance > 1.0f + SODIUM_SEGMENT_EPSILON) {
        return 0;
    }
    if (fraction != NULL) {
        *fraction = distance < 0.0f ? 0.0f : (distance > 1.0f ? 1.0f : distance);
    }
    return 1;
}

#define SODIUM_RAY3D_EPSILON 0.000001f

static float sodium_dot3(SodiumVec3 a, SodiumVec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static int sodium_vec3_finite(SodiumVec3 v) {
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z);
}

int SodiumRay3DSphereHit(SodiumRay3D ray, SodiumVec3 center, float radius, float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!(radius >= 0.0f) || !isfinite(radius) || !sodium_vec3_finite(ray.origin) ||
        !sodium_vec3_finite(ray.direction) || !sodium_vec3_finite(center)) {
        return 0;
    }
    const float a = sodium_dot3(ray.direction, ray.direction);
    if (a <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    const SodiumVec3 offset = {ray.origin.x - center.x, ray.origin.y - center.y,
                               ray.origin.z - center.z};
    const float c = sodium_dot3(offset, offset) - radius * radius;
    if (c <= 0.0f) {
        return 1;
    }
    const float b = 2.0f * sodium_dot3(offset, ray.direction);
    const float discriminant = b * b - 4.0f * a * c;
    if (discriminant < 0.0f) {
        return 0;
    }
    const float t = (-b - sqrtf(discriminant)) / (2.0f * a);
    if (t < 0.0f) {
        return 0;
    }
    if (distance != NULL) {
        *distance = t;
    }
    return 1;
}

int SodiumRay3DPlaneHit(SodiumRay3D ray, SodiumVec3 planePosition, SodiumVec3 planeNormal,
                        float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!sodium_vec3_finite(ray.origin) || !sodium_vec3_finite(ray.direction) ||
        !sodium_vec3_finite(planePosition) || !sodium_vec3_finite(planeNormal) ||
        sodium_dot3(planeNormal, planeNormal) <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    const float denominator = sodium_dot3(ray.direction, planeNormal);
    if (fabsf(denominator) <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    const SodiumVec3 offset = {planePosition.x - ray.origin.x,
                               planePosition.y - ray.origin.y,
                               planePosition.z - ray.origin.z};
    const float t = sodium_dot3(offset, planeNormal) / denominator;
    if (t < 0.0f) {
        return 0;
    }
    if (distance != NULL) {
        *distance = t;
    }
    return 1;
}

static void sodium_bounds3d_order(SodiumVec3* minimum, SodiumVec3* maximum) {
    if (minimum->x > maximum->x) {
        const float temporary = minimum->x;
        minimum->x = maximum->x;
        maximum->x = temporary;
    }
    if (minimum->y > maximum->y) {
        const float temporary = minimum->y;
        minimum->y = maximum->y;
        maximum->y = temporary;
    }
    if (minimum->z > maximum->z) {
        const float temporary = minimum->z;
        minimum->z = maximum->z;
        maximum->z = temporary;
    }
}

int SodiumRay3DBoxHit(SodiumRay3D ray, SodiumBoundingBox box, float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!sodium_vec3_finite(ray.origin) || !sodium_vec3_finite(ray.direction) ||
        !sodium_vec3_finite(box.min) || !sodium_vec3_finite(box.max)) {
        return 0;
    }
    SodiumVec3 minimum = box.min;
    SodiumVec3 maximum = box.max;
    sodium_bounds3d_order(&minimum, &maximum);

    float tMin = 0.0f;
    float tMax = INFINITY;
    const float origins[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
    const float directions[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
    const float minimums[3] = {minimum.x, minimum.y, minimum.z};
    const float maximums[3] = {maximum.x, maximum.y, maximum.z};
    for (int axis = 0; axis < 3; axis++) {
        if (fabsf(directions[axis]) <= SODIUM_RAY3D_EPSILON) {
            if (origins[axis] < minimums[axis] || origins[axis] > maximums[axis]) {
                return 0;
            }
            continue;
        }
        float first = (minimums[axis] - origins[axis]) / directions[axis];
        float second = (maximums[axis] - origins[axis]) / directions[axis];
        if (first > second) {
            const float temporary = first;
            first = second;
            second = temporary;
        }
        if (first > tMin) {
            tMin = first;
        }
        if (second < tMax) {
            tMax = second;
        }
        if (tMin > tMax) {
            return 0;
        }
    }
    if (tMax < 0.0f) {
        return 0;
    }
    if (distance != NULL) {
        *distance = tMin;
    }
    return 1;
}

static int sodium_ray_triangle(const SodiumRay3D* ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c,
                               float* result) {
    const SodiumVec3 edge1 = SodiumVec3Subtract(b, a);
    const SodiumVec3 edge2 = SodiumVec3Subtract(c, a);
    const SodiumVec3 p = SodiumVec3Cross(ray->direction, edge2);
    const float determinant = SodiumVec3Dot(edge1, p);
    if (fabsf(determinant) <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    const float inverse = 1.0f / determinant;
    const SodiumVec3 t = SodiumVec3Subtract(ray->origin, a);
    const float u = SodiumVec3Dot(t, p) * inverse;
    if (u < 0.0f || u > 1.0f) {
        return 0;
    }
    const SodiumVec3 q = SodiumVec3Cross(t, edge1);
    const float v = SodiumVec3Dot(ray->direction, q) * inverse;
    if (v < 0.0f || u + v > 1.0f) {
        return 0;
    }
    const float distance = SodiumVec3Dot(edge2, q) * inverse;
    if (distance < 0.0f) {
        return 0;
    }
    *result = distance;
    return 1;
}

int SodiumRay3DTriangleHit(SodiumRay3D ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c,
                           float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!sodium_vec3_finite(ray.origin) || !sodium_vec3_finite(ray.direction) ||
        !sodium_vec3_finite(a) || !sodium_vec3_finite(b) || !sodium_vec3_finite(c) ||
        SodiumVec3LengthSquared(ray.direction) <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    float hit = 0.0f;
    if (!sodium_ray_triangle(&ray, a, b, c, &hit)) {
        return 0;
    }
    if (distance != NULL) {
        *distance = hit;
    }
    return 1;
}

int SodiumRay3DQuadHit(SodiumRay3D ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c, SodiumVec3 d,
                       float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    if (!sodium_vec3_finite(ray.origin) || !sodium_vec3_finite(ray.direction) ||
        !sodium_vec3_finite(a) || !sodium_vec3_finite(b) || !sodium_vec3_finite(c) ||
        !sodium_vec3_finite(d) || SodiumVec3LengthSquared(ray.direction) <= SODIUM_RAY3D_EPSILON) {
        return 0;
    }
    float first = 0.0f;
    float second = 0.0f;
    const int hitFirst = sodium_ray_triangle(&ray, a, b, c, &first);
    const int hitSecond = sodium_ray_triangle(&ray, a, c, d, &second);
    if (!hitFirst && !hitSecond) {
        return 0;
    }
    const float hit = hitFirst && (!hitSecond || first <= second) ? first : second;
    if (distance != NULL) {
        *distance = hit;
    }
    return 1;
}

float SodiumLerp(float from, float to, float amount) {
    return from + (to - from) * amount;
}

SodiumVec2 SodiumLerpVec2(SodiumVec2 from, SodiumVec2 to, float amount) {
    const SodiumVec2 result = {SodiumLerp(from.x, to.x, amount),
                               SodiumLerp(from.y, to.y, amount)};
    return result;
}

float SodiumEaseValue(SodiumEase ease, float t) {
    t = sodium_clamp_unit(t);
    switch (ease) {
        case SODIUM_EASE_IN_QUAD:
            return t * t;
        case SODIUM_EASE_OUT_QUAD:
            return 1.0f - (1.0f - t) * (1.0f - t);
        case SODIUM_EASE_IN_OUT_QUAD:
            return t < 0.5f ? 2.0f * t * t : 1.0f - powf(-2.0f * t + 2.0f, 2.0f) * 0.5f;
        case SODIUM_EASE_IN_CUBIC:
            return t * t * t;
        case SODIUM_EASE_OUT_CUBIC:
            return 1.0f - powf(1.0f - t, 3.0f);
        case SODIUM_EASE_IN_OUT_CUBIC:
            return t < 0.5f ? 4.0f * t * t * t
                            : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;
        case SODIUM_EASE_IN_SINE:
            return 1.0f - cosf(t * 1.57079633f);
        case SODIUM_EASE_OUT_SINE:
            return sinf(t * 1.57079633f);
        case SODIUM_EASE_IN_OUT_SINE:
            return -(cosf(3.14159265f * t) - 1.0f) * 0.5f;
        case SODIUM_EASE_IN_BACK: {
            const float c1 = 1.70158f;
            return (c1 + 1.0f) * t * t * t - c1 * t * t;
        }
        case SODIUM_EASE_OUT_BACK: {
            const float c1 = 1.70158f;
            const float value = t - 1.0f;
            return 1.0f + (c1 + 1.0f) * value * value * value + c1 * value * value;
        }
        case SODIUM_EASE_IN_OUT_BACK: {
            const float c2 = 1.70158f * 1.525f;
            if (t < 0.5f) {
                const float value = 2.0f * t;
                return value * value * ((c2 + 1.0f) * value - c2) * 0.5f;
            }
            const float value = 2.0f * t - 2.0f;
            return (value * value * ((c2 + 1.0f) * value + c2) + 2.0f) * 0.5f;
        }
        case SODIUM_EASE_LINEAR:
        default:
            return t;
    }
}

void SodiumStartTween(SodiumTween* tween, float from, float to, float duration, SodiumEase ease) {
    if (tween == NULL) {
        return;
    }
    tween->from = from;
    tween->to = to;
    tween->duration = (duration > 0.0f && isfinite(duration)) ? duration : 0.0f;
    tween->elapsed = 0.0f;
    tween->ease = ease;
    tween->running = tween->duration > 0.0f;
    tween->finished = !tween->running;
}

float SodiumGetTweenValue(const SodiumTween* tween) {
    if (tween == NULL) {
        return 0.0f;
    }
    if (tween->duration <= 0.0f) {
        return tween->to;
    }
    const float amount = sodium_clamp_unit(tween->elapsed / tween->duration);
    return SodiumLerp(tween->from, tween->to, SodiumEaseValue(tween->ease, amount));
}

float SodiumUpdateTween(SodiumTween* tween, float deltaTime) {
    if (tween == NULL) {
        return 0.0f;
    }
    if (tween->running && deltaTime > 0.0f && isfinite(deltaTime)) {
        tween->elapsed += deltaTime;
        if (tween->elapsed >= tween->duration) {
            tween->elapsed = tween->duration;
            tween->running = 0;
            tween->finished = 1;
        }
    }
    return SodiumGetTweenValue(tween);
}

int SodiumIsTweenDone(const SodiumTween* tween) {
    return tween != NULL && tween->finished;
}

void SodiumStartVec2Tween(SodiumVec2Tween* tween, SodiumVec2 from, SodiumVec2 to, float duration,
                          SodiumEase ease) {
    if (tween == NULL) {
        return;
    }
    tween->from = from;
    tween->to = to;
    tween->duration = (duration > 0.0f && isfinite(duration)) ? duration : 0.0f;
    tween->elapsed = 0.0f;
    tween->ease = ease;
    tween->running = tween->duration > 0.0f;
    tween->finished = !tween->running;
}

SodiumVec2 SodiumGetVec2TweenValue(const SodiumVec2Tween* tween) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    if (tween == NULL) {
        return result;
    }
    if (tween->duration <= 0.0f) {
        return tween->to;
    }
    const float amount = sodium_clamp_unit(tween->elapsed / tween->duration);
    return SodiumLerpVec2(tween->from, tween->to, SodiumEaseValue(tween->ease, amount));
}

SodiumVec2 SodiumUpdateVec2Tween(SodiumVec2Tween* tween, float deltaTime) {
    if (tween == NULL) {
        SodiumVec2 result;
        result.x = 0.0f;
        result.y = 0.0f;
        return result;
    }
    if (tween->running && deltaTime > 0.0f && isfinite(deltaTime)) {
        tween->elapsed += deltaTime;
        if (tween->elapsed >= tween->duration) {
            tween->elapsed = tween->duration;
            tween->running = 0;
            tween->finished = 1;
        }
    }
    return SodiumGetVec2TweenValue(tween);
}

int SodiumIsVec2TweenDone(const SodiumVec2Tween* tween) {
    return tween != NULL && tween->finished;
}

static int sodium_animation_state_index(const SodiumAnimationStateMachine* machine,
                                        const char* name) {
    for (int index = 0; index < machine->stateCount; index++) {
        const char* stateName = machine->states[index].name;
        if (stateName != NULL && strcmp(stateName, name) == 0) {
            return index;
        }
    }
    return -1;
}

void SodiumInitAnimationStateMachine(SodiumAnimationStateMachine* machine,
                                     const SodiumAnimationState* states, int count) {
    if (machine == NULL) {
        return;
    }
    memset(machine, 0, sizeof *machine);
    machine->current = -1;
    if (states == NULL || count <= 0) {
        return;
    }
    machine->states = states;
    machine->stateCount = count;
}

int SodiumPlayAnimationState(SodiumAnimationStateMachine* machine, const char* name) {
    if (machine == NULL || machine->states == NULL || name == NULL) {
        return 0;
    }
    const int index = sodium_animation_state_index(machine, name);
    if (index < 0) {
        return 0;
    }
    machine->current = index;
    machine->finished = 0;
    SodiumPlaySpriteAnimation(&machine->player, &machine->states[index].animation);
    return 1;
}

void SodiumUpdateAnimationStateMachine(SodiumAnimationStateMachine* machine, float deltaTime) {
    if (machine == NULL || machine->states == NULL || machine->current < 0 ||
        machine->current >= machine->stateCount) {
        return;
    }
    const SodiumAnimationState* state = &machine->states[machine->current];
    SodiumUpdateSpriteAnimation(&machine->player, &state->animation, deltaTime);
    if (state->animation.loop == 0 &&
        (state->animation.frameCount <= 1 || state->animation.frameTime <= 0.0f)) {
        machine->player.playing = 0;
    }
    if (machine->player.playing) {
        return;
    }
    machine->finished = 1;
    if (state->next >= 0 && state->next < machine->stateCount) {
        machine->current = state->next;
        machine->finished = 0;
        SodiumPlaySpriteAnimation(&machine->player, &machine->states[state->next].animation);
    }
}

const char* SodiumGetAnimationStateName(const SodiumAnimationStateMachine* machine, int index) {
    if (machine == NULL || machine->states == NULL || index < 0 ||
        index >= machine->stateCount) {
        return NULL;
    }
    return machine->states[index].name;
}

int SodiumIsAnimationStateFinished(const SodiumAnimationStateMachine* machine) {
    return machine != NULL && machine->finished;
}

int SodiumCollisionLayersMatch(SodiumCollisionLayer a, SodiumCollisionLayer b) {
    return (a.layer & b.mask) != 0 && (b.layer & a.mask) != 0;
}

int SodiumCollisionBodiesOverlap(const SodiumCollisionBody* a, const SodiumCollisionBody* b) {
    if (a == NULL || b == NULL) {
        return 0;
    }
    return SodiumCollisionLayersMatch(a->filter, b->filter) &&
           SodiumRectsOverlap(a->bounds, b->bounds);
}

typedef struct SodiumSpatialCell {
    int* items;
    int count;
    int capacity;
} SodiumSpatialCell;

typedef struct SodiumSpatialItem {
    SodiumRectangle bounds;
    int id;
} SodiumSpatialItem;

struct SodiumSpatialGrid {
    SodiumRectangle bounds;
    int columns;
    int rows;
    SodiumSpatialCell* cells;
    SodiumSpatialItem* items;
    int itemCount;
    int itemCapacity;
    unsigned char* seen;
};

static int sodium_spatial_cell(float value, int count) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= (float)count) {
        return count - 1;
    }
    return (int)value;
}

static int sodium_spatial_cell_reserve(SodiumSpatialCell* cell, int needed) {
    if (needed <= cell->capacity) {
        return 1;
    }
    int capacity = cell->capacity > 0 ? cell->capacity : 4;
    while (capacity < needed) {
        if (capacity > INT_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    int* items = realloc(cell->items, (size_t)capacity * sizeof(int));
    if (items == NULL) {
        return 0;
    }
    cell->items = items;
    cell->capacity = capacity;
    return 1;
}

SodiumSpatialGrid* SodiumCreateSpatialGrid(SodiumRectangle bounds, int columns, int rows) {
    bounds = sodium_normalized_rect(bounds);
    if (!(bounds.width > 0.0f) || !(bounds.height > 0.0f) || !isfinite(bounds.x) ||
        !isfinite(bounds.y) || !isfinite(bounds.width) || !isfinite(bounds.height) ||
        columns <= 0 || rows <= 0 || columns > INT_MAX / rows) {
        return NULL;
    }
    SodiumSpatialGrid* grid = calloc(1, sizeof *grid);
    if (grid == NULL) {
        return NULL;
    }
    grid->cells = calloc((size_t)(columns * rows), sizeof(SodiumSpatialCell));
    if (grid->cells == NULL) {
        free(grid);
        return NULL;
    }
    grid->bounds = bounds;
    grid->columns = columns;
    grid->rows = rows;
    return grid;
}

void SodiumClearSpatialGrid(SodiumSpatialGrid* grid) {
    if (grid == NULL) {
        return;
    }
    for (int index = 0; index < grid->columns * grid->rows; index++) {
        grid->cells[index].count = 0;
    }
    grid->itemCount = 0;
}

void SodiumDestroySpatialGrid(SodiumSpatialGrid* grid) {
    if (grid == NULL) {
        return;
    }
    for (int index = 0; index < grid->columns * grid->rows; index++) {
        free(grid->cells[index].items);
    }
    free(grid->cells);
    free(grid->items);
    free(grid->seen);
    free(grid);
}

static int sodium_spatial_reserve_items(SodiumSpatialGrid* grid, int needed) {
    if (needed <= grid->itemCapacity) {
        return 1;
    }
    int capacity = grid->itemCapacity > 0 ? grid->itemCapacity : 16;
    while (capacity < needed) {
        if (capacity > INT_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    SodiumSpatialItem* items =
        realloc(grid->items, (size_t)capacity * sizeof(SodiumSpatialItem));
    if (items == NULL) {
        return 0;
    }
    unsigned char* seen = realloc(grid->seen, (size_t)capacity);
    if (seen == NULL) {
        /* keep the moved block so the old pointer does not dangle */
        grid->items = items;
        return 0;
    }
    grid->items = items;
    grid->seen = seen;
    grid->itemCapacity = capacity;
    return 1;
}

int SodiumInsertSpatialItem(SodiumSpatialGrid* grid, SodiumRectangle rectangle, int id) {
    if (grid == NULL) {
        return -1;
    }
    rectangle = sodium_normalized_rect(rectangle);
    if (!isfinite(rectangle.x) || !isfinite(rectangle.y) || !isfinite(rectangle.width) ||
        !isfinite(rectangle.height)) {
        return -1;
    }
    if (!sodium_spatial_reserve_items(grid, grid->itemCount + 1)) {
        return -1;
    }
    const int index = grid->itemCount;
    grid->items[index].bounds = rectangle;
    grid->items[index].id = id;
    const float cellWidth = grid->bounds.width / (float)grid->columns;
    const float cellHeight = grid->bounds.height / (float)grid->rows;
    const int minColumn =
        sodium_spatial_cell((rectangle.x - grid->bounds.x) / cellWidth, grid->columns);
    const int maxColumn = sodium_spatial_cell(
        (rectangle.x + rectangle.width - grid->bounds.x) / cellWidth, grid->columns);
    const int minRow =
        sodium_spatial_cell((rectangle.y - grid->bounds.y) / cellHeight, grid->rows);
    const int maxRow = sodium_spatial_cell(
        (rectangle.y + rectangle.height - grid->bounds.y) / cellHeight, grid->rows);
    for (int row = minRow; row <= maxRow; row++) {
        for (int column = minColumn; column <= maxColumn; column++) {
            SodiumSpatialCell* cell = &grid->cells[row * grid->columns + column];
            if (!sodium_spatial_cell_reserve(cell, cell->count + 1)) {
                SodiumClearSpatialGrid(grid);
                return -1;
            }
        }
    }
    for (int row = minRow; row <= maxRow; row++) {
        for (int column = minColumn; column <= maxColumn; column++) {
            SodiumSpatialCell* cell = &grid->cells[row * grid->columns + column];
            cell->items[cell->count++] = index;
        }
    }
    grid->itemCount++;
    return index;
}

int SodiumGetSpatialItemCount(const SodiumSpatialGrid* grid) {
    return grid != NULL ? grid->itemCount : 0;
}

int SodiumGetSpatialItem(const SodiumSpatialGrid* grid, int index, SodiumRectangle* rectangle,
                         int* id) {
    if (grid == NULL || index < 0 || index >= grid->itemCount) {
        return 0;
    }
    if (rectangle != NULL) {
        *rectangle = grid->items[index].bounds;
    }
    if (id != NULL) {
        *id = grid->items[index].id;
    }
    return 1;
}

static int sodium_spatial_query(const SodiumSpatialGrid* grid, SodiumRectangle area,
                                SodiumVec2 center, float radius, int useCircle, int* items,
                                int capacity) {
    if (grid == NULL || capacity <= 0 || items == NULL || grid->itemCount == 0) {
        return 0;
    }
    if (!isfinite(area.x) || !isfinite(area.y) || !isfinite(area.width) ||
        !isfinite(area.height)) {
        return 0;
    }
    area = sodium_normalized_rect(area);
    const float cellWidth = grid->bounds.width / (float)grid->columns;
    const float cellHeight = grid->bounds.height / (float)grid->rows;
    const int minColumn = sodium_spatial_cell((area.x - grid->bounds.x) / cellWidth,
                                              grid->columns);
    const int maxColumn = sodium_spatial_cell(
        (area.x + area.width - grid->bounds.x) / cellWidth, grid->columns);
    const int minRow = sodium_spatial_cell((area.y - grid->bounds.y) / cellHeight,
                                           grid->rows);
    const int maxRow = sodium_spatial_cell(
        (area.y + area.height - grid->bounds.y) / cellHeight, grid->rows);
    memset(grid->seen, 0, (size_t)grid->itemCount);
    int found = 0;
    for (int row = minRow; row <= maxRow; row++) {
        for (int column = minColumn; column <= maxColumn; column++) {
            const SodiumSpatialCell* cell = &grid->cells[row * grid->columns + column];
            for (int item = 0; item < cell->count; item++) {
                const int index = cell->items[item];
                if (grid->seen[index]) {
                    continue;
                }
                grid->seen[index] = 1;
                const SodiumRectangle bounds = grid->items[index].bounds;
                const int match = useCircle
                                      ? SodiumCircleRectangleOverlap(center, radius, bounds)
                                      : SodiumRectsOverlap(bounds, area);
                if (match) {
                    if (found < capacity) {
                        items[found] = index;
                    }
                    found++;
                }
            }
        }
    }
    return found;
}

int SodiumQuerySpatialGrid(const SodiumSpatialGrid* grid, SodiumRectangle area, int* items,
                           int capacity) {
    const SodiumVec2 center = {0.0f, 0.0f};
    return sodium_spatial_query(grid, area, center, 0.0f, 0, items, capacity);
}

int SodiumQuerySpatialCircle(const SodiumSpatialGrid* grid, SodiumVec2 center, float radius,
                             int* items, int capacity) {
    if (!(radius >= 0.0f) || !isfinite(radius) || !isfinite(center.x) || !isfinite(center.y)) {
        return 0;
    }
    const SodiumRectangle area = {center.x - radius, center.y - radius, radius * 2.0f,
                                  radius * 2.0f};
    return sodium_spatial_query(grid, area, center, radius, 1, items, capacity);
}

void SodiumStartTimer(SodiumTimer* timer, double duration, int repeating) {
    if (timer == NULL) {
        return;
    }
    timer->duration = (duration > 0.0 && isfinite(duration)) ? duration : 0.0;
    timer->elapsed = 0.0;
    timer->laps = 0;
    timer->repeating = repeating != 0;
    timer->running = timer->duration > 0.0;
    timer->finished = !timer->running;
}

void SodiumStopTimer(SodiumTimer* timer) {
    if (timer != NULL) {
        timer->running = 0;
    }
}

void SodiumUpdateTimer(SodiumTimer* timer, double deltaTime) {
    if (timer == NULL || !timer->running || !(deltaTime > 0.0) || !isfinite(deltaTime)) {
        return;
    }
    timer->elapsed += deltaTime;
    if (timer->duration <= 0.0) {
        timer->running = 0;
        timer->finished = 1;
        return;
    }
    const double completions =
        floor(timer->elapsed / timer->duration + SODIUM_TIMER_EPSILON);
    if (completions < 1.0) {
        return;
    }
    if (!timer->repeating) {
        timer->elapsed = timer->duration;
        timer->laps = timer->laps < UINT_MAX ? timer->laps + 1 : UINT_MAX;
        timer->running = 0;
        timer->finished = 1;
        return;
    }
    if (completions >= (double)UINT_MAX) {
        timer->laps = UINT_MAX;
    } else if (timer->laps > UINT_MAX - (unsigned int)completions) {
        timer->laps = UINT_MAX;
    } else {
        timer->laps += (unsigned int)completions;
    }
    timer->elapsed -= completions * timer->duration;
    if (timer->elapsed < 0.0) {
        timer->elapsed = 0.0;
    }
}

int SodiumIsTimerRunning(const SodiumTimer* timer) {
    return timer != NULL && timer->running;
}

int SodiumIsTimerDone(const SodiumTimer* timer) {
    return timer != NULL && timer->finished;
}

double SodiumGetTimerProgress(const SodiumTimer* timer) {
    if (timer == NULL) {
        return 0.0;
    }
    if (timer->duration <= 0.0) {
        return timer->finished ? 1.0 : 0.0;
    }
    const double progress = timer->elapsed / timer->duration;
    return progress < 0.0 ? 0.0 : (progress > 1.0 ? 1.0 : progress);
}

double SodiumGetTimerRemaining(const SodiumTimer* timer) {
    if (timer == NULL) {
        return 0.0;
    }
    const double remaining = timer->duration - timer->elapsed;
    return remaining > 0.0 ? remaining : 0.0;
}

SodiumCamera SodiumFollowCamera(SodiumCamera camera, SodiumVec2 target, float responsiveness,
                                float deltaTime) {
    if (!(responsiveness > 0.0f) || !(deltaTime > 0.0f) || !isfinite(responsiveness) ||
        !isfinite(deltaTime) || !isfinite(target.x) || !isfinite(target.y)) {
        return camera;
    }
    const float factor = 1.0f - expf(-responsiveness * deltaTime);
    camera.target.x += (target.x - camera.target.x) * factor;
    camera.target.y += (target.y - camera.target.y) * factor;
    return camera;
}
