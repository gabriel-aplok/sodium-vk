#include "sodium.h"

#include <math.h>
#include <string.h>

#define SODIUM_MATH_PI 3.14159265358979323846f
#define SODIUM_MATH_MIN_LENGTH 0.000001f
#define SODIUM_MATH_EPSILON 0.000001f

_Static_assert(sizeof(SodiumMatrix) == 16 * sizeof(float), "SodiumMatrix must hold 16 floats");
_Static_assert(sizeof(SodiumFloat16) == 16 * sizeof(float), "SodiumFloat16 must hold 16 floats");

static void sodium_move_towards(const float* from, const float* to, float* out, int count,
                                float maxDistance) {
    const size_t bytes = (size_t)count * sizeof(float);
    if (!(maxDistance > 0.0f) || !isfinite(maxDistance)) {
        memcpy(out, from, bytes);
        return;
    }
    float delta[4];
    float squared = 0.0f;
    for (int index = 0; index < count; index++) {
        delta[index] = to[index] - from[index];
        squared += delta[index] * delta[index];
    }
    const float distance = sqrtf(squared);
    if (distance <= maxDistance || !(distance > SODIUM_MATH_MIN_LENGTH)) {
        memcpy(out, to, bytes);
        return;
    }
    const float scale = maxDistance / distance;
    for (int index = 0; index < count; index++) {
        out[index] = from[index] + delta[index] * scale;
    }
}

static SodiumMatrix sodium_matrix_rotate_axis(float angle, int axis) {
    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    SodiumMatrix matrix = SodiumMatrixIdentity();
    if (axis == 0) {
        matrix.m5 = cosine;
        matrix.m6 = sine;
        matrix.m9 = -sine;
        matrix.m10 = cosine;
    } else if (axis == 1) {
        matrix.m0 = cosine;
        matrix.m2 = -sine;
        matrix.m8 = sine;
        matrix.m10 = cosine;
    } else {
        matrix.m0 = cosine;
        matrix.m1 = sine;
        matrix.m4 = -sine;
        matrix.m5 = cosine;
    }
    return matrix;
}

static float sodium_matrix_element(const float values[16], int row, int column) {
    return values[column * 4 + row];
}

static void sodium_matrix_to_rows(SodiumMatrix matrix, float rows[16]) {
    float values[16];
    memcpy(values, &matrix, sizeof values);
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            rows[row * 4 + column] = sodium_matrix_element(values, row, column);
        }
    }
}

static float sodium_det3(const float values[9]) {
    return values[0] * (values[4] * values[8] - values[5] * values[7]) -
           values[1] * (values[3] * values[8] - values[5] * values[6]) +
           values[2] * (values[3] * values[7] - values[4] * values[6]);
}

static float sodium_minor3(const float rows[16], int skipRow, int skipColumn) {
    float minor[9];
    int index = 0;
    for (int row = 0; row < 4; row++) {
        if (row == skipRow) {
            continue;
        }
        for (int column = 0; column < 4; column++) {
            if (column == skipColumn) {
                continue;
            }
            minor[index++] = rows[row * 4 + column];
        }
    }
    return sodium_det3(minor);
}

float SodiumDegreesToRadians(float degrees) {
    return degrees * (SODIUM_MATH_PI / 180.0f);
}

float SodiumRadiansToDegrees(float radians) {
    return radians * (180.0f / SODIUM_MATH_PI);
}

float SodiumClamp(float value, float min, float max) {
    if (min > max) {
        const float temporary = min;
        min = max;
        max = temporary;
    }
    if (value < min) {
        return min;
    }
    if (value > max) {
        return max;
    }
    return value;
}

float SodiumNormalize(float value, float start, float end) {
    const float range = end - start;
    if (fabsf(range) <= SODIUM_MATH_MIN_LENGTH) {
        return 0.0f;
    }
    return (value - start) / range;
}

float SodiumRemap(float value, float inMin, float inMax, float outMin, float outMax) {
    const float range = inMax - inMin;
    if (fabsf(range) <= SODIUM_MATH_MIN_LENGTH) {
        return outMin;
    }
    return outMin + (value - inMin) * (outMax - outMin) / range;
}

float SodiumWrap(float value, float min, float max) {
    if (min > max) {
        const float temporary = min;
        min = max;
        max = temporary;
    }
    const float range = max - min;
    if (!(range > SODIUM_MATH_MIN_LENGTH) || !isfinite(value)) {
        return min;
    }
    float result = fmodf(value - min, range);
    if (result < 0.0f) {
        result += range;
    }
    return min + result;
}

