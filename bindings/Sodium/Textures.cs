using Sodium.Native;

namespace Sodium;

/// <summary>Loads textures and changes sampler state.</summary>
public static class Textures
{
    /// <summary>Loads a texture from an image file.</summary>
    public static SodiumTexture Load(string path)
    {
        return SodiumNative.SodiumLoadTexture(path);
    }

    /// <summary>Uploads an image as a texture.</summary>
    public static SodiumTexture FromImage(SodiumImage image)
    {
        return SodiumNative.SodiumLoadTextureFromImage(image);
    }

    /// <summary>Frees a texture and its GPU resources.</summary>
    public static void Unload(SodiumTexture texture)
    {
        SodiumNative.SodiumUnloadTexture(texture);
    }

    /// <summary>Sets point or linear filtering. Returns false when rejected.</summary>
    public static bool SetFilter(SodiumTexture texture, SodiumTextureFilter filter)
    {
        return SodiumNative.SodiumSetTextureFilter(texture, filter) != 0;
    }

    /// <summary>Sets the wrap mode. Returns false when rejected.</summary>
    public static bool SetWrap(SodiumTexture texture, SodiumTextureWrap wrap)
    {
        return SodiumNative.SodiumSetTextureWrap(texture, wrap) != 0;
    }
}
