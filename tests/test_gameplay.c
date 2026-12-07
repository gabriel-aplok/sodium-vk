#include "test.h"

#include <sodium.h>

#include <limits.h>
#include <stdlib.h>

static void test_overlaps(void) {
    const SodiumRectangle base = {0.0f, 0.0f, 10.0f, 10.0f};
    CHECK(SodiumRectsOverlap(base, (SodiumRectangle){5.0f, 5.0f, 10.0f, 10.0f}));
    CHECK(!SodiumRectsOverlap(base, (SodiumRectangle){10.0f, 0.0f, 5.0f, 5.0f}));
    CHECK(!SodiumRectsOverlap(base, (SodiumRectangle){11.0f, 0.0f, 5.0f, 5.0f}));
    CHECK(SodiumRectsOverlap(base, (SodiumRectangle){10.0f, 0.0f, -5.0f, 5.0f}));

    CHECK(SodiumCirclesOverlap((SodiumVec2){0.0f, 0.0f}, 1.0f, (SodiumVec2){2.0f, 0.0f}, 1.0f));
    CHECK(!SodiumCirclesOverlap((SodiumVec2){0.0f, 0.0f}, 1.0f,
                                (SodiumVec2){2.5f, 0.0f}, 1.0f));
    CHECK(!SodiumCirclesOverlap((SodiumVec2){0.0f, 0.0f}, -1.0f,
                                (SodiumVec2){0.0f, 0.0f}, 1.0f));

    CHECK(SodiumCircleRectangleOverlap((SodiumVec2){5.0f, 5.0f}, 1.0f, base));
    CHECK(SodiumCircleRectangleOverlap((SodiumVec2){-1.0f, 5.0f}, 2.0f, base));
    CHECK(!SodiumCircleRectangleOverlap((SodiumVec2){-3.0f, 5.0f}, 2.0f, base));
    CHECK(SodiumCircleRectangleOverlap((SodiumVec2){11.0f, 11.0f}, 1.5f, base));
    CHECK(!SodiumCircleRectangleOverlap((SodiumVec2){11.0f, 11.0f}, 1.0f, base));
    CHECK(SodiumCircleRectangleOverlap((SodiumVec2){5.0f, 5.0f}, 0.0f, base));
}

static void test_rays(void) {
    const SodiumRectangle rectangle = {0.0f, 0.0f, 10.0f, 10.0f};
    float distance = -1.0f;
    CHECK(SodiumRayRectangleHit((SodiumRay){{-5.0f, 5.0f}, {1.0f, 0.0f}}, rectangle, &distance));
    CHECK_NEAR(distance, 5.0, 0.001);
    CHECK(SodiumRayRectangleHit((SodiumRay){{-5.0f, 5.0f}, {2.0f, 0.0f}}, rectangle, &distance));
    CHECK_NEAR(distance, 2.5, 0.001);
    CHECK(SodiumRayRectangleHit((SodiumRay){{5.0f, 5.0f}, {1.0f, 0.0f}}, rectangle, &distance));
    CHECK_NEAR(distance, 0.0, 0.001);
    CHECK(!SodiumRayRectangleHit((SodiumRay){{-5.0f, 20.0f}, {1.0f, 0.0f}}, rectangle, &distance));
    CHECK(!SodiumRayRectangleHit((SodiumRay){{-5.0f, -5.0f}, {0.0f, 0.0f}}, rectangle, NULL));
    CHECK(SodiumRayRectangleHit((SodiumRay){{-5.0f, -5.0f}, {1.0f, 1.0f}}, rectangle, &distance));
    CHECK_NEAR(distance, 5.0, 0.001);

    CHECK(SodiumRayCircleHit((SodiumRay){{-5.0f, 0.0f}, {1.0f, 0.0f}},
                             (SodiumVec2){0.0f, 0.0f}, 2.0f, &distance));
    CHECK_NEAR(distance, 3.0, 0.001);
    CHECK(SodiumRayCircleHit((SodiumRay){{-5.0f, 0.0f}, {2.0f, 0.0f}},
                             (SodiumVec2){0.0f, 0.0f}, 2.0f, &distance));
    CHECK_NEAR(distance, 1.5, 0.001);
    CHECK(SodiumRayCircleHit((SodiumRay){{0.0f, 0.0f}, {1.0f, 0.0f}},
                             (SodiumVec2){0.0f, 0.0f}, 2.0f, &distance));
    CHECK_NEAR(distance, 0.0, 0.001);
    CHECK(!SodiumRayCircleHit((SodiumRay){{-5.0f, 5.0f}, {1.0f, 0.0f}},
                              (SodiumVec2){0.0f, 0.0f}, 2.0f, &distance));
}