int SodiumFloatEquals(float a, float b) {
    if (!isfinite(a) || !isfinite(b)) {
        return a == b;
    }
    const float largest = fmaxf(1.0f, fmaxf(fabsf(a), fabsf(b)));
    return fabsf(a - b) <= SODIUM_MATH_EPSILON * largest;
}

SodiumVec2 SodiumVec2Add(SodiumVec2 a, SodiumVec2 b) {
    const SodiumVec2 result = {a.x + b.x, a.y + b.y};
    return result;
}

SodiumVec2 SodiumVec2Subtract(SodiumVec2 a, SodiumVec2 b) {
    const SodiumVec2 result = {a.x - b.x, a.y - b.y};
    return result;
}

SodiumVec2 SodiumVec2Scale(SodiumVec2 v, float scale) {
    const SodiumVec2 result = {v.x * scale, v.y * scale};
    return result;
}

SodiumVec2 SodiumVec2Multiply(SodiumVec2 a, SodiumVec2 b) {
    const SodiumVec2 result = {a.x * b.x, a.y * b.y};
    return result;
}

SodiumVec2 SodiumVec2Negate(SodiumVec2 v) {
    const SodiumVec2 result = {-v.x, -v.y};
    return result;
}

float SodiumVec2Dot(SodiumVec2 a, SodiumVec2 b) {
    return a.x * b.x + a.y * b.y;
}

float SodiumVec2Length(SodiumVec2 v) {
    return sqrtf(v.x * v.x + v.y * v.y);
}

float SodiumVec2LengthSquared(SodiumVec2 v) {
    return v.x * v.x + v.y * v.y;
}

float SodiumVec2Distance(SodiumVec2 a, SodiumVec2 b) {
    return SodiumVec2Length(SodiumVec2Subtract(a, b));
}

SodiumVec2 SodiumVec2Normalize(SodiumVec2 v) {
    const float length = SodiumVec2Length(v);
    if (!(length > SODIUM_MATH_MIN_LENGTH)) {
        const SodiumVec2 zero = {0.0f, 0.0f};
        return zero;
    }
    return SodiumVec2Scale(v, 1.0f / length);
}

SodiumVec2 SodiumVec2Reflect(SodiumVec2 v, SodiumVec2 normal) {
    const SodiumVec2 unit = SodiumVec2Normalize(normal);
    return SodiumVec2Subtract(v, SodiumVec2Scale(unit, 2.0f * SodiumVec2Dot(v, unit)));
}

SodiumVec2 SodiumVec2Min(SodiumVec2 a, SodiumVec2 b) {
    const SodiumVec2 result = {fminf(a.x, b.x), fminf(a.y, b.y)};
    return result;
}

SodiumVec2 SodiumVec2Max(SodiumVec2 a, SodiumVec2 b) {
    const SodiumVec2 result = {fmaxf(a.x, b.x), fmaxf(a.y, b.y)};
    return result;
}

SodiumVec2 SodiumVec2MoveTowards(SodiumVec2 from, SodiumVec2 to, float maxDistance) {
    const float source[2] = {from.x, from.y};
    const float target[2] = {to.x, to.y};
    float result[2];
    sodium_move_towards(source, target, result, 2, maxDistance);
    const SodiumVec2 vector = {result[0], result[1]};
    return vector;
}

SodiumVec2 SodiumVec2Rotate(SodiumVec2 v, float angle) {
    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    const SodiumVec2 result = {v.x * cosine - v.y * sine, v.x * sine + v.y * cosine};
    return result;
}

float SodiumVec2LineAngle(SodiumVec2 start, SodiumVec2 end) {
    return atan2f(end.y - start.y, end.x - start.x);
}

SodiumVec2 SodiumVec2Transform(SodiumVec2 v, SodiumMatrix matrix) {
    float values[16];
    memcpy(values, &matrix, sizeof values);
    const SodiumVec2 result = {values[0] * v.x + values[4] * v.y + values[12],
                               values[1] * v.x + values[5] * v.y + values[13]};
    return result;
}

SodiumVec3 SodiumVec3Add(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {a.x + b.x, a.y + b.y, a.z + b.z};
    return result;
}

SodiumVec3 SodiumVec3Subtract(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {a.x - b.x, a.y - b.y, a.z - b.z};
    return result;
}

SodiumVec3 SodiumVec3Scale(SodiumVec3 v, float scale) {
    const SodiumVec3 result = {v.x * scale, v.y * scale, v.z * scale};
    return result;
}

