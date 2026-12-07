using Sodium.Native;

namespace Sodium;

/// <summary>Compiles 3D shaders and updates their values and textures.</summary>
public static class Shaders
{
    /// <summary>Compiles a fragment and vertex shader pair.</summary>
    public static SodiumShader Load3D(string fragmentCode, string vertexCode)
    {
        return SodiumNative.SodiumLoadShader3D(fragmentCode, vertexCode);
    }

    /// <summary>Frees a shader.</summary>
    public static void Unload(SodiumShader shader)
    {
        SodiumNative.SodiumUnloadShader(shader);
    }

    /// <summary>Writes one vec4 shader value slot.</summary>
    public static void SetValue(SodiumShader shader, int slot, float x, float y, float z, float w)
    {
        SodiumNative.SodiumSetShaderValue(shader, slot, x, y, z, w);
    }

    /// <summary>Binds a texture slot. Returns false when rejected.</summary>
    public static bool SetTexture(SodiumShader shader, int slot, SodiumTexture texture)
    {
        return SodiumNative.SodiumSetShaderTexture(shader, slot, texture) != 0;
    }
}
