using Sodium.Native;

namespace Sodium;

/// <summary>2D and 3D overlap and ray tests.</summary>
public static class Collision
{
    /// <summary>Returns true when the rectangles overlap.</summary>
    public static bool Rects(SodiumRectangle a, SodiumRectangle b)
    {
        return SodiumNative.SodiumRectsOverlap(a, b) != 0;
    }

    /// <summary>Returns true when the circles overlap.</summary>
    public static bool Circles(SodiumVec2 a, float radiusA, SodiumVec2 b, float radiusB)
    {
        return SodiumNative.SodiumCirclesOverlap(a, radiusA, b, radiusB) != 0;
    }

    /// <summary>Returns true when the point is inside the rectangle.</summary>
    public static bool PointInRect(SodiumVec2 point, SodiumRectangle rectangle)
    {
        return SodiumNative.SodiumPointInRectangle(point, rectangle) != 0;
    }

    /// <summary>Returns true when the point is inside the circle.</summary>
    public static bool PointInCircle(SodiumVec2 point, SodiumVec2 center, float radius)
    {
        return SodiumNative.SodiumPointInCircle(point, center, radius) != 0;
    }

    /// <summary>Returns true when the point is inside the triangle.</summary>
    public static bool PointInTriangle(SodiumVec2 point, SodiumVec2 a, SodiumVec2 b, SodiumVec2 c)
    {
        return SodiumNative.SodiumPointInTriangle(point, a, b, c) != 0;
    }

    /// <summary>Returns the rectangle that contains both inputs.</summary>
    public static SodiumRectangle Merge(SodiumRectangle a, SodiumRectangle b)
    {
        return SodiumNative.SodiumGetCollisionRectangle(a, b);
    }

    /// <summary>Cast a 2D ray against a rectangle.</summary>
    public static unsafe bool RayRectangle(SodiumRay ray, SodiumRectangle rectangle, out float distance)
    {
        float value;
        bool hit = SodiumNative.SodiumRayRectangleHit(ray, rectangle, &value) != 0;
        distance = value;
        return hit;
    }

    /// <summary>Cast a 2D ray against a circle.</summary>
    public static unsafe bool RayCircle(SodiumRay ray, SodiumVec2 center, float radius, out float distance)
    {
        float value;
        bool hit = SodiumNative.SodiumRayCircleHit(ray, center, radius, &value) != 0;
        distance = value;
        return hit;
    }

    /// <summary>Cast a 3D ray against a sphere.</summary>
    public static unsafe bool RaySphere(SodiumRay3D ray, SodiumVec3 center, float radius, out float distance)
    {
        float value;
        bool hit = SodiumNative.SodiumRay3DSphereHit(ray, center, radius, &value) != 0;
        distance = value;
        return hit;
    }

    /// <summary>Cast a 3D ray against an axis-aligned box.</summary>
    public static unsafe bool RayBox(SodiumRay3D ray, SodiumBoundingBox box, out float distance)
    {
        float value;
        bool hit = SodiumNative.SodiumRay3DBoxHit(ray, box, &value) != 0;
        distance = value;
        return hit;
    }

    /// <summary>Cast a 3D ray against a triangle.</summary>
    public static unsafe bool RayTriangle(SodiumRay3D ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c,
                                   out float distance)
    {
        float value;
        bool hit = SodiumNative.SodiumRay3DTriangleHit(ray, a, b, c, &value) != 0;
        distance = value;
        return hit;
    }
}