static void test_rays3d(void) {
    float distance = -1.0f;
    CHECK(SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, &distance));
    CHECK_NEAR(distance, 4.0, 0.001);
    CHECK(SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 2.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, &distance));
    CHECK_NEAR(distance, 2.0, 0.001);
    CHECK(SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, &distance));
    CHECK_NEAR(distance, 0.0, 0.001);
    CHECK(!SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 5.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                                (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, &distance));
    CHECK(!SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}},
                                (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, &distance));
    CHECK(!SodiumRay3DSphereHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 0.0f}},
                                (SodiumVec3){0.0f, 0.0f, 0.0f}, 1.0f, NULL));

    CHECK(SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                              (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 2.0f},
                              &distance));
    CHECK_NEAR(distance, 5.0, 0.001);
    CHECK(SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 2.0f}},
                              (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 1.0f},
                              &distance));
    CHECK_NEAR(distance, 2.5, 0.001);
    CHECK(SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
                              (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 1.0f},
                              &distance));
    CHECK_NEAR(distance, 0.0, 0.001);
    CHECK(!SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {1.0f, 0.0f, 0.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 1.0f},
                               &distance));
    CHECK(!SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 1.0f},
                               &distance));
    CHECK(!SodiumRay3DPlaneHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                               (SodiumVec3){0.0f, 0.0f, 0.0f}, (SodiumVec3){0.0f, 0.0f, 0.0f},
                               NULL));

    const SodiumBoundingBox box = {{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    CHECK(SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}}, box,
                            &distance));
    CHECK_NEAR(distance, 4.0, 0.001);
    CHECK(SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 2.0f}}, box,
                            &distance));
    CHECK_NEAR(distance, 2.0, 0.001);
    CHECK(SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}, box,
                            &distance));
    CHECK_NEAR(distance, 0.0, 0.001);
    CHECK(!SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 1.0f, 0.0f}}, box,
                             &distance));
    CHECK(!SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}}, box,
                             &distance));
    CHECK(!SodiumRay3DBoxHit((SodiumRay3D){{-5.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}, box,
                             NULL));
    const SodiumBoundingBox swapped = {{1.0f, 1.0f, 1.0f}, {-1.0f, -1.0f, -1.0f}};
    CHECK(SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}}, swapped,
                            &distance));
    CHECK_NEAR(distance, 4.0, 0.001);
    const SodiumBoundingBox point = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    CHECK(SodiumRay3DBoxHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}}, point,
                            &distance));
    CHECK_NEAR(distance, 5.0, 0.001);

    const SodiumVec3 triangleA = {-1.0f, -1.0f, 0.0f};
    const SodiumVec3 triangleB = {1.0f, -1.0f, 0.0f};
    const SodiumVec3 triangleC = {0.0f, 1.0f, 0.0f};
    CHECK(SodiumRay3DTriangleHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                                 triangleA, triangleB, triangleC, &distance));
    CHECK_NEAR(distance, 5.0, 0.001);
    CHECK(!SodiumRay3DTriangleHit((SodiumRay3D){{3.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                                  triangleA, triangleB, triangleC, &distance));
    CHECK(!SodiumRay3DTriangleHit((SodiumRay3D){{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}},
                                  triangleA, triangleB, triangleC, &distance));
    const SodiumVec3 quadD = {-1.0f, 1.0f, 0.0f};
    CHECK(SodiumRay3DQuadHit((SodiumRay3D){{-0.8f, 0.8f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                             triangleA, triangleB, triangleC, quadD, &distance));
    CHECK_NEAR(distance, 5.0, 0.001);
    CHECK(!SodiumRay3DQuadHit((SodiumRay3D){{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 0.0f}},
                              triangleA, triangleB, triangleC, quadD, &distance));
}

static void test_segments(void) {
    const SodiumRectangle rectangle = {0.0f, 0.0f, 10.0f, 10.0f};
    float fraction = -1.0f;
    CHECK(SodiumSegmentRectangleHit((SodiumVec2){-5.0f, 5.0f}, (SodiumVec2){5.0f, 5.0f},
                                   rectangle, &fraction));
    CHECK_NEAR(fraction, 0.5, 0.001);
    CHECK(!SodiumSegmentRectangleHit((SodiumVec2){-5.0f, 5.0f}, (SodiumVec2){-1.0f, 5.0f},
                                    rectangle, &fraction));
    CHECK(SodiumSegmentRectangleHit((SodiumVec2){2.0f, 2.0f}, (SodiumVec2){5.0f, 5.0f},
                                   rectangle, &fraction));
    CHECK_NEAR(fraction, 0.0, 0.001);

    CHECK(SodiumSegmentCircleHit((SodiumVec2){-5.0f, 0.0f}, (SodiumVec2){5.0f, 0.0f},
                                 (SodiumVec2){0.0f, 0.0f}, 2.0f, &fraction));
    CHECK_NEAR(fraction, 0.3, 0.001);
    CHECK(!SodiumSegmentCircleHit((SodiumVec2){-5.0f, 0.0f}, (SodiumVec2){-3.0f, 0.0f},
                                  (SodiumVec2){0.0f, 0.0f}, 2.0f, &fraction));
    CHECK(SodiumSegmentCircleHit((SodiumVec2){0.0f, 0.0f}, (SodiumVec2){5.0f, 0.0f},
                                 (SodiumVec2){0.0f, 0.0f}, 2.0f, &fraction));
    CHECK_NEAR(fraction, 0.0, 0.001);
}

static void test_math_scalars(void) {
    CHECK_NEAR(SodiumDegreesToRadians(180.0f), 3.14159265, 0.0001);
    CHECK_NEAR(SodiumRadiansToDegrees(3.14159265f), 180.0, 0.0001);
    CHECK_NEAR(SodiumClamp(5.0f, 0.0f, 1.0f), 1.0, 0.0001);
    CHECK_NEAR(SodiumClamp(-5.0f, 1.0f, 0.0f), 0.0, 0.0001);
    CHECK_NEAR(SodiumNormalize(5.0f, 0.0f, 10.0f), 0.5, 0.0001);
    CHECK_NEAR(SodiumNormalize(5.0f, 1.0f, 1.0f), 0.0, 0.0001);
    CHECK_NEAR(SodiumRemap(5.0f, 0.0f, 10.0f, 0.0f, 100.0f), 50.0, 0.0001);
    CHECK_NEAR(SodiumRemap(5.0f, 10.0f, 0.0f, 100.0f, 0.0f), 50.0, 0.0001);
    CHECK_NEAR(SodiumRemap(5.0f, 1.0f, 1.0f, 2.0f, 3.0f), 2.0, 0.0001);
    CHECK_NEAR(SodiumWrap(-1.0f, 0.0f, 4.0f), 3.0, 0.0001);
    CHECK_NEAR(SodiumWrap(5.0f, 4.0f, 0.0f), 1.0, 0.0001);
    CHECK_NEAR(SodiumWrap(2.0f, 1.0f, 1.0f), 1.0, 0.0001);
    CHECK(SodiumFloatEquals(1.0f, 1.0f + 1e-7f));
    CHECK(!SodiumFloatEquals(1.0f, 1.01f));
    CHECK(SodiumFloatEquals(INFINITY, INFINITY));
    CHECK(!SodiumFloatEquals(NAN, NAN));
}

static void test_math_vec2(void) {
    const SodiumVec2 a = {1.0f, 2.0f};
    const SodiumVec2 b = {3.0f, -1.0f};
    const SodiumVec2 sum = SodiumVec2Add(a, b);
    CHECK_NEAR(sum.x, 4.0, 0.0001);
    CHECK_NEAR(sum.y, 1.0, 0.0001);
    CHECK_NEAR(SodiumVec2Dot(a, b), 1.0, 0.0001);
    CHECK_NEAR(SodiumVec2Distance(a, b), sqrt(13.0), 0.0001);
    CHECK_NEAR(SodiumVec2Length((SodiumVec2){3.0f, 4.0f}), 5.0, 0.0001);
    const SodiumVec2 unit = SodiumVec2Normalize((SodiumVec2){0.0f, 2.0f});
    CHECK_NEAR(unit.y, 1.0, 0.0001);
    CHECK_NEAR(SodiumVec2Length(SodiumVec2Normalize((SodiumVec2){0.0f, 0.0f})), 0.0, 0.0001);
    const SodiumVec2 rotated =
        SodiumVec2Rotate((SodiumVec2){1.0f, 0.0f}, SodiumDegreesToRadians(90.0f));
    CHECK_NEAR(rotated.x, 0.0, 0.0001);
    CHECK_NEAR(rotated.y, 1.0, 0.0001);
    const SodiumVec2 moved = SodiumVec2MoveTowards((SodiumVec2){0.0f, 0.0f},
                                                   (SodiumVec2){10.0f, 0.0f}, 2.0f);
    CHECK_NEAR(moved.x, 2.0, 0.0001);
    const SodiumVec2 held = SodiumVec2MoveTowards((SodiumVec2){1.0f, 1.0f},
                                                  (SodiumVec2){10.0f, 0.0f}, -1.0f);
    CHECK_NEAR(held.x, 1.0, 0.0001);
    CHECK_NEAR(held.y, 1.0, 0.0001);
    const SodiumVec2 reflected = SodiumVec2Reflect((SodiumVec2){1.0f, -1.0f},
                                                   (SodiumVec2){0.0f, 1.0f});
    CHECK_NEAR(reflected.x, 1.0, 0.0001);
    CHECK_NEAR(reflected.y, 1.0, 0.0001);
    const SodiumVec2 transformed =
        SodiumVec2Transform((SodiumVec2){1.0f, 1.0f}, SodiumMatrixTranslate(2.0f, 3.0f, 0.0f));
    CHECK_NEAR(transformed.x, 3.0, 0.0001);
    CHECK_NEAR(transformed.y, 4.0, 0.0001);
    CHECK_NEAR(SodiumVec2LineAngle((SodiumVec2){0.0f, 0.0f}, (SodiumVec2){0.0f, 1.0f}),
               SodiumDegreesToRadians(90.0f), 0.0001);
}

static void test_math_vec3(void) {
    const SodiumVec3 x = {1.0f, 0.0f, 0.0f};
    const SodiumVec3 y = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 cross = SodiumVec3Cross(x, y);
    CHECK_NEAR(cross.z, 1.0, 0.0001);
    CHECK_NEAR(SodiumVec3Dot(x, y), 0.0, 0.0001);
    CHECK_NEAR(SodiumVec3Length((SodiumVec3){1.0f, 2.0f, 2.0f}), 3.0, 0.0001);
    const SodiumVec3 perpendicular = SodiumVec3Perpendicular((SodiumVec3){1.0f, 0.0f, 0.0f});
    CHECK_NEAR(SodiumVec3Dot(perpendicular, (SodiumVec3){1.0f, 0.0f, 0.0f}), 0.0, 0.0001);
    SodiumVec3 v1 = {1.0f, 2.0f, 3.0f};
    SodiumVec3 v2 = {4.0f, -5.0f, 6.0f};
    SodiumVec3OrthoNormalize(&v1, &v2);
    CHECK_NEAR(SodiumVec3Length(v1), 1.0, 0.0001);
    CHECK_NEAR(SodiumVec3Length(v2), 1.0, 0.0001);
    CHECK_NEAR(SodiumVec3Dot(v1, v2), 0.0, 0.0001);
    const SodiumVec3 moved = SodiumVec3MoveTowards((SodiumVec3){0.0f, 0.0f, 0.0f},
                                                   (SodiumVec3){0.0f, 0.0f, 10.0f}, 4.0f);
    CHECK_NEAR(moved.z, 4.0, 0.0001);
    const SodiumVec3 held3 = SodiumVec3MoveTowards((SodiumVec3){1.0f, 2.0f, 3.0f},
                                                   (SodiumVec3){9.0f, 9.0f, 9.0f}, -1.0f);
    CHECK_NEAR(held3.x, 1.0, 0.0001);
    CHECK_NEAR(held3.z, 3.0, 0.0001);
    const SodiumVec3 transformed = SodiumVec3Transform(
        (SodiumVec3){1.0f, 2.0f, 3.0f}, SodiumMatrixTranslate(1.0f, 1.0f, 1.0f));
    CHECK_NEAR(transformed.x, 2.0, 0.0001);
    CHECK_NEAR(transformed.y, 3.0, 0.0001);
    CHECK_NEAR(transformed.z, 4.0, 0.0001);
    const SodiumVec3 reflected = SodiumVec3Reflect((SodiumVec3){1.0f, -1.0f, 0.0f},
                                                   (SodiumVec3){0.0f, 1.0f, 0.0f});
    CHECK_NEAR(reflected.y, 1.0, 0.0001);
}

static void test_math_vec4(void) {
    const SodiumVec4 a = {1.0f, 2.0f, 3.0f, 4.0f};
    const SodiumVec4 b = {2.0f, 2.0f, 2.0f, 2.0f};
    CHECK_NEAR(SodiumVec4Dot(a, b), 20.0, 0.0001);
    CHECK_NEAR(SodiumVec4Length((SodiumVec4){0.0f, 0.0f, 3.0f, 4.0f}), 5.0, 0.0001);
    const SodiumVec4 unit = SodiumVec4Normalize((SodiumVec4){0.0f, 0.0f, 0.0f, 2.0f});
    CHECK_NEAR(unit.w, 1.0, 0.0001);
    const SodiumVec4 lerped = SodiumVec4Lerp(a, b, 0.5f);
    CHECK_NEAR(lerped.x, 1.5, 0.0001);
    const SodiumVec4 moved = SodiumVec4MoveTowards((SodiumVec4){0.0f, 0.0f, 0.0f, 0.0f},
                                                   (SodiumVec4){0.0f, 0.0f, 0.0f, 10.0f}, 3.0f);
    CHECK_NEAR(moved.w, 3.0, 0.0001);
    const SodiumVec4 held4 = SodiumVec4MoveTowards((SodiumVec4){1.0f, 2.0f, 3.0f, 4.0f},
                                                   (SodiumVec4){9.0f, 9.0f, 9.0f, 9.0f}, -1.0f);
    CHECK_NEAR(held4.x, 1.0, 0.0001);
    CHECK_NEAR(held4.w, 4.0, 0.0001);
}

static void test_math_quaternions(void) {
    const SodiumQuaternion identity = SodiumQuaternionIdentity();
    CHECK_NEAR(SodiumQuaternionLength(identity), 1.0, 0.0001);
    const SodiumQuaternion quarter =
        SodiumQuaternionFromAxisAngle((SodiumVec3){0.0f, 0.0f, 1.0f},
                                      SodiumDegreesToRadians(90.0f));
    const SodiumVec3 rotated =
        SodiumVec3RotateByQuaternion((SodiumVec3){1.0f, 0.0f, 0.0f}, quarter);
    CHECK_NEAR(rotated.x, 0.0, 0.0001);
    CHECK_NEAR(rotated.y, 1.0, 0.0001);
    const SodiumMatrix matrix = SodiumQuaternionToMatrix(quarter);
    const SodiumQuaternion back = SodiumQuaternionFromMatrix(matrix);
    const SodiumQuaternion difference = SodiumQuaternionMultiply(back,
                                                                 SodiumQuaternionInvert(quarter));
    CHECK_NEAR(fabsf(difference.w), 1.0, 0.0001);
    const SodiumVec3 euler = SodiumQuaternionToEuler(quarter);
    CHECK_NEAR(euler.z, SodiumDegreesToRadians(90.0f), 0.0001);
    const SodiumQuaternion fromEuler =
        SodiumQuaternionFromEuler(0.0f, 0.0f, SodiumDegreesToRadians(90.0f));
    CHECK_NEAR(fabsf(SodiumQuaternionMultiply(fromEuler,
                                              SodiumQuaternionInvert(quarter)).w), 1.0, 0.001);
    const SodiumQuaternion arbitrary =
        SodiumQuaternionFromAxisAngle((SodiumVec3){1.0f, 2.0f, 3.0f}, 0.7f);
    const SodiumQuaternion fromArbitraryMatrix =
        SodiumQuaternionFromMatrix(SodiumQuaternionToMatrix(arbitrary));
    CHECK_NEAR(fabsf(SodiumQuaternionMultiply(fromArbitraryMatrix,
                                              SodiumQuaternionInvert(arbitrary)).w), 1.0, 0.001);
    const SodiumVec3 arbitraryEuler = SodiumQuaternionToEuler(arbitrary);
    const SodiumQuaternion fromArbitraryEuler =
        SodiumQuaternionFromEuler(arbitraryEuler.x, arbitraryEuler.y, arbitraryEuler.z);
    CHECK_NEAR(fabsf(SodiumQuaternionMultiply(fromArbitraryEuler,
                                              SodiumQuaternionInvert(arbitrary)).w), 1.0, 0.001);
    const SodiumQuaternion slerp = SodiumQuaternionSlerp(identity, quarter, 0.5f);
    const SodiumVec3 halfway =
        SodiumVec3RotateByQuaternion((SodiumVec3){1.0f, 0.0f, 0.0f}, slerp);
    CHECK_NEAR(halfway.x, halfway.y, 0.0001);
    CHECK(SodiumQuaternionLength(SodiumQuaternionNlerp(identity, quarter, 0.5f)) > 0.999f);
    CHECK_NEAR(SodiumQuaternionTransform(quarter, (SodiumVec3){1.0f, 0.0f, 0.0f}).y, 1.0, 0.0001);
}

static void test_math_matrices(void) {
    const SodiumMatrix identity = SodiumMatrixIdentity();
    CHECK_NEAR(SodiumMatrixTrace(identity), 4.0, 0.0001);
    CHECK_NEAR(SodiumMatrixDeterminant(identity), 1.0, 0.0001);
    const SodiumMatrix rotated =
        SodiumMatrixMultiply(SodiumMatrixRotateZ(SodiumDegreesToRadians(90.0f)), identity);
    const SodiumVec3 rotatedPoint = SodiumVec3Transform((SodiumVec3){1.0f, 0.0f, 0.0f}, rotated);
    CHECK_NEAR(rotatedPoint.x, 0.0, 0.0001);
    CHECK_NEAR(rotatedPoint.y, 1.0, 0.0001);
    const SodiumMatrix scaled = SodiumMatrixScale(2.0f, 3.0f, 4.0f);
    CHECK_NEAR(SodiumMatrixDeterminant(scaled), 24.0, 0.0001);
    const SodiumMatrix translate = SodiumMatrixTranslate(1.0f, 2.0f, 3.0f);
    const SodiumMatrix inverse = SodiumMatrixInvert(translate);
    const SodiumMatrix restored = SodiumMatrixMultiply(translate, inverse);
    CHECK_NEAR(restored.m0, 1.0, 0.0001);
    CHECK_NEAR(restored.m12, 0.0, 0.0001);
    CHECK_NEAR(restored.m13, 0.0, 0.0001);
    CHECK_NEAR(restored.m14, 0.0, 0.0001);
    const SodiumMatrix transposed = SodiumMatrixTranspose(translate);
    CHECK_NEAR(transposed.m3, 1.0, 0.0001);
    CHECK_NEAR(transposed.m12, 0.0, 0.0001);
    const SodiumMatrix compound = SodiumMatrixMultiply(
        SodiumMatrixMultiply(SodiumMatrixTranslate(2.0f, -3.0f, 1.5f),
                             SodiumMatrixRotateXYZ((SodiumVec3){0.3f, -0.4f, 0.5f})),
        SodiumMatrixScale(1.5f, 2.0f, 0.75f));
    const SodiumMatrix identityProduct =
        SodiumMatrixMultiply(compound, SodiumMatrixInvert(compound));
    CHECK_NEAR(identityProduct.m0, 1.0, 0.0001);
    CHECK_NEAR(identityProduct.m5, 1.0, 0.0001);
    CHECK_NEAR(identityProduct.m10, 1.0, 0.0001);
    CHECK_NEAR(identityProduct.m15, 1.0, 0.0001);
    CHECK_NEAR(identityProduct.m1, 0.0, 0.0001);
    CHECK_NEAR(identityProduct.m4, 0.0, 0.0001);
    CHECK_NEAR(identityProduct.m12, 0.0, 0.0001);
    CHECK_NEAR(identityProduct.m13, 0.0, 0.0001);

    const SodiumMatrix transform = SodiumMatrixMultiply(
        SodiumMatrixMultiply(SodiumMatrixTranslate(1.0f, 2.0f, 3.0f),
                             SodiumMatrixRotateZ(0.5f)),
        SodiumMatrixScale(2.0f, 3.0f, 4.0f));
    SodiumVec3 translation;
    SodiumQuaternion rotation;
    SodiumVec3 scale;
    CHECK(SodiumMatrixDecompose(transform, &translation, &rotation, &scale));
    CHECK_NEAR(translation.x, 1.0, 0.0001);
    CHECK_NEAR(translation.y, 2.0, 0.0001);
    CHECK_NEAR(translation.z, 3.0, 0.0001);
    CHECK_NEAR(scale.x, 2.0, 0.0001);
    CHECK_NEAR(scale.y, 3.0, 0.0001);
    CHECK_NEAR(scale.z, 4.0, 0.0001);
    CHECK_NEAR(SodiumQuaternionToEuler(rotation).z, 0.5, 0.0001);
    const SodiumMatrix negativeTransform = SodiumMatrixMultiply(
        SodiumMatrixMultiply(SodiumMatrixTranslate(0.0f, 0.0f, 0.0f),
                             SodiumMatrixRotateZ(0.4f)),
        SodiumMatrixScale(-2.0f, 3.0f, 4.0f));
    CHECK(SodiumMatrixDecompose(negativeTransform, &translation, &rotation, &scale));
    CHECK_NEAR(scale.x, -2.0, 0.0001);
    CHECK_NEAR(scale.y, 3.0, 0.0001);
    CHECK_NEAR(scale.z, 4.0, 0.0001);
    CHECK_NEAR(SodiumQuaternionToEuler(rotation).z, 0.4, 0.0001);
    CHECK(!SodiumMatrixDecompose(SodiumMatrixScale(0.0f, 1.0f, 1.0f), &translation, &rotation,
                                 &scale));
    CHECK(!SodiumMatrixDecompose(identity, NULL, &rotation, &scale));

    const SodiumFloat16 packed = SodiumMatrixToFloatV(translate);
    CHECK_NEAR(packed.v[12], 1.0, 0.0001);
    CHECK_NEAR(packed.v[14], 3.0, 0.0001);
    const SodiumMatrix unpacked = SodiumMatrixFromFloatV(packed);
    CHECK_NEAR(unpacked.m13, 2.0, 0.0001);

    const SodiumMatrix view = SodiumMatrixLookAt((SodiumVec3){0.0f, 0.0f, 5.0f},
                                                 (SodiumVec3){0.0f, 0.0f, 0.0f},
                                                 (SodiumVec3){0.0f, 1.0f, 0.0f});
    const SodiumVec3 visible = SodiumVec3Transform((SodiumVec3){0.0f, 0.0f, 0.0f}, view);
    CHECK_NEAR(visible.z, -5.0, 0.0001);
    const SodiumMatrix perspective =
        SodiumMatrixPerspective(60.0f, 1.5f, 0.1f, 100.0f);
    CHECK_NEAR(perspective.m11, -1.0, 0.0001);
    CHECK(perspective.m0 > 0.0f);
    const SodiumMatrix orthographic = SodiumMatrixOrthographic(2.0f, 4.0f, 0.1f, 100.0f);
    CHECK_NEAR(orthographic.m0, 1.0, 0.0001);
    CHECK_NEAR(orthographic.m5, -0.5, 0.0001);
    CHECK_NEAR(SodiumMatrixPerspective(0.0f, 1.0f, 0.1f, 100.0f).m0, 1.0, 0.0001);
}

static void test_easing(void) {
    CHECK_NEAR(SodiumLerp(0.0f, 10.0f, 0.25f), 2.5, 0.001);
    const SodiumVec2 point = SodiumLerpVec2((SodiumVec2){0.0f, 10.0f},
                                            (SodiumVec2){10.0f, 20.0f}, 0.5f);
    CHECK_NEAR(point.x, 5.0, 0.001);
    CHECK_NEAR(point.y, 15.0, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_LINEAR, 0.5f), 0.5, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_IN_QUAD, 0.5f), 0.25, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_OUT_QUAD, 0.5f), 0.75, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_IN_OUT_QUAD, 0.5f), 0.5, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_IN_QUAD, -1.0f), 0.0, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_IN_QUAD, 2.0f), 1.0, 0.001);
    CHECK_NEAR(SodiumEaseValue(SODIUM_EASE_IN_QUAD, NAN), 0.0, 0.001);
    for (int ease = SODIUM_EASE_LINEAR; ease <= SODIUM_EASE_IN_OUT_BACK; ease++) {
        CHECK_NEAR(SodiumEaseValue((SodiumEase)ease, 0.0f), 0.0, 0.001);
        CHECK_NEAR(SodiumEaseValue((SodiumEase)ease, 1.0f), 1.0, 0.001);
    }
}

