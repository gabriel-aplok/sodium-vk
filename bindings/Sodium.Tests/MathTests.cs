using Sodium.Native;
using Xunit;

namespace Sodium.Tests;

public sealed class MathTests
{
    [Fact]
    public void Vec3Adds()
    {
        SodiumVec3 sum = new SodiumVec3(1.0f, 2.0f, 3.0f) + new SodiumVec3(4.0f, 5.0f, 6.0f);

        Assert.Equal(5.0f, sum.x);
        Assert.Equal(7.0f, sum.y);
        Assert.Equal(9.0f, sum.z);
    }

    [Fact]
    public void Vec3CrossMatchesRightHandRule()
    {
        SodiumVec3 cross = SodiumVec3.Cross(SodiumVec3.UnitX, SodiumVec3.UnitY);

        Assert.Equal(0.0f, cross.x);
        Assert.Equal(0.0f, cross.y);
        Assert.Equal(1.0f, cross.z);
    }

    [Fact]
    public void Vec3NormalizeHasUnitLength()
    {
        SodiumVec3 normalized = SodiumVec3.Normalize(new SodiumVec3(3.0f, 4.0f, 0.0f));

        Assert.Equal(1.0f, normalized.Length, 4);
    }

    [Fact]
    public void ColorLerpAtZeroReturnsStart()
    {
        SodiumColor color = new(10, 20, 30, 200);
        SodiumColor result = SodiumNative.SodiumColorLerp(color, new SodiumColor(200, 210, 220, 255), 0.0f);

        Assert.Equal(color.r, result.r);
        Assert.Equal(color.g, result.g);
        Assert.Equal(color.b, result.b);
        Assert.Equal(color.a, result.a);
    }
}