SodiumVec3 SodiumVec3Multiply(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {a.x * b.x, a.y * b.y, a.z * b.z};
    return result;
}

SodiumVec3 SodiumVec3Negate(SodiumVec3 v) {
    const SodiumVec3 result = {-v.x, -v.y, -v.z};
    return result;
}

float SodiumVec3Dot(SodiumVec3 a, SodiumVec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

SodiumVec3 SodiumVec3Cross(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                               a.x * b.y - a.y * b.x};
    return result;
}

float SodiumVec3Length(SodiumVec3 v) {
    return sqrtf(SodiumVec3Dot(v, v));
}

float SodiumVec3LengthSquared(SodiumVec3 v) {
    return SodiumVec3Dot(v, v);
}

float SodiumVec3Distance(SodiumVec3 a, SodiumVec3 b) {
    return SodiumVec3Length(SodiumVec3Subtract(a, b));
}

SodiumVec3 SodiumVec3Normalize(SodiumVec3 v) {
    const float length = SodiumVec3Length(v);
    if (!(length > SODIUM_MATH_MIN_LENGTH)) {
        const SodiumVec3 zero = {0.0f, 0.0f, 0.0f};
        return zero;
    }
    return SodiumVec3Scale(v, 1.0f / length);
}

SodiumVec3 SodiumVec3Lerp(SodiumVec3 from, SodiumVec3 to, float amount) {
    const SodiumVec3 result = {from.x + (to.x - from.x) * amount,
                               from.y + (to.y - from.y) * amount,
                               from.z + (to.z - from.z) * amount};
    return result;
}

SodiumVec3 SodiumVec3Reflect(SodiumVec3 v, SodiumVec3 normal) {
    const SodiumVec3 unit = SodiumVec3Normalize(normal);
    return SodiumVec3Subtract(v, SodiumVec3Scale(unit, 2.0f * SodiumVec3Dot(v, unit)));
}

SodiumVec3 SodiumVec3Min(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z)};
    return result;
}

SodiumVec3 SodiumVec3Max(SodiumVec3 a, SodiumVec3 b) {
    const SodiumVec3 result = {fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z)};
    return result;
}

SodiumVec3 SodiumVec3MoveTowards(SodiumVec3 from, SodiumVec3 to, float maxDistance) {
    const float source[3] = {from.x, from.y, from.z};
    const float target[3] = {to.x, to.y, to.z};
    float result[3];
    sodium_move_towards(source, target, result, 3, maxDistance);
    const SodiumVec3 vector = {result[0], result[1], result[2]};
    return vector;
}

SodiumVec3 SodiumVec3Perpendicular(SodiumVec3 v) {
    SodiumVec3 result;
    if (fabsf(v.x) > fabsf(v.z)) {
        const SodiumVec3 candidate = {-v.y, v.x, 0.0f};
        result = candidate;
    } else {
        const SodiumVec3 candidate = {0.0f, -v.z, v.y};
        result = candidate;
    }
    return SodiumVec3Normalize(result);
}

void SodiumVec3OrthoNormalize(SodiumVec3* v1, SodiumVec3* v2) {
    if (v1 == NULL || v2 == NULL) {
        return;
    }
    *v1 = SodiumVec3Normalize(*v1);
    const SodiumVec3 projected = SodiumVec3Scale(*v1, SodiumVec3Dot(*v1, *v2));
    *v2 = SodiumVec3Normalize(SodiumVec3Subtract(*v2, projected));
}

SodiumVec3 SodiumVec3Transform(SodiumVec3 v, SodiumMatrix matrix) {
    float values[16];
    memcpy(values, &matrix, sizeof values);
    const SodiumVec3 result = {values[0] * v.x + values[4] * v.y + values[8] * v.z + values[12],
                               values[1] * v.x + values[5] * v.y + values[9] * v.z + values[13],
                               values[2] * v.x + values[6] * v.y + values[10] * v.z + values[14]};
    return result;
}

SodiumVec3 SodiumVec3RotateByQuaternion(SodiumVec3 v, SodiumQuaternion q) {
    const SodiumQuaternion unit = SodiumQuaternionNormalize(q);
    const SodiumVec3 axis = {unit.x, unit.y, unit.z};
    const SodiumVec3 twice = SodiumVec3Scale(SodiumVec3Cross(axis, v), 2.0f);
    return SodiumVec3Add(v, SodiumVec3Add(SodiumVec3Scale(twice, unit.w),
                                          SodiumVec3Cross(axis, twice)));
}

