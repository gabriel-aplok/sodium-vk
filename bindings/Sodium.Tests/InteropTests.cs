using Sodium.Native;
using Xunit;

namespace Sodium.Tests;

public sealed class InteropTests
{
    [Fact]
    public void RectanglesOverlap()
    {
        Assert.True(Collision.Rects(new SodiumRectangle(0, 0, 10, 10),
                                    new SodiumRectangle(5, 5, 10, 10)));
        Assert.False(Collision.Rects(new SodiumRectangle(0, 0, 10, 10),
                                     new SodiumRectangle(50, 50, 10, 10)));
    }

    [Fact]
    public void PointInRectangleMatchesNative()
    {
        SodiumRectangle rect = new(0, 0, 20, 20);
        Assert.True(Collision.PointInRect(new SodiumVec2(10, 10), rect));
        Assert.False(Collision.PointInRect(new SodiumVec2(25, 10), rect));
    }

    [Fact]
    public void RayHitsRectangle()
    {
        SodiumRay ray = new() { origin = new SodiumVec2(-10, 5), direction = new SodiumVec2(1, 0) };
        Assert.True(Collision.RayRectangle(ray, new SodiumRectangle(0, 0, 10, 10),
                                           out float distance));
        Assert.InRange(distance, 9.9f, 10.1f);
    }

    [Fact]
    public void Ray3DHitsSphere()
    {
        SodiumRay3D ray = new()
        {
            origin = new SodiumVec3(0, 0, -10),
            direction = new SodiumVec3(0, 0, 1)
        };
        Assert.True(Collision.RaySphere(ray, SodiumVec3.Zero, 2.0f, out float distance));
        Assert.InRange(distance, 7.9f, 8.1f);
    }

    [Fact]
    public void GestureFlagsRoundTripWithoutAWindow()
    {
        Assert.False(Touch.IsDetected(SodiumGesture.SODIUM_GESTURE_TAP));
        Assert.Equal(0, Touch.Count);
    }
}
