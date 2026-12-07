namespace Sodium.Native;

public unsafe partial struct SodiumVec2
{
    public SodiumVec2(float x, float y)
    {
        this.x = x;
        this.y = y;
    }

    public static SodiumVec2 Zero => new(0.0f, 0.0f);
    public float Length => SodiumNative.SodiumVec2Length(this);

    public static SodiumVec2 operator +(SodiumVec2 left, SodiumVec2 right) => SodiumNative.SodiumVec2Add(left, right);
    public static SodiumVec2 operator -(SodiumVec2 left, SodiumVec2 right) => SodiumNative.SodiumVec2Subtract(left, right);
    public static SodiumVec2 operator *(SodiumVec2 left, float right) => SodiumNative.SodiumVec2Scale(left, right);
    public static SodiumVec2 operator /(SodiumVec2 left, float right) => SodiumNative.SodiumVec2Scale(left, 1.0f / right);
    public static SodiumVec2 operator -(SodiumVec2 value) => SodiumNative.SodiumVec2Negate(value);
}

public unsafe partial struct SodiumVec3
{
    public SodiumVec3(float x, float y, float z)
    {
        this.x = x;
        this.y = y;
        this.z = z;
    }

    public static SodiumVec3 Zero => new(0.0f, 0.0f, 0.0f);
    public static SodiumVec3 One => new(1.0f, 1.0f, 1.0f);
    public static SodiumVec3 UnitX => new(1.0f, 0.0f, 0.0f);
    public static SodiumVec3 UnitY => new(0.0f, 1.0f, 0.0f);
    public static SodiumVec3 UnitZ => new(0.0f, 0.0f, 1.0f);
    public float Length => SodiumNative.SodiumVec3Length(this);

    public static float Dot(SodiumVec3 left, SodiumVec3 right) => SodiumNative.SodiumVec3Dot(left, right);
    public static SodiumVec3 Cross(SodiumVec3 left, SodiumVec3 right) => SodiumNative.SodiumVec3Cross(left, right);
    public static SodiumVec3 Normalize(SodiumVec3 value) => SodiumNative.SodiumVec3Normalize(value);

    public static SodiumVec3 operator +(SodiumVec3 left, SodiumVec3 right) => SodiumNative.SodiumVec3Add(left, right);
    public static SodiumVec3 operator -(SodiumVec3 left, SodiumVec3 right) => SodiumNative.SodiumVec3Subtract(left, right);
    public static SodiumVec3 operator *(SodiumVec3 left, float right) => SodiumNative.SodiumVec3Scale(left, right);
    public static SodiumVec3 operator *(float left, SodiumVec3 right) => SodiumNative.SodiumVec3Scale(right, left);
    public static SodiumVec3 operator /(SodiumVec3 left, float right) => SodiumNative.SodiumVec3Scale(left, 1.0f / right);
    public static SodiumVec3 operator -(SodiumVec3 value) => SodiumNative.SodiumVec3Negate(value);
}

public unsafe partial struct SodiumVec4
{
    public SodiumVec4(float x, float y, float z, float w)
    {
        this.x = x;
        this.y = y;
        this.z = z;
        this.w = w;
    }

    public static SodiumVec4 operator +(SodiumVec4 left, SodiumVec4 right) => SodiumNative.SodiumVec4Add(left, right);
    public static SodiumVec4 operator -(SodiumVec4 left, SodiumVec4 right) => SodiumNative.SodiumVec4Subtract(left, right);
    public static SodiumVec4 operator *(SodiumVec4 left, float right) => SodiumNative.SodiumVec4Scale(left, right);
}

public unsafe partial struct SodiumQuaternion
{
    public SodiumQuaternion(float x, float y, float z, float w)
    {
        this.x = x;
        this.y = y;
        this.z = z;
        this.w = w;
    }

    public static SodiumQuaternion Identity => SodiumNative.SodiumQuaternionIdentity();

    public static SodiumQuaternion operator *(SodiumQuaternion left, SodiumQuaternion right) =>
        SodiumNative.SodiumQuaternionMultiply(left, right);
}

public unsafe partial struct SodiumMatrix
{
    public static SodiumMatrix Identity => SodiumNative.SodiumMatrixIdentity();

    public static SodiumMatrix operator *(SodiumMatrix left, SodiumMatrix right) =>
        SodiumNative.SodiumMatrixMultiply(left, right);
}

public unsafe partial struct SodiumColor
{
    public SodiumColor(byte red, byte green, byte blue, byte alpha = 255)
    {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }

    public static SodiumColor White => new(255, 255, 255, 255);
    public static SodiumColor Black => new(0, 0, 0, 255);
    public static SodiumColor Transparent => new(0, 0, 0, 0);

    public SodiumColor WithAlpha(byte alpha) => new(r, g, b, alpha);
}

public unsafe partial struct SodiumRectangle
{
    public SodiumRectangle(float x, float y, float width, float height)
    {
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
    }
}