static void test_tweens(void) {
    SodiumTween tween;
    SodiumStartTween(&tween, 0.0f, 100.0f, 1.0f, SODIUM_EASE_OUT_QUAD);
    CHECK(!SodiumIsTweenDone(&tween));
    CHECK_NEAR(SodiumGetTweenValue(&tween), 0.0, 0.001);
    CHECK_NEAR(SodiumUpdateTween(&tween, 0.5f), 75.0, 0.001);
    CHECK(!SodiumIsTweenDone(&tween));
    CHECK_NEAR(SodiumUpdateTween(&tween, 0.5f), 100.0, 0.001);
    CHECK(SodiumIsTweenDone(&tween));
    CHECK_NEAR(SodiumUpdateTween(&tween, 1.0f), 100.0, 0.001);

    SodiumStartTween(&tween, 10.0f, 20.0f, 0.0f, SODIUM_EASE_LINEAR);
    CHECK(SodiumIsTweenDone(&tween));
    CHECK_NEAR(SodiumGetTweenValue(&tween), 20.0, 0.001);

    SodiumStartTween(&tween, 0.0f, 10.0f, 1.0f, SODIUM_EASE_LINEAR);
    CHECK_NEAR(SodiumUpdateTween(&tween, -1.0f), 0.0, 0.001);
    CHECK_NEAR(SodiumUpdateTween(&tween, NAN), 0.0, 0.001);
}

static void test_vec2_tweens(void) {
    SodiumVec2Tween tween;
    SodiumStartVec2Tween(&tween, (SodiumVec2){0.0f, 0.0f}, (SodiumVec2){10.0f, 20.0f}, 1.0f,
                         SODIUM_EASE_LINEAR);
    CHECK(!SodiumIsVec2TweenDone(&tween));
    SodiumVec2 value = SodiumGetVec2TweenValue(&tween);
    CHECK_NEAR(value.x, 0.0, 0.001);
    CHECK_NEAR(value.y, 0.0, 0.001);
    value = SodiumUpdateVec2Tween(&tween, 0.5f);
    CHECK_NEAR(value.x, 5.0, 0.001);
    CHECK_NEAR(value.y, 10.0, 0.001);
    value = SodiumUpdateVec2Tween(&tween, 0.5f);
    CHECK_NEAR(value.x, 10.0, 0.001);
    CHECK_NEAR(value.y, 20.0, 0.001);
    CHECK(SodiumIsVec2TweenDone(&tween));
    SodiumStartVec2Tween(&tween, (SodiumVec2){1.0f, 2.0f}, (SodiumVec2){3.0f, 4.0f}, 0.0f,
                         SODIUM_EASE_LINEAR);
    CHECK(SodiumIsVec2TweenDone(&tween));
    value = SodiumGetVec2TweenValue(&tween);
    CHECK_NEAR(value.x, 3.0, 0.001);
    CHECK_NEAR(value.y, 4.0, 0.001);
    value = SodiumUpdateVec2Tween(NULL, 0.1f);
    CHECK_NEAR(value.x, 0.0, 0.001);
    CHECK(!SodiumIsVec2TweenDone(NULL));
}

