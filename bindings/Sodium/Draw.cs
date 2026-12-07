using Sodium.Native;

namespace Sodium;

/// <summary>Starts and ends frames and draws 2D shapes, text, and textures.</summary>
public static class Draw
{
    /// <summary>Starts a frame. Call before any 2D or 3D drawing.</summary>
    public static void Begin()
    {
        DeferredReleases.Drain();
        SodiumNative.SodiumBeginDrawing();
    }

    /// <summary>Ends the frame and presents it.</summary>
    public static void End()
    {
        SodiumNative.SodiumEndDrawing();
    }

    /// <summary>Clears the current render pass with one color.</summary>
    public static void Clear(SodiumColor color)
    {
        SodiumNative.SodiumClearBackground(color);
    }

    /// <summary>Draws a filled rectangle.</summary>
    public static void Rectangle(float x, float y, float width, float height, SodiumColor color)
    {
        SodiumNative.SodiumDrawRectangle(x, y, width, height, color);
    }

    /// <summary>Draws the outline of a rectangle.</summary>
    public static void RectangleLines(float x, float y, float width, float height, float thickness,
                                      SodiumColor color)
    {
        SodiumNative.SodiumDrawRectangleLines(x, y, width, height, thickness, color);
    }

    /// <summary>Draws a filled circle.</summary>
    public static void Circle(float centerX, float centerY, float radius, SodiumColor color)
    {
        SodiumNative.SodiumDrawCircle(centerX, centerY, radius, color);
    }

    /// <summary>Draws a line segment.</summary>
    public static void Line(float x1, float y1, float x2, float y2, float thickness, SodiumColor color)
    {
        SodiumNative.SodiumDrawLine(x1, y1, x2, y2, thickness, color);
    }

    /// <summary>Draws text with the default font.</summary>
    public static void Text(string text, float x, float y, float size, SodiumColor color)
    {
        SodiumNative.SodiumDrawText(text, x, y, size, color);
    }

    /// <summary>Draws UTF-8 text without allocating a native copy.</summary>
    public static unsafe void Text(ReadOnlySpan<byte> utf8, float x, float y, float size,
                                   SodiumColor color)
    {
        fixed (byte* pointer = utf8)
        {
            TextNative.DrawText(pointer, x, y, size, color);
        }
    }

    /// <summary>Draws styled UTF-8 text without allocating a native copy.</summary>
    public static unsafe void Text(ReadOnlySpan<byte> utf8, float x, float y, SodiumTextStyle style,
                                   SodiumColor color)
    {
        fixed (byte* pointer = utf8)
        {
            TextNative.DrawTextStyle(pointer, x, y, style, color);
        }
    }

    /// <summary>Measures text with the default font.</summary>
    public static SodiumVec2 MeasureText(string text, float size)
    {
        return SodiumNative.SodiumMeasureText(text, size);
    }

    /// <summary>Measures UTF-8 text without allocating a native copy.</summary>
    public static unsafe SodiumVec2 MeasureText(ReadOnlySpan<byte> utf8, float size)
    {
        fixed (byte* pointer = utf8)
        {
            return TextNative.MeasureText(pointer, size);
        }
    }

    /// <summary>Measures styled UTF-8 text without allocating a native copy.</summary>
    public static unsafe SodiumVec2 MeasureText(ReadOnlySpan<byte> utf8, SodiumTextStyle style)
    {
        fixed (byte* pointer = utf8)
        {
            return TextNative.MeasureTextStyle(pointer, style);
        }
    }

    /// <summary>Draws a texture with a tint.</summary>
    public static void Texture(SodiumTexture texture, float x, float y, SodiumColor tint)
    {
        SodiumNative.SodiumDrawTexture(texture, x, y, tint);
    }

    /// <summary>Saves the current frame to a PNG file. Returns false on failure.</summary>
    public static bool Screenshot(string fileName)
    {
        return SodiumNative.SodiumTakeScreenshot(fileName) != 0;
    }
}
