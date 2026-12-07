using Sodium.Native;

namespace Sodium;

/// <summary>Loads fonts and draws or measures text with them.</summary>
public static class Fonts
{
    /// <summary>Loads a font at a pixel size.</summary>
    public static SodiumFont Load(string fileName, int pixelSize)
    {
        return SodiumNative.SodiumLoadFont(fileName, pixelSize);
    }

    /// <summary>Loads a font from an in-memory font file.</summary>
    public static unsafe SodiumFont FromMemory(ReadOnlySpan<byte> data, int pixelSize)
    {
        fixed (byte* pointer = data)
        {
            return SodiumNative.SodiumLoadFontFromMemory(pointer, data.Length, pixelSize);
        }
    }

    /// <summary>Loads a font with an explicit codepoint set.</summary>
    public static unsafe SodiumFont LoadCodepoints(string fileName, int pixelSize,
                                                   ReadOnlySpan<int> codepoints)
    {
        fixed (int* pointer = codepoints)
        {
            return SodiumNative.SodiumLoadFontCodepoints(fileName, pixelSize, pointer,
                                                         codepoints.Length);
        }
    }

    /// <summary>Frees a font.</summary>
    public static void Unload(SodiumFont font)
    {
        SodiumNative.SodiumUnloadFont(font);
    }

    /// <summary>Reloads a font from a file. Returns false on failure.</summary>
    public static bool Reload(SodiumFont font, string fileName, int pixelSize)
    {
        return SodiumNative.SodiumReloadFont(font, fileName, pixelSize) != 0;
    }

    /// <summary>Returns the font glyph atlas texture.</summary>
    public static SodiumTexture Texture(SodiumFont font)
    {
        return SodiumNative.SodiumFontTexture(font);
    }

    /// <summary>Draws text with a font.</summary>
    public static void DrawText(SodiumFont font, string text, float x, float y, SodiumColor tint)
    {
        SodiumNative.SodiumDrawTextFont(font, text, x, y, tint);
    }

    /// <summary>Draws UTF-8 text with a font without allocating a native copy.</summary>
    public static unsafe void DrawText(SodiumFont font, ReadOnlySpan<byte> utf8, float x, float y,
                                       SodiumColor tint)
    {
        fixed (byte* pointer = utf8)
        {
            TextNative.DrawTextFont(font, pointer, x, y, tint);
        }
    }

    /// <summary>Draws text with a font and style.</summary>
    public static void DrawTextStyled(SodiumFont font, string text, float x, float y,
                                     SodiumTextStyle style, SodiumColor tint)
    {
        SodiumNative.SodiumDrawTextFontStyle(font, text, x, y, style, tint);
    }

    /// <summary>Draws styled UTF-8 text with a font without allocating a native copy.</summary>
    public static unsafe void DrawTextStyled(SodiumFont font, ReadOnlySpan<byte> utf8, float x,
                                             float y, SodiumTextStyle style, SodiumColor tint)
    {
        fixed (byte* pointer = utf8)
        {
            TextNative.DrawTextFontStyle(font, pointer, x, y, style, tint);
        }
    }

    /// <summary>Measures text with a font.</summary>
    public static SodiumVec2 MeasureText(SodiumFont font, string text)
    {
        return SodiumNative.SodiumMeasureTextFont(font, text);
    }

    /// <summary>Measures UTF-8 text with a font without allocating a native copy.</summary>
    public static unsafe SodiumVec2 MeasureText(SodiumFont font, ReadOnlySpan<byte> utf8)
    {
        fixed (byte* pointer = utf8)
        {
            return TextNative.MeasureTextFont(font, pointer);
        }
    }

    /// <summary>Measures text with a font and style.</summary>
    public static SodiumVec2 MeasureTextStyled(SodiumFont font, string text, SodiumTextStyle style)
    {
        return SodiumNative.SodiumMeasureTextFontStyle(font, text, style);
    }

    /// <summary>Measures styled UTF-8 text with a font without allocating a native copy.</summary>
    public static unsafe SodiumVec2 MeasureTextStyled(SodiumFont font, ReadOnlySpan<byte> utf8,
                                                      SodiumTextStyle style)
    {
        fixed (byte* pointer = utf8)
        {
            return TextNative.MeasureTextFontStyle(font, pointer, style);
        }
    }

    /// <summary>Wraps text into a UTF-8 buffer and returns the byte count.</summary>
    public static unsafe int WrapText(SodiumFont font, string text, float maxWidth,
                                      Span<byte> buffer)
    {
        fixed (byte* pointer = buffer)
        {
            return SodiumNative.SodiumWrapTextFont(font, text, maxWidth, pointer, buffer.Length);
        }
    }
}