static void test_animation_states(void) {
    const SodiumAnimationState states[] = {
        {"idle", {{1, 1}, 0, 2, 0.1f, 0}, 1},
        {"walk", {{1, 1}, 0, 4, 0.1f, 1}, -1},
    };
    SodiumAnimationStateMachine machine;
    SodiumInitAnimationStateMachine(&machine, states, 2);
    CHECK(SodiumGetAnimationStateName(&machine, 0) != NULL);
    CHECK(SodiumGetAnimationStateName(&machine, -1) == NULL);
    CHECK(!SodiumPlayAnimationState(&machine, "missing"));
    CHECK(SodiumPlayAnimationState(&machine, "idle"));
    CHECK(machine.current == 0);
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    CHECK(machine.player.frame == 1);
    CHECK(!SodiumIsAnimationStateFinished(&machine));
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    CHECK(machine.current == 1);
    CHECK(!SodiumIsAnimationStateFinished(&machine));
    SodiumUpdateAnimationStateMachine(&machine, 10.0f);
    CHECK(machine.current == 1);
    CHECK(!SodiumIsAnimationStateFinished(&machine));

    const SodiumAnimationState single[] = {{"once", {{1, 1}, 0, 2, 0.1f, 0}, -1}};
    SodiumInitAnimationStateMachine(&machine, single, 1);
    CHECK(SodiumPlayAnimationState(&machine, "once"));
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    CHECK(SodiumIsAnimationStateFinished(&machine));

    const SodiumAnimationState staticStates[] = {
        {"static", {{1, 1}, 0, 1, 0.1f, 0}, 1},
        {"loop", {{1, 1}, 0, 2, 0.1f, 1}, -1},
    };
    SodiumInitAnimationStateMachine(&machine, staticStates, 2);
    CHECK(SodiumPlayAnimationState(&machine, "static"));
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    CHECK(machine.current == 1);
    CHECK(!SodiumIsAnimationStateFinished(&machine));
    SodiumUpdateAnimationStateMachine(&machine, 0.1f);
    CHECK(!SodiumIsAnimationStateFinished(&machine));

    SodiumAnimationStateMachine empty;
    SodiumInitAnimationStateMachine(&empty, NULL, 0);
    CHECK(!SodiumPlayAnimationState(&empty, "idle"));
    CHECK(SodiumGetAnimationStateName(&empty, 0) == NULL);
    SodiumUpdateAnimationStateMachine(NULL, 0.1f);
}

static void test_collision_layers(void) {
    const SodiumCollisionLayer player = {1u << 0, 1u << 1};
    const SodiumCollisionLayer wall = {1u << 1, 1u << 0};
    const SodiumCollisionLayer ghost = {1u << 0, 0u};
    CHECK(SodiumCollisionLayersMatch(player, wall));
    CHECK(!SodiumCollisionLayersMatch(player, ghost));
    CHECK(!SodiumCollisionLayersMatch(wall, ghost));

    const SodiumCollisionBody bodyA = {{0.0f, 0.0f, 10.0f, 10.0f}, player};
    const SodiumCollisionBody bodyB = {{5.0f, 5.0f, 10.0f, 10.0f}, wall};
    const SodiumCollisionBody bodyC = {{5.0f, 5.0f, 10.0f, 10.0f}, ghost};
    CHECK(SodiumCollisionBodiesOverlap(&bodyA, &bodyB));
    CHECK(!SodiumCollisionBodiesOverlap(&bodyA, &bodyC));
    CHECK(!SodiumCollisionBodiesOverlap(NULL, &bodyB));
}

static void test_spatial_grid(void) {
    SodiumSpatialGrid* grid = SodiumCreateSpatialGrid((SodiumRectangle){0.0f, 0.0f, 100.0f, 100.0f},
                                                      10, 10);
    CHECK(grid != NULL);
    CHECK(SodiumCreateSpatialGrid((SodiumRectangle){0.0f, 0.0f, 0.0f, 10.0f}, 10, 10) == NULL);
    CHECK(SodiumCreateSpatialGrid((SodiumRectangle){0.0f, 0.0f, 10.0f, 10.0f}, 0, 10) == NULL);
    CHECK(SodiumCreateSpatialGrid((SodiumRectangle){NAN, 0.0f, 10.0f, 10.0f}, 10, 10) == NULL);
    CHECK(SodiumInsertSpatialItem(grid, (SodiumRectangle){NAN, 0.0f, 1.0f, 1.0f}, 0) == -1);
    CHECK(SodiumInsertSpatialItem(grid, (SodiumRectangle){0.0f, 0.0f, INFINITY, 1.0f}, 0) ==
          -1);
    CHECK(SodiumInsertSpatialItem(grid, (SodiumRectangle){10.0f, 10.0f, 5.0f, 5.0f}, 7) == 0);
    CHECK(SodiumInsertSpatialItem(grid, (SodiumRectangle){90.0f, 90.0f, 5.0f, 5.0f}, 9) == 1);
    CHECK(SodiumInsertSpatialItem(grid, (SodiumRectangle){45.0f, 45.0f, 10.0f, 10.0f}, 3) == 2);
    CHECK(SodiumGetSpatialItemCount(grid) == 3);

    int items[8];
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){0.0f, 0.0f, 20.0f, 20.0f}, items, 8) == 1);
    CHECK(items[0] == 0);
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){0.0f, 0.0f, 100.0f, 100.0f}, items, 8) ==
          3);
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){44.0f, 44.0f, 2.0f, 2.0f}, items, 8) ==
          1);
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){0.0f, 0.0f, 100.0f, 100.0f}, items, 1) ==
          3);
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){200.0f, 200.0f, 10.0f, 10.0f}, items,
                                 8) == 0);
    CHECK(SodiumQuerySpatialCircle(grid, (SodiumVec2){12.0f, 12.0f}, 1.0f, items, 8) == 1);
    CHECK(SodiumQuerySpatialCircle(grid, (SodiumVec2){50.0f, 50.0f}, 1.0f, items, 8) == 1);
    CHECK(SodiumQuerySpatialCircle(grid, (SodiumVec2){200.0f, 200.0f}, 1.0f, items, 8) == 0);
    CHECK(SodiumQuerySpatialCircle(grid, (SodiumVec2){0.0f, 0.0f}, -1.0f, items, 8) == 0);

    SodiumRectangle rectangle;
    int id = 0;
    CHECK(SodiumGetSpatialItem(grid, 0, &rectangle, &id));
    CHECK_NEAR(rectangle.x, 10.0, 0.001);
    CHECK(id == 7);
    CHECK(!SodiumGetSpatialItem(grid, 99, &rectangle, &id));
    SodiumClearSpatialGrid(grid);
    CHECK(SodiumGetSpatialItemCount(grid) == 0);
    CHECK(SodiumQuerySpatialGrid(grid, (SodiumRectangle){0.0f, 0.0f, 100.0f, 100.0f}, items, 8) ==
          0);
    SodiumDestroySpatialGrid(grid);

    CHECK(SodiumInsertSpatialItem(NULL, (SodiumRectangle){0.0f, 0.0f, 1.0f, 1.0f}, 0) == -1);
    CHECK(SodiumGetSpatialItemCount(NULL) == 0);
    CHECK(SodiumQuerySpatialGrid(NULL, (SodiumRectangle){0.0f, 0.0f, 1.0f, 1.0f}, items, 8) ==
          0);
    CHECK(SodiumQuerySpatialCircle(NULL, (SodiumVec2){0.0f, 0.0f}, 1.0f, items, 8) == 0);
    SodiumClearSpatialGrid(NULL);
    SodiumDestroySpatialGrid(NULL);
}

static void test_timers(void) {
    SodiumTimer timer;
    SodiumStartTimer(&timer, 1.0, 0);
    CHECK(SodiumIsTimerRunning(&timer));
    CHECK(!SodiumIsTimerDone(&timer));
    CHECK_NEAR(SodiumGetTimerProgress(&timer), 0.0, 0.001);
    SodiumUpdateTimer(&timer, 0.25);
    CHECK_NEAR(SodiumGetTimerProgress(&timer), 0.25, 0.001);
    CHECK_NEAR(SodiumGetTimerRemaining(&timer), 0.75, 0.001);
    SodiumUpdateTimer(&timer, NAN);
    CHECK_NEAR(SodiumGetTimerProgress(&timer), 0.25, 0.001);
    SodiumUpdateTimer(&timer, 1.0);
    CHECK(SodiumIsTimerDone(&timer));
    CHECK(!SodiumIsTimerRunning(&timer));
    CHECK(timer.laps == 1);
    CHECK_NEAR(SodiumGetTimerProgress(&timer), 1.0, 0.001);

    SodiumStartTimer(&timer, 0.5, 1);
    SodiumUpdateTimer(&timer, 1.2);
    CHECK(SodiumIsTimerRunning(&timer));
    CHECK(timer.laps == 2);
    CHECK_NEAR(timer.elapsed, 0.2, 0.001);
    CHECK_NEAR(SodiumGetTimerProgress(&timer), 0.4, 0.001);
    SodiumUpdateTimer(&timer, 0.3);
    CHECK(timer.laps == 3);
    CHECK_NEAR(timer.elapsed, 0.0, 0.001);
    SodiumStopTimer(&timer);
    CHECK(!SodiumIsTimerRunning(&timer));
    CHECK(!SodiumIsTimerDone(&timer));

    SodiumStartTimer(&timer, 0.0, 0);
    CHECK(SodiumIsTimerDone(&timer));
    CHECK(!SodiumIsTimerRunning(&timer));

    SodiumStartTimer(&timer, 1.0, 1);
    SodiumUpdateTimer(&timer, 1.0e20);
    CHECK(timer.laps > 1);
    CHECK(SodiumIsTimerRunning(&timer));
}

