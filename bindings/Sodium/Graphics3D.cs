using Sodium.Native;

namespace Sodium;

/// <summary>Draws 3D models and primitives with a camera.</summary>
public static class Graphics3D
{
    /// <summary>Starts 3D mode with the given camera.</summary>
    public static void Begin(SodiumCamera3D camera)
    {
        SodiumNative.SodiumBeginMode3D(camera);
    }

    /// <summary>Ends 3D mode and returns to 2D drawing.</summary>
    public static void End()
    {
        SodiumNative.SodiumEndMode3D();
    }

    /// <summary>Draws a model at a position with a uniform scale and tint.</summary>
    public static void Model(SodiumModel model, SodiumVec3 position, float scale, SodiumColor tint)
    {
        SodiumNative.SodiumDrawModel(model, position, scale, tint);
    }

    /// <summary>Draws a model with a rotation around one axis.</summary>
    public static void ModelEx(SodiumModel model, SodiumVec3 position, SodiumVec3 axis, float angle,
                               float scale, SodiumColor tint)
    {
        SodiumNative.SodiumDrawModelEx(model, position, axis, angle, scale, tint);
    }

    /// <summary>Draws one model many times in a single instanced call.</summary>
    public static unsafe void ModelInstanced(SodiumModel model, ReadOnlySpan<SodiumInstance3D> instances)
    {
        fixed (SodiumInstance3D* pointer = instances)
        {
            SodiumNative.SodiumDrawModelInstanced(model, pointer, instances.Length);
        }
    }

    /// <summary>Draws a camera-facing textured quad.</summary>
    public static void Billboard(SodiumCamera3D camera, SodiumTexture texture, SodiumVec3 position,
                                 float size, SodiumColor tint)
    {
        SodiumNative.SodiumDrawBillboard(camera, texture, position, size, tint);
    }

    /// <summary>Draws an immediate-mode cube.</summary>
    public static void Cube(SodiumVec3 center, float width, float height, float length, SodiumColor color)
    {
        SodiumNative.SodiumDrawCube(center, width, height, length, color);
    }

    /// <summary>Draws an immediate-mode sphere.</summary>
    public static void Sphere(SodiumVec3 center, float radius, SodiumColor color)
    {
        SodiumNative.SodiumDrawSphere(center, radius, color);
    }

    /// <summary>Enables or disables depth testing for later 3D draws.</summary>
    public static void SetDepthTest(bool enabled)
    {
        SodiumNative.SodiumSetDepthTest3D(enabled ? 1 : 0);
    }

    /// <summary>Enables or disables depth writes for later 3D draws.</summary>
    public static void SetDepthWrite(bool enabled)
    {
        SodiumNative.SodiumSetDepthWrite3D(enabled ? 1 : 0);
    }

    /// <summary>Sets the face culling mode for later 3D draws.</summary>
    public static void SetCullMode(SodiumCullMode3D mode)
    {
        SodiumNative.SodiumSetCullMode3D(mode);
    }

    /// <summary>Sets the blend mode for later 3D draws.</summary>
    public static void SetBlendMode(SodiumBlendMode mode)
    {
        SodiumNative.SodiumSetBlendMode3D(mode);
    }

    /// <summary>Sets the ambient light level for the built-in 3D shader.</summary>
    public static bool SetAmbient(float ambient)
    {
        return SodiumNative.SodiumSetLightAmbient3D(ambient) != 0;
    }

    /// <summary>Sets the direction toward the directional light.</summary>
    public static bool SetLightDirection(SodiumVec3 direction)
    {
        return SodiumNative.SodiumSetLightDirection3D(direction) != 0;
    }
}