SodiumVec4 SodiumVec4Add(SodiumVec4 a, SodiumVec4 b) {
    const SodiumVec4 result = {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
    return result;
}

SodiumVec4 SodiumVec4Subtract(SodiumVec4 a, SodiumVec4 b) {
    const SodiumVec4 result = {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
    return result;
}

SodiumVec4 SodiumVec4Scale(SodiumVec4 v, float scale) {
    const SodiumVec4 result = {v.x * scale, v.y * scale, v.z * scale, v.w * scale};
    return result;
}

SodiumVec4 SodiumVec4Multiply(SodiumVec4 a, SodiumVec4 b) {
    const SodiumVec4 result = {a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
    return result;
}

SodiumVec4 SodiumVec4Negate(SodiumVec4 v) {
    const SodiumVec4 result = {-v.x, -v.y, -v.z, -v.w};
    return result;
}

float SodiumVec4Dot(SodiumVec4 a, SodiumVec4 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

float SodiumVec4Length(SodiumVec4 v) {
    return sqrtf(SodiumVec4Dot(v, v));
}

float SodiumVec4LengthSquared(SodiumVec4 v) {
    return SodiumVec4Dot(v, v);
}

float SodiumVec4Distance(SodiumVec4 a, SodiumVec4 b) {
    return SodiumVec4Length(SodiumVec4Subtract(a, b));
}

SodiumVec4 SodiumVec4Normalize(SodiumVec4 v) {
    const float length = SodiumVec4Length(v);
    if (!(length > SODIUM_MATH_MIN_LENGTH)) {
        const SodiumVec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
        return zero;
    }
    return SodiumVec4Scale(v, 1.0f / length);
}

SodiumVec4 SodiumVec4Lerp(SodiumVec4 from, SodiumVec4 to, float amount) {
    const SodiumVec4 result = {from.x + (to.x - from.x) * amount,
                               from.y + (to.y - from.y) * amount,
                               from.z + (to.z - from.z) * amount,
                               from.w + (to.w - from.w) * amount};
    return result;
}

SodiumVec4 SodiumVec4MoveTowards(SodiumVec4 from, SodiumVec4 to, float maxDistance) {
    const float source[4] = {from.x, from.y, from.z, from.w};
    const float target[4] = {to.x, to.y, to.z, to.w};
    float result[4];
    sodium_move_towards(source, target, result, 4, maxDistance);
    const SodiumVec4 vector = {result[0], result[1], result[2], result[3]};
    return vector;
}

SodiumQuaternion SodiumQuaternionIdentity(void) {
    const SodiumQuaternion result = {0.0f, 0.0f, 0.0f, 1.0f};
    return result;
}

SodiumQuaternion SodiumQuaternionAdd(SodiumQuaternion a, SodiumQuaternion b) {
    const SodiumQuaternion result = {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
    return result;
}

SodiumQuaternion SodiumQuaternionSubtract(SodiumQuaternion a, SodiumQuaternion b) {
    const SodiumQuaternion result = {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
    return result;
}

SodiumQuaternion SodiumQuaternionScale(SodiumQuaternion q, float scale) {
    const SodiumQuaternion result = {q.x * scale, q.y * scale, q.z * scale, q.w * scale};
    return result;
}

SodiumQuaternion SodiumQuaternionMultiply(SodiumQuaternion a, SodiumQuaternion b) {
    const SodiumQuaternion result = {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    return result;
}

float SodiumQuaternionLength(SodiumQuaternion q) {
    return sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
}

SodiumQuaternion SodiumQuaternionNormalize(SodiumQuaternion q) {
    const float length = SodiumQuaternionLength(q);
    if (!(length > SODIUM_MATH_MIN_LENGTH)) {
        return SodiumQuaternionIdentity();
    }
    return SodiumQuaternionScale(q, 1.0f / length);
}

SodiumQuaternion SodiumQuaternionInvert(SodiumQuaternion q) {
    const float lengthSquared = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (!(lengthSquared > SODIUM_MATH_MIN_LENGTH)) {
        return SodiumQuaternionIdentity();
    }
    const SodiumQuaternion result = {-q.x / lengthSquared, -q.y / lengthSquared,
                                     -q.z / lengthSquared, q.w / lengthSquared};
    return result;
}

SodiumQuaternion SodiumQuaternionLerp(SodiumQuaternion from, SodiumQuaternion to, float amount) {
    const SodiumQuaternion result = {from.x + (to.x - from.x) * amount,
                                     from.y + (to.y - from.y) * amount,
                                     from.z + (to.z - from.z) * amount,
                                     from.w + (to.w - from.w) * amount};
    return result;
}

SodiumQuaternion SodiumQuaternionNlerp(SodiumQuaternion from, SodiumQuaternion to, float amount) {
    return SodiumQuaternionNormalize(SodiumQuaternionLerp(from, to, amount));
}

SodiumQuaternion SodiumQuaternionSlerp(SodiumQuaternion from, SodiumQuaternion to, float amount) {
    if (amount <= 0.0f) {
        return SodiumQuaternionNormalize(from);
    }
    if (amount >= 1.0f) {
        return SodiumQuaternionNormalize(to);
    }
    float dot = from.x * to.x + from.y * to.y + from.z * to.z + from.w * to.w;
    SodiumQuaternion target = to;
    if (dot < 0.0f) {
        target = SodiumQuaternionScale(to, -1.0f);
        dot = -dot;
    }
    if (dot > 0.9995f) {
        return SodiumQuaternionNlerp(from, target, amount);
    }
    const float theta = acosf(fminf(dot, 1.0f));
    const float sine = sinf(theta);
    if (!(fabsf(sine) > SODIUM_MATH_MIN_LENGTH)) {
        return SodiumQuaternionNormalize(from);
    }
    const float weightFrom = sinf((1.0f - amount) * theta) / sine;
    const float weightTo = sinf(amount * theta) / sine;
    const SodiumQuaternion result = {
        from.x * weightFrom + target.x * weightTo, from.y * weightFrom + target.y * weightTo,
        from.z * weightFrom + target.z * weightTo, from.w * weightFrom + target.w * weightTo};
    return SodiumQuaternionNormalize(result);
}

SodiumQuaternion SodiumQuaternionFromAxisAngle(SodiumVec3 axis, float angle) {
    const SodiumVec3 unit = SodiumVec3Normalize(axis);
    if (!(SodiumVec3LengthSquared(unit) > SODIUM_MATH_MIN_LENGTH)) {
        return SodiumQuaternionIdentity();
    }
    const float half = angle * 0.5f;
    const float sine = sinf(half);
    const SodiumQuaternion result = {unit.x * sine, unit.y * sine, unit.z * sine, cosf(half)};
    return result;
}

SodiumQuaternion SodiumQuaternionFromEuler(float pitch, float yaw, float roll) {
    const SodiumVec3 xAxis = {1.0f, 0.0f, 0.0f};
    const SodiumVec3 yAxis = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 zAxis = {0.0f, 0.0f, 1.0f};
    const SodiumQuaternion xRotation = SodiumQuaternionFromAxisAngle(xAxis, pitch);
    const SodiumQuaternion yRotation = SodiumQuaternionFromAxisAngle(yAxis, yaw);
    const SodiumQuaternion zRotation = SodiumQuaternionFromAxisAngle(zAxis, roll);
    return SodiumQuaternionMultiply(SodiumQuaternionMultiply(zRotation, yRotation), xRotation);
}

SodiumQuaternion SodiumQuaternionFromMatrix(SodiumMatrix matrix) {
    float values[16];
    memcpy(values, &matrix, sizeof values);
    const float trace = values[0] + values[5] + values[10];
    SodiumQuaternion result;
    if (trace > 0.0f) {
        const float scale = sqrtf(trace + 1.0f) * 2.0f;
        result = (SodiumQuaternion){(values[6] - values[9]) / scale,
                                    (values[8] - values[2]) / scale,
                                    (values[1] - values[4]) / scale, 0.25f * scale};
    } else if (values[0] > values[5] && values[0] > values[10]) {
        const float scale = sqrtf(1.0f + values[0] - values[5] - values[10]) * 2.0f;
        result = (SodiumQuaternion){0.25f * scale, (values[4] + values[1]) / scale,
                                    (values[8] + values[2]) / scale,
                                    (values[6] - values[9]) / scale};
    } else if (values[5] > values[10]) {
        const float scale = sqrtf(1.0f + values[5] - values[0] - values[10]) * 2.0f;
        result = (SodiumQuaternion){(values[4] + values[1]) / scale, 0.25f * scale,
                                    (values[9] + values[6]) / scale,
                                    (values[8] - values[2]) / scale};
    } else {
        const float scale = sqrtf(1.0f + values[10] - values[0] - values[5]) * 2.0f;
        result = (SodiumQuaternion){(values[8] + values[2]) / scale,
                                    (values[9] + values[6]) / scale, 0.25f * scale,
                                    (values[1] - values[4]) / scale};
    }
    return SodiumQuaternionNormalize(result);
}

SodiumMatrix SodiumQuaternionToMatrix(SodiumQuaternion q) {
    const SodiumQuaternion unit = SodiumQuaternionNormalize(q);
    const float x = unit.x;
    const float y = unit.y;
    const float z = unit.z;
    const float w = unit.w;
    SodiumMatrix matrix;
    matrix.m0 = 1.0f - 2.0f * (y * y + z * z);
    matrix.m1 = 2.0f * (x * y + z * w);
    matrix.m2 = 2.0f * (x * z - y * w);
    matrix.m3 = 0.0f;
    matrix.m4 = 2.0f * (x * y - z * w);
    matrix.m5 = 1.0f - 2.0f * (x * x + z * z);
    matrix.m6 = 2.0f * (y * z + x * w);
    matrix.m7 = 0.0f;
    matrix.m8 = 2.0f * (x * z + y * w);
    matrix.m9 = 2.0f * (y * z - x * w);
    matrix.m10 = 1.0f - 2.0f * (x * x + y * y);
    matrix.m11 = 0.0f;
    matrix.m12 = 0.0f;
    matrix.m13 = 0.0f;
    matrix.m14 = 0.0f;
    matrix.m15 = 1.0f;
    return matrix;
}

SodiumVec3 SodiumQuaternionToEuler(SodiumQuaternion q) {
    float values[16];
    const SodiumMatrix matrix = SodiumQuaternionToMatrix(q);
    memcpy(values, &matrix, sizeof values);
    const float sine = SodiumClamp(-values[2], -1.0f, 1.0f);
    const SodiumVec3 result = {atan2f(values[6], values[10]), asinf(sine),
                               atan2f(values[1], values[0])};
    return result;
}

SodiumVec3 SodiumQuaternionTransform(SodiumQuaternion q, SodiumVec3 v) {
    return SodiumVec3RotateByQuaternion(v, q);
}

SodiumMatrix SodiumMatrixIdentity(void) {
    SodiumMatrix matrix;
    memset(&matrix, 0, sizeof matrix);
    matrix.m0 = 1.0f;
    matrix.m5 = 1.0f;
    matrix.m10 = 1.0f;
    matrix.m15 = 1.0f;
    return matrix;
}

SodiumMatrix SodiumMatrixTranslate(float x, float y, float z) {
    SodiumMatrix matrix = SodiumMatrixIdentity();
    matrix.m12 = x;
    matrix.m13 = y;
    matrix.m14 = z;
    return matrix;
}

SodiumMatrix SodiumMatrixRotate(SodiumVec3 axis, float angle) {
    return SodiumQuaternionToMatrix(SodiumQuaternionFromAxisAngle(axis, angle));
}

SodiumMatrix SodiumMatrixRotateX(float angle) {
    return sodium_matrix_rotate_axis(angle, 0);
}

SodiumMatrix SodiumMatrixRotateY(float angle) {
    return sodium_matrix_rotate_axis(angle, 1);
}

SodiumMatrix SodiumMatrixRotateZ(float angle) {
    return sodium_matrix_rotate_axis(angle, 2);
}

SodiumMatrix SodiumMatrixRotateXYZ(SodiumVec3 angles) {
    return SodiumMatrixMultiply(
        SodiumMatrixMultiply(SodiumMatrixRotateZ(angles.z), SodiumMatrixRotateY(angles.y)),
        SodiumMatrixRotateX(angles.x));
}

SodiumMatrix SodiumMatrixRotateZYX(SodiumVec3 angles) {
    return SodiumMatrixMultiply(
        SodiumMatrixMultiply(SodiumMatrixRotateX(angles.x), SodiumMatrixRotateY(angles.y)),
        SodiumMatrixRotateZ(angles.z));
}

SodiumMatrix SodiumMatrixScale(float x, float y, float z) {
    SodiumMatrix matrix = SodiumMatrixIdentity();
    matrix.m0 = x;
    matrix.m5 = y;
    matrix.m10 = z;
    return matrix;
}

SodiumMatrix SodiumMatrixMultiply(SodiumMatrix left, SodiumMatrix right) {
    float a[16];
    float b[16];
    float result[16];
    memcpy(a, &left, sizeof a);
    memcpy(b, &right, sizeof b);
    for (int column = 0; column < 4; column++) {
        for (int row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (int index = 0; index < 4; index++) {
                sum += a[index * 4 + row] * b[column * 4 + index];
            }
            result[column * 4 + row] = sum;
        }
    }
    SodiumMatrix matrix;
    memcpy(&matrix, result, sizeof result);
    return matrix;
}

float SodiumMatrixDeterminant(SodiumMatrix matrix) {
    float rows[16];
    sodium_matrix_to_rows(matrix, rows);
    float determinant = 0.0f;
    for (int column = 0; column < 4; column++) {
        const float term = rows[column] * sodium_minor3(rows, 0, column);
        determinant += (column % 2 == 0) ? term : -term;
    }
    return determinant;
}

float SodiumMatrixTrace(SodiumMatrix matrix) {
    return matrix.m0 + matrix.m5 + matrix.m10 + matrix.m15;
}

SodiumMatrix SodiumMatrixTranspose(SodiumMatrix matrix) {
    float values[16];
    memcpy(values, &matrix, sizeof values);
    float result[16];
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            result[column * 4 + row] = sodium_matrix_element(values, column, row);
        }
    }
    SodiumMatrix transposed;
    memcpy(&transposed, result, sizeof result);
    return transposed;
}

SodiumMatrix SodiumMatrixInvert(SodiumMatrix matrix) {
    float augmented[4][8];
    float rows[16];
    sodium_matrix_to_rows(matrix, rows);
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            augmented[row][column] = rows[row * 4 + column];
            augmented[row][column + 4] = row == column ? 1.0f : 0.0f;
        }
    }
    for (int pivot = 0; pivot < 4; pivot++) {
        int best = pivot;
        for (int row = pivot + 1; row < 4; row++) {
            if (fabsf(augmented[row][pivot]) > fabsf(augmented[best][pivot])) {
                best = row;
            }
        }
        if (!(fabsf(augmented[best][pivot]) > SODIUM_MATH_EPSILON)) {
            return SodiumMatrixIdentity();
        }
        if (best != pivot) {
            for (int column = 0; column < 8; column++) {
                const float temporary = augmented[pivot][column];
                augmented[pivot][column] = augmented[best][column];
                augmented[best][column] = temporary;
            }
        }
        const float divisor = augmented[pivot][pivot];
        for (int column = 0; column < 8; column++) {
            augmented[pivot][column] /= divisor;
        }
        for (int row = 0; row < 4; row++) {
            if (row == pivot) {
                continue;
            }
            const float factor = augmented[row][pivot];
            if (factor == 0.0f) {
                continue;
            }
            for (int column = 0; column < 8; column++) {
                augmented[row][column] -= factor * augmented[pivot][column];
            }
        }
    }
    float inverse[16];
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            inverse[column * 4 + row] = augmented[row][column + 4];
        }
    }
    SodiumMatrix result;
    memcpy(&result, inverse, sizeof inverse);
    return result;
}

int SodiumMatrixDecompose(SodiumMatrix matrix, SodiumVec3* translation, SodiumQuaternion* rotation,
                          SodiumVec3* scale) {
    if (translation == NULL || rotation == NULL || scale == NULL) {
        return 0;
    }
    float values[16];
    memcpy(values, &matrix, sizeof values);
    SodiumVec3 columns[3];
    columns[0] = (SodiumVec3){values[0], values[1], values[2]};
    columns[1] = (SodiumVec3){values[4], values[5], values[6]};
    columns[2] = (SodiumVec3){values[8], values[9], values[10]};
    const SodiumVec3 scales = {SodiumVec3Length(columns[0]), SodiumVec3Length(columns[1]),
                               SodiumVec3Length(columns[2])};
    if (!(scales.x > SODIUM_MATH_MIN_LENGTH) || !(scales.y > SODIUM_MATH_MIN_LENGTH) ||
        !(scales.z > SODIUM_MATH_MIN_LENGTH)) {
        return 0;
    }
    if (SodiumVec3Dot(columns[0], SodiumVec3Cross(columns[1], columns[2])) < 0.0f) {
        columns[0] = SodiumVec3Negate(columns[0]);
        *scale = (SodiumVec3){-scales.x, scales.y, scales.z};
    } else {
        *scale = scales;
    }
    SodiumMatrix rotationMatrix = SodiumMatrixIdentity();
    const SodiumVec3 unitX = SodiumVec3Scale(columns[0], 1.0f / scales.x);
    const SodiumVec3 unitY = SodiumVec3Scale(columns[1], 1.0f / scales.y);
    const SodiumVec3 unitZ = SodiumVec3Scale(columns[2], 1.0f / scales.z);
    rotationMatrix.m0 = unitX.x;
    rotationMatrix.m1 = unitX.y;
    rotationMatrix.m2 = unitX.z;
    rotationMatrix.m4 = unitY.x;
    rotationMatrix.m5 = unitY.y;
    rotationMatrix.m6 = unitY.z;
    rotationMatrix.m8 = unitZ.x;
    rotationMatrix.m9 = unitZ.y;
    rotationMatrix.m10 = unitZ.z;
    *rotation = SodiumQuaternionFromMatrix(rotationMatrix);
    *translation = (SodiumVec3){values[12], values[13], values[14]};
    return 1;
}

SodiumFloat16 SodiumMatrixToFloatV(SodiumMatrix matrix) {
    SodiumFloat16 result;
    memcpy(result.v, &matrix, sizeof result.v);
    return result;
}

SodiumMatrix SodiumMatrixFromFloatV(SodiumFloat16 value) {
    SodiumMatrix matrix;
    memcpy(&matrix, value.v, sizeof value.v);
    return matrix;
}

SodiumMatrix SodiumMatrixLookAt(SodiumVec3 eye, SodiumVec3 target, SodiumVec3 up) {
    if (!isfinite(eye.x) || !isfinite(eye.y) || !isfinite(eye.z) || !isfinite(target.x) ||
        !isfinite(target.y) || !isfinite(target.z) || !isfinite(up.x) || !isfinite(up.y) ||
        !isfinite(up.z)) {
        return SodiumMatrixIdentity();
    }
    SodiumVec3 forward = SodiumVec3Normalize(SodiumVec3Subtract(target, eye));
    if (!(SodiumVec3LengthSquared(forward) > SODIUM_MATH_MIN_LENGTH)) {
        forward = (SodiumVec3){0.0f, 0.0f, -1.0f};
    }
    SodiumVec3 side = SodiumVec3Normalize(SodiumVec3Cross(forward, up));
    if (!(SodiumVec3LengthSquared(side) > SODIUM_MATH_MIN_LENGTH)) {
        const SodiumVec3 fallback =
            fabsf(forward.x) < 0.9f ? (SodiumVec3){1.0f, 0.0f, 0.0f}
                                    : (SodiumVec3){0.0f, 1.0f, 0.0f};
        side = SodiumVec3Normalize(SodiumVec3Cross(forward, fallback));
    }
    const SodiumVec3 upward = SodiumVec3Cross(side, forward);
    SodiumMatrix matrix;
    matrix.m0 = side.x;
    matrix.m1 = upward.x;
    matrix.m2 = -forward.x;
    matrix.m3 = 0.0f;
    matrix.m4 = side.y;
    matrix.m5 = upward.y;
    matrix.m6 = -forward.y;
    matrix.m7 = 0.0f;
    matrix.m8 = side.z;
    matrix.m9 = upward.z;
    matrix.m10 = -forward.z;
    matrix.m11 = 0.0f;
    matrix.m12 = -SodiumVec3Dot(side, eye);
    matrix.m13 = -SodiumVec3Dot(upward, eye);
    matrix.m14 = SodiumVec3Dot(forward, eye);
    matrix.m15 = 1.0f;
    return matrix;
}

SodiumMatrix SodiumMatrixPerspective(float fovy, float aspect, float nearPlane, float farPlane) {
    if (!(fovy > 0.0f) || !(aspect > 0.0f) || !isfinite(fovy) || !isfinite(aspect) ||
        !isfinite(nearPlane) || !isfinite(farPlane) || nearPlane == farPlane) {
        return SodiumMatrixIdentity();
    }
    const float focal = 1.0f / tanf(SodiumDegreesToRadians(fovy) * 0.5f);
    SodiumMatrix matrix;
    memset(&matrix, 0, sizeof matrix);
    matrix.m0 = focal / aspect;
    matrix.m5 = -focal;
    matrix.m10 = farPlane / (nearPlane - farPlane);
    matrix.m11 = -1.0f;
    matrix.m14 = farPlane * nearPlane / (nearPlane - farPlane);
    return matrix;
}

SodiumMatrix SodiumMatrixOrthographic(float width, float height, float nearPlane,
                                      float farPlane) {
    if (!(width > 0.0f) || !(height > 0.0f) || !isfinite(width) || !isfinite(height) ||
        !isfinite(nearPlane) || !isfinite(farPlane) || nearPlane == farPlane) {
        return SodiumMatrixIdentity();
    }
    SodiumMatrix matrix;
    memset(&matrix, 0, sizeof matrix);
    matrix.m0 = 2.0f / width;
    matrix.m5 = -2.0f / height;
    matrix.m10 = 1.0f / (nearPlane - farPlane);
    matrix.m14 = nearPlane / (nearPlane - farPlane);
    matrix.m15 = 1.0f;
    return matrix;
}