static void test_follow(void) {
    SodiumCamera camera = {{0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f};
    camera = SodiumFollowCamera(camera, (SodiumVec2){100.0f, 0.0f}, 10.0f, 0.1f);
    CHECK(camera.target.x > 60.0f && camera.target.x < 65.0f);
    for (int index = 0; index < 100; index++) {
        camera = SodiumFollowCamera(camera, (SodiumVec2){100.0f, 50.0f}, 10.0f, 0.1f);
    }
    CHECK_NEAR(camera.target.x, 100.0, 0.1);
    CHECK_NEAR(camera.target.y, 50.0, 0.1);
    const SodiumCamera unchanged = SodiumFollowCamera(camera, (SodiumVec2){0.0f, 0.0f},
                                                      0.0f, 0.1f);
    CHECK_NEAR(unchanged.target.x, camera.target.x, 0.001);
    const SodiumCamera unchangedDelta = SodiumFollowCamera(camera, (SodiumVec2){0.0f, 0.0f},
                                                           10.0f, 0.0f);
    CHECK_NEAR(unchangedDelta.target.y, camera.target.y, 0.001);
}

static void test_camera_helpers(void) {
    SodiumCamera camera = {{0.0f, 0.0f}, {10.0f, 20.0f}, 0.0f, 1.0f};
    camera = SodiumPanCamera(camera, (SodiumVec2){5.0f, -3.0f});
    CHECK_NEAR(camera.target.x, 15.0, 0.001);
    CHECK_NEAR(camera.target.y, 17.0, 0.001);
    const SodiumCamera pinned = SodiumPanCamera(camera, (SodiumVec2){NAN, 0.0f});
    CHECK_NEAR(pinned.target.x, camera.target.x, 0.001);

    SodiumCamera zoom = {{0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f};
    zoom = SodiumZoomCamera(zoom, (SodiumVec2){100.0f, 0.0f}, 2.0f, 0.1f, 10.0f);
    CHECK_NEAR(zoom.zoom, 2.0, 0.001);
    CHECK_NEAR(zoom.target.x, 50.0, 0.001);
    CHECK_NEAR(zoom.target.y, 0.0, 0.001);
    zoom = SodiumZoomCamera(zoom, (SodiumVec2){0.0f, 0.0f}, 100.0f, 0.1f, 3.0f);
    CHECK_NEAR(zoom.zoom, 3.0, 0.001);
    const SodiumCamera zoomInvalid =
        SodiumZoomCamera(zoom, (SodiumVec2){0.0f, 0.0f}, 0.0f, 0.1f, 3.0f);
    CHECK_NEAR(zoomInvalid.zoom, 3.0, 0.001);

    SodiumCamera clamped = {{0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f};
    clamped = SodiumClampCamera(clamped, (SodiumRectangle){0.0f, 0.0f, 200.0f, 200.0f},
                                (SodiumVec2){100.0f, 100.0f});
    CHECK_NEAR(clamped.target.x, 50.0, 0.001);
    CHECK_NEAR(clamped.target.y, 50.0, 0.001);
    clamped.target = (SodiumVec2){100.0f, 100.0f};
    clamped = SodiumClampCamera(clamped, (SodiumRectangle){0.0f, 0.0f, 200.0f, 200.0f},
                                (SodiumVec2){100.0f, 100.0f});
    CHECK_NEAR(clamped.target.x, 100.0, 0.001);
    clamped.target = (SodiumVec2){0.0f, 0.0f};
    clamped.rotation = 45.0f;
    clamped = SodiumClampCamera(clamped, (SodiumRectangle){0.0f, 0.0f, 200.0f, 200.0f},
                                (SodiumVec2){100.0f, 100.0f});
    CHECK_NEAR(clamped.target.x, 70.7107, 0.01);
    CHECK_NEAR(clamped.target.y, 70.7107, 0.01);

    SodiumCamera3D orbit = {{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
                            60.0f, SODIUM_PROJECTION_PERSPECTIVE};
    SodiumCamera3DInput input = {0};
    SodiumCamera3D updated = SodiumUpdateCameraOrbital(orbit, input, 0.01f);
    CHECK_NEAR(SodiumVec3Distance(updated.position, updated.target), 5.0, 0.001);
    input.wheel = 2.0f;
    updated = SodiumUpdateCameraOrbital(orbit, input, 0.01f);
    CHECK_NEAR(SodiumVec3Distance(updated.position, updated.target), 3.0, 0.001);
    CHECK_NEAR(updated.target.z, 0.0, 0.001);
    input.wheel = 0.0f;
    input.mouseDelta = (SodiumVec2){20.0f, 0.0f};
    updated = SodiumUpdateCameraOrbital(orbit, input, 0.01f);
    CHECK_NEAR(SodiumVec3Distance(updated.position, updated.target), 5.0, 0.001);
    CHECK(fabsf(updated.position.x) > 0.1f);
    CHECK_NEAR(updated.target.z, 0.0, 0.001);

    input = (SodiumCamera3DInput){0};
    updated = SodiumUpdateCameraFirstPerson(orbit, input, 0.5f, 10.0f, 0.01f);
    CHECK_NEAR(updated.position.z, 5.0, 0.001);
    CHECK_NEAR(updated.target.z, 0.0, 0.001);
    input.forward = 1.0f;
    updated = SodiumUpdateCameraFirstPerson(orbit, input, 0.5f, 10.0f, 0.01f);
    CHECK_NEAR(updated.position.z, 0.0, 0.001);
    CHECK_NEAR(updated.target.z, -5.0, 0.001);

    input = (SodiumCamera3DInput){0};
    input.forward = 1.0f;
    updated = SodiumUpdateCameraFree(orbit, input, 0.5f, 10.0f, 0.01f);
    CHECK_NEAR(updated.position.z, 0.0, 0.001);
    CHECK_NEAR(updated.target.z, -5.0, 0.001);

    input = (SodiumCamera3DInput){0};
    input.forward = 1.0f;
    updated = SodiumUpdateCameraThirdPerson(orbit, input, 0.5f, 10.0f, 0.01f);
    CHECK_NEAR(updated.target.z, -5.0, 0.001);
    CHECK_NEAR(updated.position.z, 0.0, 0.001);
    CHECK_NEAR(SodiumVec3Distance(updated.position, updated.target), 5.0, 0.001);

    input = (SodiumCamera3DInput){0};
    input.wheel = 2.0f;
    updated = SodiumUpdateCameraOrbital(orbit, input, 0.01f);
    CHECK_NEAR(updated.position.z, 3.0, 0.001);
    const SodiumCamera3D untouched =
        SodiumUpdateCameraOrbital(orbit, (SodiumCamera3DInput){0}, NAN);
    CHECK_NEAR(untouched.position.z, 5.0, 0.001);
}

static int mesh_winding_matches_normals(SodiumMesh mesh) {
    if (mesh.positions == NULL || mesh.normals == NULL || mesh.vertexCount <= 0) {
        return 0;
    }
    const int triangles = mesh.indexCount > 0 ? mesh.indexCount / 3 : mesh.vertexCount / 3;
    for (int triangle = 0; triangle < triangles; triangle++) {
        int indices[3];
        for (int corner = 0; corner < 3; corner++) {
            indices[corner] =
                mesh.indexCount > 0 ? (int)mesh.indices[triangle * 3 + corner]
                                    : triangle * 3 + corner;
        }
        const SodiumVec3 p0 = mesh.positions[indices[0]];
        const SodiumVec3 p1 = mesh.positions[indices[1]];
        const SodiumVec3 p2 = mesh.positions[indices[2]];
        const SodiumVec3 edge0 = SodiumVec3Subtract(p1, p0);
        const SodiumVec3 edge1 = SodiumVec3Subtract(p2, p0);
        const SodiumVec3 cross = SodiumVec3Cross(edge0, edge1);
        if (!(SodiumVec3LengthSquared(cross) > 0.000001f)) {
            continue;
        }
        const SodiumVec3 face = SodiumVec3Normalize(cross);
        const SodiumVec3 normal = SodiumVec3Normalize(
            SodiumVec3Add(SodiumVec3Add(mesh.normals[indices[0]], mesh.normals[indices[1]]),
                          mesh.normals[indices[2]]));
        if (SodiumVec3Dot(face, normal) <= 0.0f) {
            return 0;
        }
    }
    return 1;
}

static void test_mesh_generation(void) {
    SodiumMesh cube = SodiumGenMeshCube(2.0f, 4.0f, 6.0f);
    CHECK(cube.vertexCount == 24);
    CHECK(cube.indexCount == 36);
    CHECK(cube.positions != NULL && cube.normals != NULL && cube.texcoords != NULL);
    CHECK(cube.indices != NULL);
    CHECK(mesh_winding_matches_normals(cube));
    const SodiumBoundingBox cubeBox = SodiumGetMeshBoundingBox(cube);
    CHECK_NEAR(cubeBox.min.x, -1.0, 0.001);
    CHECK_NEAR(cubeBox.max.x, 1.0, 0.001);
    CHECK_NEAR(cubeBox.min.y, -2.0, 0.001);
    CHECK_NEAR(cubeBox.max.y, 2.0, 0.001);
    CHECK_NEAR(cubeBox.min.z, -3.0, 0.001);
    CHECK_NEAR(cubeBox.max.z, 3.0, 0.001);
    CHECK(SodiumGenMeshTangents(&cube));
    CHECK(cube.tangents != NULL);
    for (int index = 0; index < cube.vertexCount; index++) {
        const SodiumVec4 tangent = cube.tangents[index];
        const float length = sqrtf(tangent.x * tangent.x + tangent.y * tangent.y +
                                   tangent.z * tangent.z);
        CHECK_NEAR(length, 1.0, 0.001);
        CHECK(tangent.w == 1.0f || tangent.w == -1.0f);
    }
    SodiumUnloadMesh(&cube);
    CHECK(cube.positions == NULL && cube.vertexCount == 0);

    SodiumMesh sphere = SodiumGenMeshSphere(1.0f, 8, 12);
    CHECK(sphere.vertexCount == 9 * 13);
    CHECK(sphere.indexCount == 8 * 12 * 6);
    CHECK(mesh_winding_matches_normals(sphere));
    const SodiumBoundingBox sphereBox = SodiumGetMeshBoundingBox(sphere);
    CHECK_NEAR(sphereBox.min.x, -1.0, 0.001);
    CHECK_NEAR(sphereBox.max.x, 1.0, 0.001);
    CHECK_NEAR(sphereBox.min.y, -1.0, 0.001);
    CHECK_NEAR(sphereBox.max.y, 1.0, 0.001);
    CHECK(SodiumGenMeshTangents(&sphere));
    SodiumUnloadMesh(&sphere);

    SodiumMesh cylinder = SodiumGenMeshCylinder(1.0f, 2.0f, 8);
    CHECK(cylinder.vertexCount == 38);
    CHECK(cylinder.indexCount == 96);
    CHECK(mesh_winding_matches_normals(cylinder));
    const SodiumBoundingBox cylinderBox = SodiumGetMeshBoundingBox(cylinder);
    CHECK_NEAR(cylinderBox.min.y, -1.0, 0.001);
    CHECK_NEAR(cylinderBox.max.y, 1.0, 0.001);
    CHECK_NEAR(cylinderBox.min.x, -1.0, 0.001);
    CHECK_NEAR(cylinderBox.max.x, 1.0, 0.001);
    SodiumUnloadMesh(&cylinder);

    SodiumMesh torus = SodiumGenMeshTorus(3.0f, 1.0f, 8, 8);
    CHECK(torus.vertexCount == 9 * 9);
    CHECK(torus.indexCount == 8 * 8 * 6);
    CHECK(mesh_winding_matches_normals(torus));
    const SodiumBoundingBox torusBox = SodiumGetMeshBoundingBox(torus);
    CHECK_NEAR(torusBox.min.x, -4.0, 0.001);
    CHECK_NEAR(torusBox.max.x, 4.0, 0.001);
    CHECK_NEAR(torusBox.min.y, -1.0, 0.001);
    CHECK_NEAR(torusBox.max.y, 1.0, 0.001);
    SodiumUnloadMesh(&torus);

    SodiumMesh plane = SodiumGenMeshPlane(4.0f, 6.0f, 4, 3);
    CHECK(plane.vertexCount == 5 * 4);
    CHECK(plane.indexCount == 4 * 3 * 6);
    CHECK(mesh_winding_matches_normals(plane));
    const SodiumBoundingBox planeBox = SodiumGetMeshBoundingBox(plane);
    CHECK_NEAR(planeBox.min.x, -2.0, 0.001);
    CHECK_NEAR(planeBox.max.x, 2.0, 0.001);
    CHECK_NEAR(planeBox.min.z, -3.0, 0.001);
    CHECK_NEAR(planeBox.max.z, 3.0, 0.001);
    CHECK_NEAR(planeBox.min.y, 0.0, 0.001);
    CHECK_NEAR(planeBox.max.y, 0.0, 0.001);
    SodiumUnloadMesh(&plane);

    unsigned char heightPixels[2 * 2 * 4] = {
        0, 0, 0, 255, 255, 255, 255, 255, 0, 0, 0, 255, 255, 255, 255, 255};
    const SodiumImage heightImage = {heightPixels, 2, 2};
    SodiumMesh heightmap = SodiumGenMeshHeightmap(heightImage, (SodiumVec3){2.0f, 1.0f, 2.0f});
    CHECK(heightmap.vertexCount == 4);
    CHECK(heightmap.indexCount == 6);
    CHECK(mesh_winding_matches_normals(heightmap));
    const SodiumBoundingBox heightBox = SodiumGetMeshBoundingBox(heightmap);
    CHECK_NEAR(heightBox.min.x, -1.0, 0.001);
    CHECK_NEAR(heightBox.max.x, 1.0, 0.001);
    CHECK_NEAR(heightBox.min.z, -1.0, 0.001);
    CHECK_NEAR(heightBox.max.z, 1.0, 0.001);
    CHECK_NEAR(heightBox.min.y, 0.0, 0.001);
    CHECK_NEAR(heightBox.max.y, 1.0, 0.001);
    SodiumUnloadMesh(&heightmap);

    SodiumMesh poly = SodiumGenMeshPoly(5, 2.0f);
    CHECK(poly.vertexCount == 6);
    CHECK(poly.indexCount == 15);
    CHECK(mesh_winding_matches_normals(poly));
    const SodiumBoundingBox polyBox = SodiumGetMeshBoundingBox(poly);
    CHECK_NEAR(polyBox.min.y, -1.9021, 0.001);
    CHECK_NEAR(polyBox.max.y, 1.9021, 0.001);
    CHECK_NEAR(polyBox.min.z, 0.0, 0.001);
    CHECK_NEAR(polyBox.max.z, 0.0, 0.001);
    SodiumUnloadMesh(&poly);

    SodiumMesh invalid = SodiumGenMeshCube(0.0f, 1.0f, 1.0f);
    CHECK(invalid.positions == NULL && invalid.vertexCount == 0);
    invalid = SodiumGenMeshSphere(1.0f, 1, 8);
    CHECK(invalid.positions == NULL);
    invalid = SodiumGenMeshCylinder(1.0f, 1.0f, 2);
    CHECK(invalid.positions == NULL);
    invalid = SodiumGenMeshTorus(1.0f, 1.0f, 2, 8);
    CHECK(invalid.positions == NULL);
    invalid = SodiumGenMeshPlane(1.0f, 1.0f, 0, 1);
    CHECK(invalid.positions == NULL);
    invalid = SodiumGenMeshPoly(2, 1.0f);
    CHECK(invalid.positions == NULL);
    const SodiumImage emptyImage = {NULL, 0, 0};
    invalid = SodiumGenMeshHeightmap(emptyImage, (SodiumVec3){1.0f, 1.0f, 1.0f});
    CHECK(invalid.positions == NULL);

    CHECK(!SodiumGenMeshTangents(NULL));
    SodiumMesh noNormals = SodiumGenMeshCube(1.0f, 1.0f, 1.0f);
    free(noNormals.normals);
    noNormals.normals = NULL;
    CHECK(!SodiumGenMeshTangents(&noNormals));
    SodiumUnloadMesh(&noNormals);
    SodiumUnloadMesh(NULL);

    const SodiumBoundingBox emptyBox = SodiumGetMeshBoundingBox((SodiumMesh){0});
    CHECK_NEAR(emptyBox.min.x, 0.0, 0.001);
    CHECK_NEAR(emptyBox.max.z, 0.0, 0.001);

    SodiumMesh exported = SodiumGenMeshCube(1.0f, 2.0f, 3.0f);
    const char* exportPath = "sodium_test_mesh.obj";
    CHECK(SodiumExportMesh(exported, exportPath));
    CHECK(SodiumGetFileLength(exportPath) > 0);
    remove(exportPath);
    CHECK(!SodiumExportMesh(exported, NULL));
    SodiumUnloadMesh(&exported);
    CHECK(!SodiumExportMesh((SodiumMesh){0}, "sodium_test_mesh.obj"));
}

static void test_color_helpers(void) {
    const SodiumColor color = SodiumGetColor(0x11223344u);
    CHECK(color.r == 0x11 && color.g == 0x22 && color.b == 0x33 && color.a == 0x44);
    CHECK(SodiumColorToInt(color) == 0x11223344u);
    const SodiumVec4 normalized = SodiumColorNormalize((SodiumColor){255, 0, 128, 64});
    CHECK_NEAR(normalized.x, 1.0, 0.001);
    CHECK_NEAR(normalized.z, 128.0 / 255.0, 0.001);
    const SodiumColor roundTrip = SodiumColorFromNormalized(normalized);
    CHECK(roundTrip.r == 255 && roundTrip.g == 0 && roundTrip.b == 128 && roundTrip.a == 64);
    const SodiumVec3 red = SodiumColorToHSV((SodiumColor){255, 0, 0, 255});
    CHECK_NEAR(red.x, 0.0, 0.01);
    CHECK_NEAR(red.y, 1.0, 0.01);
    CHECK_NEAR(red.z, 1.0, 0.01);
    const SodiumColor green = SodiumColorFromHSV(120.0f, 1.0f, 1.0f);
    CHECK(green.r == 0 && green.g == 255 && green.b == 0);
    const SodiumColor blue = SodiumColorFromHSV(240.0f, 1.0f, 1.0f);
    CHECK(blue.r == 0 && blue.g == 0 && blue.b == 255);
    const SodiumColor tinted = SodiumColorTint((SodiumColor){200, 100, 50, 255},
                                               (SodiumColor){128, 128, 128, 255});
    CHECK(tinted.r == 100 && tinted.g == 50 && tinted.b == 25);
    CHECK(SodiumColorAlpha((SodiumColor){1, 2, 3, 255}, 0.5f).a == 128);
    const SodiumColor destination = {10, 20, 30, 255};
    const SodiumColor source = {200, 100, 50, 128};
    CHECK(SodiumColorToInt(SodiumColorAlphaBlend(destination, source,
                                                 (SodiumColor){255, 255, 255, 0})) ==
          SodiumColorToInt(destination));
    const SodiumColor opaqueBlend = SodiumColorAlphaBlend(
        destination, (SodiumColor){200, 100, 50, 255}, (SodiumColor){255, 255, 255, 255});
    CHECK(opaqueBlend.r == 200 && opaqueBlend.g == 100 && opaqueBlend.b == 50);
    const SodiumColor bright = SodiumColorBrightness((SodiumColor){100, 100, 100, 255}, 1.0f);
    CHECK(bright.r == 255);
    const SodiumColor dark = SodiumColorBrightness((SodiumColor){100, 100, 100, 255}, -1.0f);
    CHECK(dark.r == 0);
    const SodiumColor contrast = SodiumColorContrast((SodiumColor){128, 128, 128, 255}, 1.0f);
    CHECK(contrast.r == 128);
    const SodiumColor lerped = SodiumColorLerp((SodiumColor){0, 0, 0, 0},
                                               (SodiumColor){255, 255, 255, 255}, 0.5f);
    CHECK(lerped.r == 128 && lerped.a == 128);
}

static void test_text_helpers(void) {
    CHECK(SodiumTextLength("hello") == 5);
    CHECK(SodiumTextLength(NULL) == 0);
    CHECK(SodiumTextIsEqual("abc", "abc"));
    CHECK(!SodiumTextIsEqual("abc", "abd"));
    CHECK(!SodiumTextIsEqual(NULL, "abc"));
    char* formatted = SodiumTextFormat("%d-%s-%.2f", 7, "x", 3.5);
    CHECK(formatted != NULL && strcmp(formatted, "7-x-3.50") == 0);
    SodiumFree(formatted);
    CHECK(SodiumTextFormat(NULL) == NULL);

    char buffer[32] = "ab";
    int position = 2;
    SodiumTextAppend(buffer, "cd", &position);
    CHECK(strcmp(buffer, "abcd") == 0 && position == 4);
    SodiumTextAppend(buffer, "", &position);
    CHECK(position == 4);

    char* pascal = SodiumTextToPascal("hello world_test");
    CHECK(pascal != NULL && strcmp(pascal, "HelloWorldTest") == 0);
    SodiumFree(pascal);
    char* camel = SodiumTextToCamel("hello world_test");
    CHECK(camel != NULL && strcmp(camel, "helloWorldTest") == 0);
    SodiumFree(camel);
    char* snake = SodiumTextToSnake("hello world Test");
    CHECK(snake != NULL && strcmp(snake, "hello_world_test") == 0);
    SodiumFree(snake);
    char* numeric = SodiumTextToPascal("3d model");
    CHECK(numeric != NULL && strcmp(numeric, "3dModel") == 0);
    SodiumFree(numeric);
    CHECK(SodiumTextToPascal(NULL) == NULL);
    CHECK(SodiumTextToCamel(NULL) == NULL);
    CHECK(SodiumTextToSnake(NULL) == NULL);
}

static void test_point_collisions(void) {
    const SodiumRectangle rectangle = {0.0f, 0.0f, 10.0f, 10.0f};
    CHECK(SodiumPointInRectangle((SodiumVec2){5.0f, 5.0f}, rectangle));
    CHECK(SodiumPointInRectangle((SodiumVec2){0.0f, 10.0f}, rectangle));
    CHECK(!SodiumPointInRectangle((SodiumVec2){10.1f, 5.0f}, rectangle));
    CHECK(SodiumPointInRectangle((SodiumVec2){5.0f, 5.0f},
                                 (SodiumRectangle){10.0f, 10.0f, -10.0f, -10.0f}));
    CHECK(!SodiumPointInRectangle((SodiumVec2){NAN, 5.0f}, rectangle));
    CHECK(SodiumPointInCircle((SodiumVec2){1.0f, 0.0f}, (SodiumVec2){0.0f, 0.0f}, 1.0f));
    CHECK(!SodiumPointInCircle((SodiumVec2){2.0f, 0.0f}, (SodiumVec2){0.0f, 0.0f}, 1.0f));
    CHECK(!SodiumPointInCircle((SodiumVec2){0.0f, 0.0f}, (SodiumVec2){0.0f, 0.0f}, -1.0f));
    CHECK(SodiumPointInTriangle((SodiumVec2){1.0f, 1.0f}, (SodiumVec2){0.0f, 0.0f},
                                (SodiumVec2){4.0f, 0.0f}, (SodiumVec2){0.0f, 4.0f}));
    CHECK(SodiumPointInTriangle((SodiumVec2){0.0f, 0.0f}, (SodiumVec2){0.0f, 0.0f},
                                (SodiumVec2){4.0f, 0.0f}, (SodiumVec2){0.0f, 4.0f}));
    CHECK(!SodiumPointInTriangle((SodiumVec2){3.0f, 3.0f}, (SodiumVec2){0.0f, 0.0f},
                                 (SodiumVec2){4.0f, 0.0f}, (SodiumVec2){0.0f, 4.0f}));
    CHECK(SodiumPointNearLine((SodiumVec2){5.0f, 2.0f}, (SodiumVec2){0.0f, 0.0f},
                              (SodiumVec2){10.0f, 0.0f}, 2.0f));
    CHECK(!SodiumPointNearLine((SodiumVec2){5.0f, 3.0f}, (SodiumVec2){0.0f, 0.0f},
                               (SodiumVec2){10.0f, 0.0f}, 2.0f));
    CHECK(SodiumPointNearLine((SodiumVec2){-1.0f, 0.0f}, (SodiumVec2){0.0f, 0.0f},
                              (SodiumVec2){0.0f, 0.0f}, 1.0f));
    const SodiumRectangle overlap = SodiumGetCollisionRectangle(
        (SodiumRectangle){0.0f, 0.0f, 10.0f, 10.0f},
        (SodiumRectangle){5.0f, 5.0f, 10.0f, 10.0f});
    CHECK_NEAR(overlap.x, 5.0, 0.001);
    CHECK_NEAR(overlap.y, 5.0, 0.001);
    CHECK_NEAR(overlap.width, 5.0, 0.001);
    CHECK_NEAR(overlap.height, 5.0, 0.001);
    const SodiumRectangle none = SodiumGetCollisionRectangle(
        (SodiumRectangle){0.0f, 0.0f, 1.0f, 1.0f},
        (SodiumRectangle){4.0f, 4.0f, 1.0f, 1.0f});
    CHECK_NEAR(none.width, 0.0, 0.001);
    CHECK_NEAR(none.height, 0.0, 0.001);
}

static void test_utf8_helpers(void) {
    const char* text = "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";
    CHECK(SodiumGetCodepointCount(text) == 4);
    CHECK(SodiumGetCodepointCount(NULL) == 0);
    CHECK(SodiumGetCodepointCount("") == 0);

    int size = -1;
    CHECK(SodiumGetCodepoint("", &size) == 0 && size == 0);
    CHECK(SodiumGetCodepoint(text, &size) == 'a' && size == 1);
    CHECK(SodiumGetCodepoint(text + 1, &size) == 0xE9 && size == 2);
    CHECK(SodiumGetCodepointNext(text + 3, &size) == 0x20AC && size == 3);
    CHECK(SodiumGetCodepointNext(text + 6, &size) == 0x1F600 && size == 4);

    const char* end = text + strlen(text);
    CHECK(SodiumGetCodepointPrevious(end, &size) == 0x1F600 && size == 4);
    CHECK(SodiumGetCodepointPrevious(text + 6, &size) == 0x20AC && size == 3);
    CHECK(SodiumGetCodepointPrevious(text + 3, &size) == 0xE9 && size == 2);
    CHECK(SodiumGetCodepointPrevious(text + 1, &size) == 'a' && size == 1);
    CHECK(SodiumGetCodepointPrevious(NULL, &size) == '?');

    int utf8Size = 0;
    const char* encoded = SodiumCodepointToUTF8('A', &utf8Size);
    CHECK(utf8Size == 1 && strcmp(encoded, "A") == 0);
    encoded = SodiumCodepointToUTF8(0x00E9, &utf8Size);
    CHECK(utf8Size == 2 && strcmp(encoded, "\xC3\xA9") == 0);
    encoded = SodiumCodepointToUTF8(0x20AC, &utf8Size);
    CHECK(utf8Size == 3 && strcmp(encoded, "\xE2\x82\xAC") == 0);
    encoded = SodiumCodepointToUTF8(0x1F600, &utf8Size);
    CHECK(utf8Size == 4 && strcmp(encoded, "\xF0\x9F\x98\x80") == 0);
    encoded = SodiumCodepointToUTF8(-1, &utf8Size);
    CHECK(utf8Size == 1 && strcmp(encoded, "?") == 0);
    encoded = SodiumCodepointToUTF8(0xD800, &utf8Size);
    CHECK(utf8Size == 1 && strcmp(encoded, "?") == 0);
    CHECK(strcmp(SodiumCodepointToUTF8('B', NULL), "B") == 0);

    const int codepoints[] = {'a', 0x00E9, 0x20AC, 0x1F600};
    char* converted = SodiumTextCodepointsToUTF8(codepoints, 4);
    CHECK(converted != NULL && strcmp(converted, text) == 0);
    SodiumFree(converted);
    const int invalidCodepoints[] = {-1, 0xD800, 0x110000};
    converted = SodiumTextCodepointsToUTF8(invalidCodepoints, 3);
    CHECK(converted != NULL && strcmp(converted, "???") == 0);
    SodiumFree(converted);
    CHECK(SodiumTextCodepointsToUTF8(NULL, 1) == NULL);
    CHECK(SodiumTextCodepointsToUTF8(codepoints, 0) == NULL);

    int count = -1;
    int* loaded = SodiumLoadCodepoints(text, &count);
    CHECK(loaded != NULL && count == 4);
    if (loaded != NULL) {
        CHECK(loaded[0] == 'a' && loaded[1] == 0x00E9 && loaded[2] == 0x20AC &&
              loaded[3] == 0x1F600);
        SodiumUnloadCodepoints(loaded);
    }
    loaded = SodiumLoadCodepoints("", &count);
    CHECK(loaded == NULL && count == 0);
    loaded = SodiumLoadCodepoints(NULL, &count);
    CHECK(loaded == NULL && count == 0);
    CHECK(SodiumLoadCodepoints(text, NULL) == NULL);
    SodiumUnloadCodepoints(NULL);

    const char* overlong = "\xC0\x80";
    CHECK(SodiumGetCodepointCount(overlong) == 2);
    CHECK(SodiumGetCodepoint(overlong, &size) == '?' && size == 1);
    const char* surrogate = "\xED\xA0\x80";
    CHECK(SodiumGetCodepoint(surrogate, &size) == '?' && size == 1);
}

static int sodium_image_valid_for_test(const SodiumImage* image) {
    return image != NULL && image->pixels != NULL && image->width > 0 && image->height > 0;
}

static unsigned char* read_file_bytes(const char* path, int* size) {
    *size = 0;
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    const long length = ftell(file);
    if (length <= 0 || length > INT_MAX) {
        fclose(file);
        return NULL;
    }
    rewind(file);
    unsigned char* data = malloc((size_t)length);
    if (data == NULL) {
        fclose(file);
        return NULL;
    }
    const size_t read = fread(data, 1, (size_t)length, file);
    fclose(file);
    if (read != (size_t)length) {
        free(data);
        return NULL;
    }
    *size = (int)length;
    return data;
}

static void test_image_helpers(void) {
    SodiumImage image = SodiumGenImageColor(4, 4, (SodiumColor){10, 20, 30, 200});
    CHECK(sodium_image_valid_for_test(&image));
    CHECK(SodiumGetImageColor(image, 1, 1).r == 10);
    CHECK(SodiumGetImageColor(image, 1, 1).a == 200);
    CHECK(SodiumGetImageColor(image, -1, 0).a == 0);
    SodiumUnloadImage(&image);

    SodiumImage gradient =
        SodiumGenImageGradientLinear(3, 1, 0, (SodiumColor){255, 0, 0, 255},
                                     (SodiumColor){0, 0, 255, 255});
    CHECK(gradient.width == 3);
    CHECK(SodiumGetImageColor(gradient, 0, 0).r == 255);
    CHECK(SodiumGetImageColor(gradient, 2, 0).b == 255);
    CHECK(SodiumGetImageColor(gradient, 1, 0).r == 128);
    SodiumUnloadImage(&gradient);
    gradient = SodiumGenImageGradientLinear(1, 3, 1, (SodiumColor){255, 0, 0, 255},
                                            (SodiumColor){0, 0, 255, 255});
    CHECK(SodiumGetImageColor(gradient, 0, 0).r == 255);
    CHECK(SodiumGetImageColor(gradient, 0, 2).b == 255);
    SodiumUnloadImage(&gradient);
    gradient = SodiumGenImageGradientRadial(9, 9, 1.0f, (SodiumColor){255, 255, 255, 255},
                                            (SodiumColor){0, 0, 0, 255});
    CHECK(SodiumGetImageColor(gradient, 4, 4).r > 240);
    CHECK(SodiumGetImageColor(gradient, 0, 0).r < 40);
    SodiumUnloadImage(&gradient);
    gradient = SodiumGenImageGradientSquare(5, 5, 1.0f, (SodiumColor){255, 255, 255, 255},
                                            (SodiumColor){0, 0, 0, 255});
    CHECK(SodiumGetImageColor(gradient, 2, 2).r > 240);
    CHECK(SodiumGetImageColor(gradient, 0, 0).r < 80);
    SodiumUnloadImage(&gradient);

    SodiumImage checked =
        SodiumGenImageChecked(4, 4, 2, 2, (SodiumColor){255, 0, 0, 255},
                              (SodiumColor){0, 0, 255, 255});
    CHECK(SodiumGetImageColor(checked, 0, 0).r == 255);
    CHECK(SodiumGetImageColor(checked, 2, 0).b == 255);
    CHECK(SodiumGetImageColor(checked, 0, 2).b == 255);
    CHECK(SodiumGetImageColor(checked, 2, 2).r == 255);
    SodiumUnloadImage(&checked);

    SodiumImage noise = SodiumGenImageWhiteNoise(8, 8, 1.0f);
    CHECK(sodium_image_valid_for_test(&noise));
    SodiumUnloadImage(&noise);
    noise = SodiumGenImagePerlinNoise(8, 8, 0, 0, 4.0f);
    CHECK(sodium_image_valid_for_test(&noise));
    SodiumUnloadImage(&noise);
    noise = SodiumGenImageCellular(8, 8, 4);
    CHECK(sodium_image_valid_for_test(&noise));
    SodiumUnloadImage(&noise);

    SodiumImage text = SodiumGenImageText(32, 16, "A");
    CHECK(sodium_image_valid_for_test(&text));
    int opaque = 0;
    for (int y = 0; y < text.height; y++) {
        for (int x = 0; x < text.width; x++) {
            if (SodiumGetImageColor(text, x, y).a > 0) {
                opaque = 1;
            }
        }
    }
    CHECK(opaque);
    SodiumUnloadImage(&text);
    text = SodiumImageText("Hi", 8, (SodiumColor){255, 255, 255, 255});
    CHECK(sodium_image_valid_for_test(&text));
    SodiumUnloadImage(&text);
    text = SodiumGenImageColor(20, 20, (SodiumColor){0, 0, 0, 0});
    SodiumImageDrawText(&text, "A", 0, 0, 8, (SodiumColor){255, 255, 255, 255});
    opaque = 0;
    for (int y = 0; y < text.height; y++) {
        for (int x = 0; x < text.width; x++) {
            if (SodiumGetImageColor(text, x, y).a > 0) {
                opaque = 1;
            }
        }
    }
    CHECK(opaque);
    SodiumUnloadImage(&text);

    SodiumImage copy = SodiumGenImageColor(2, 2, (SodiumColor){1, 2, 3, 4});
    SodiumImage duplicate = SodiumImageCopy(copy);
    CHECK(sodium_image_valid_for_test(&duplicate));
    CHECK(SodiumGetImageColor(duplicate, 0, 0).g == 2);
    duplicate.pixels[0] = 99;
    CHECK(copy.pixels[0] == 1);
    SodiumUnloadImage(&duplicate);
    SodiumUnloadImage(&copy);

    SodiumImage pot = SodiumGenImageColor(5, 3, (SodiumColor){7, 8, 9, 255});
    CHECK(SodiumImageToPOT(&pot, (SodiumColor){0, 0, 0, 0}));
    CHECK(pot.width == 8 && pot.height == 4);
    CHECK(SodiumGetImageColor(pot, 0, 0).r == 7);
    CHECK(SodiumGetImageColor(pot, 7, 3).a == 0);
    SodiumUnloadImage(&pot);

    SodiumImage source = SodiumGenImageColor(2, 2, (SodiumColor){50, 60, 70, 255});
    SodiumImage destination = SodiumGenImageColor(4, 4, (SodiumColor){0, 0, 0, 255});
    CHECK(SodiumImageBlit(&destination, source, (SodiumRectangle){0.0f, 0.0f, 2.0f, 2.0f},
                          (SodiumVec2){1.0f, 1.0f}));
    CHECK(SodiumGetImageColor(destination, 1, 1).r == 50);
    CHECK(SodiumGetImageColor(destination, 0, 0).r == 0);
    SodiumUnloadImage(&destination);
    destination = SodiumGenImageColor(4, 4, (SodiumColor){0, 0, 0, 255});
    SodiumImage translucent = SodiumGenImageColor(2, 2, (SodiumColor){255, 255, 255, 128});
    CHECK(SodiumImageDraw(&destination, translucent,
                          (SodiumRectangle){0.0f, 0.0f, 2.0f, 2.0f}, (SodiumVec2){0.0f, 0.0f},
                          (SodiumColor){255, 255, 255, 255}));
    const SodiumColor blended = SodiumGetImageColor(destination, 0, 0);
    CHECK(blended.r >= 127 && blended.r <= 129);
    SodiumUnloadImage(&translucent);
    SodiumUnloadImage(&destination);
    SodiumUnloadImage(&source);

    SodiumImage bordered = SodiumGenImageColor(4, 4, (SodiumColor){0, 0, 0, 0});
    SodiumImageDrawPixel(&bordered, 1, 1, (SodiumColor){255, 255, 255, 255});
    SodiumImageDrawPixel(&bordered, 2, 2, (SodiumColor){255, 255, 255, 255});
    const SodiumRectangle border = SodiumImageAlphaBorder(bordered, 0.0f);
    CHECK_NEAR(border.x, 1.0, 0.001);
    CHECK_NEAR(border.y, 1.0, 0.001);
    CHECK_NEAR(border.width, 2.0, 0.001);
    CHECK_NEAR(border.height, 2.0, 0.001);
    CHECK(SodiumImageAlphaCrop(&bordered, 0.0f));
    CHECK(bordered.width == 2 && bordered.height == 2);
    CHECK(SodiumGetImageColor(bordered, 0, 0).a == 255);
    SodiumUnloadImage(&bordered);

    SodiumImage color = SodiumGenImageColor(1, 1, (SodiumColor){10, 20, 30, 40});
    CHECK(SodiumImageColorInvert(&color));
    CHECK(SodiumGetImageColor(color, 0, 0).r == 245);
    CHECK(SodiumGetImageColor(color, 0, 0).a == 40);
    CHECK(SodiumImageColorGrayscale(&color));
    CHECK(SodiumGetImageColor(color, 0, 0).r == SodiumGetImageColor(color, 0, 0).g);
    SodiumUnloadImage(&color);

    SodiumImage drawn = SodiumGenImageColor(4, 4, (SodiumColor){0, 0, 0, 255});
    SodiumImageDrawRectangleRec(&drawn, (SodiumRectangle){1.0f, 1.0f, 2.0f, 2.0f},
                                (SodiumColor){1, 2, 3, 255});
    CHECK(SodiumGetImageColor(drawn, 1, 1).r == 1);
    SodiumUnloadImage(&drawn);
    drawn = SodiumGenImageColor(4, 4, (SodiumColor){0, 0, 0, 255});
    SodiumImageDrawRectangleLines(&drawn, (SodiumRectangle){0.0f, 0.0f, 4.0f, 4.0f}, 1,
                                  (SodiumColor){9, 9, 9, 255});
    CHECK(SodiumGetImageColor(drawn, 0, 0).r == 9);
    CHECK(SodiumGetImageColor(drawn, 1, 1).r == 0);
    SodiumUnloadImage(&drawn);

    SodiumImage format = SodiumGenImageColor(1, 1, (SodiumColor){1, 2, 3, 4});
    CHECK(SodiumImageFormat(&format, SODIUM_PIXEL_RGBA8));
    CHECK(SodiumImageFormat(&format, SODIUM_PIXEL_BGRA8));
    CHECK(SodiumGetImageColor(format, 0, 0).r == 3);
    CHECK(SodiumGetImageColor(format, 0, 0).b == 1);
    SodiumUnloadImage(&format);

    SodiumImage exported = SodiumGenImageColor(2, 2, (SodiumColor){11, 22, 33, 255});
    const char* pngPath = "sodium_test_image.png";
    CHECK(SodiumExportImage(exported, pngPath));
    int pngSize = 0;
    unsigned char* pngData = read_file_bytes(pngPath, &pngSize);
    CHECK(pngData != NULL && pngSize > 0);
    if (pngData != NULL) {
        SodiumImage loaded = SodiumLoadImageFromMemory("png", pngData, pngSize);
        CHECK(loaded.width == 2 && loaded.height == 2);
        CHECK(SodiumGetImageColor(loaded, 0, 0).r == 11);
        SodiumUnloadImage(&loaded);
        free(pngData);
    }
    remove(pngPath);
    SodiumUnloadImage(&exported);

    const char* rawPath = "sodium_test_image.raw";
    unsigned char rawData[2 + 2 * 2 * 4] = {0xAA, 0xBB, 1, 2, 3, 255,
                                             4, 5, 6, 255, 7, 8, 9, 255, 10, 11, 12, 255};
    FILE* rawFile = fopen(rawPath, "wb");
    CHECK(rawFile != NULL);
    if (rawFile != NULL) {
        CHECK(fwrite(rawData, 1, sizeof rawData, rawFile) == sizeof rawData);
        fclose(rawFile);
        SodiumImage raw = SodiumLoadImageRaw(rawPath, 2, 2, 2, SODIUM_PIXEL_RGBA8);
        CHECK(raw.width == 2 && raw.height == 2);
        CHECK(SodiumGetImageColor(raw, 0, 0).r == 1);
        CHECK(SodiumGetImageColor(raw, 1, 1).b == 12);
        SodiumUnloadImage(&raw);
    }
    remove(rawPath);
    int frames = -1;
    SodiumImage anim = SodiumLoadImageAnim("sodium_missing_animation.gif", &frames);
    CHECK(anim.pixels == NULL && frames == 0);
    SodiumUnloadImage(&anim);
}

static void test_extra_meshes_and_automation(void) {
    SodiumMesh cone = SodiumGenMeshCone(2.0f, 3.0f, 8);
    CHECK(cone.vertexCount == 34);
    CHECK(cone.indexCount == 48);
    CHECK(mesh_winding_matches_normals(cone));
    const SodiumBoundingBox coneBox = SodiumGetMeshBoundingBox(cone);
    CHECK_NEAR(coneBox.min.x, -2.0, 0.001);
    CHECK_NEAR(coneBox.max.x, 2.0, 0.001);
    CHECK_NEAR(coneBox.min.y, 0.0, 0.001);
    CHECK_NEAR(coneBox.max.y, 3.0, 0.001);
    SodiumUnloadMesh(&cone);
    CHECK(SodiumGenMeshCone(1.0f, 1.0f, 2).positions == NULL);

    unsigned char cubicPixels[2 * 2 * 4];
    memset(cubicPixels, 255, sizeof cubicPixels);
    const SodiumImage cubicImage = {cubicPixels, 2, 2};
    SodiumMesh cubic = SodiumGenMeshCubicmap(cubicImage, (SodiumVec3){1.0f, 1.0f, 1.0f});
    CHECK(cubic.vertexCount == 48);
    CHECK(cubic.indexCount == 72);
    CHECK(mesh_winding_matches_normals(cubic));
    const SodiumBoundingBox cubicBox = SodiumGetMeshBoundingBox(cubic);
    CHECK_NEAR(cubicBox.min.x, -0.5, 0.001);
    CHECK_NEAR(cubicBox.max.x, 1.5, 0.001);
    CHECK_NEAR(cubicBox.min.y, 0.0, 0.001);
    CHECK_NEAR(cubicBox.max.y, 1.0, 0.001);
    SodiumUnloadMesh(&cubic);
    const SodiumImage emptyCubic = {NULL, 0, 0};
    CHECK(SodiumGenMeshCubicmap(emptyCubic, (SodiumVec3){1.0f, 1.0f, 1.0f}).positions == NULL);

    CHECK(SodiumGetGestureDetected() == 0u);
    SodiumSetGesturesEnabled(SODIUM_GESTURE_TAP | SODIUM_GESTURE_DRAG);
    CHECK(SodiumGetGesturesEnabled() == (SODIUM_GESTURE_TAP | SODIUM_GESTURE_DRAG));
    CHECK(!SodiumIsGestureDetected(SODIUM_GESTURE_TAP));
    SodiumSetGesturesEnabled(0);

    SodiumAutomationEventList* list = SodiumCreateAutomationEventList(1);
    CHECK(list != NULL);
    SodiumAutomationEvent event;
    memset(&event, 0, sizeof event);
    event.type = SODIUM_AUTOMATION_KEY_DOWN;
    event.key = SODIUM_KEY_A;
    CHECK(SodiumAddAutomationEvent(list, event));
    event.type = SODIUM_AUTOMATION_KEY_UP;
    CHECK(SodiumAddAutomationEvent(list, event));
    CHECK(SodiumGetAutomationEventCount(list) == 2);
    const SodiumAutomationEvent firstEvent = SodiumGetAutomationEvent(list, 0);
    CHECK(firstEvent.type == SODIUM_AUTOMATION_KEY_DOWN);
    CHECK(firstEvent.key == SODIUM_KEY_A);
    CHECK(SodiumGetAutomationEvent(list, 2).type == SODIUM_AUTOMATION_KEY_DOWN);
    SodiumClearAutomationEventList(list);
    CHECK(SodiumGetAutomationEventCount(list) == 0);
    SodiumDestroyAutomationEventList(list);
    SodiumAutomationEventList* defaultList = SodiumCreateAutomationEventList(0);
    CHECK(defaultList != NULL);
    SodiumDestroyAutomationEventList(defaultList);
    CHECK(SodiumAddAutomationEvent(NULL, event) == 0);
    CHECK(SodiumGetAutomationEventCount(NULL) == 0);
    CHECK(!SodiumReplayAutomationEvent(NULL));
}

int main(void) {
    test_overlaps();
    test_rays();
    test_rays3d();
    test_segments();
    test_math_scalars();
    test_math_vec2();
    test_math_vec3();
    test_math_vec4();
    test_math_quaternions();
    test_math_matrices();
    test_easing();
    test_tweens();
    test_vec2_tweens();
    test_animation_states();
    test_collision_layers();
    test_spatial_grid();
    test_timers();
    test_follow();
    test_camera_helpers();
    test_mesh_generation();
    test_color_helpers();
    test_text_helpers();
    test_utf8_helpers();
    test_point_collisions();
    test_image_helpers();
    test_extra_meshes_and_automation();
    return test_finish("gameplay");
}
