using Sodium.Native;

namespace Sodium;

/// <summary>Creates and frees CPU images.</summary>
public static class Images
{
    /// <summary>Creates a solid-color image.</summary>
    public static SodiumImage Color(int width, int height, SodiumColor color)
    {
        return SodiumNative.SodiumGenImageColor(width, height, color);
    }

    /// <summary>Frees the pixel buffer and clears the image.</summary>
    public static unsafe void Unload(ref SodiumImage image)
    {
        fixed (SodiumImage* pointer = &image)
        {
            SodiumNative.SodiumUnloadImage(pointer);
        }
    }
}
