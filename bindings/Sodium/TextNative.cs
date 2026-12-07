using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Sodium.Native;

namespace Sodium;

/// <summary>UTF-8 pointer entry points used by the span text overloads.</summary>
internal static unsafe partial class TextNative
{
    [LibraryImport("sodium", EntryPoint = "SodiumDrawText")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial void DrawText(byte* text, float x, float y, float size, SodiumColor tint);

    [LibraryImport("sodium", EntryPoint = "SodiumDrawTextStyle")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial void DrawTextStyle(byte* text, float x, float y, SodiumTextStyle style,
                                             SodiumColor tint);

    [LibraryImport("sodium", EntryPoint = "SodiumMeasureText")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial SodiumVec2 MeasureText(byte* text, float size);

    [LibraryImport("sodium", EntryPoint = "SodiumMeasureTextStyle")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial SodiumVec2 MeasureTextStyle(byte* text, SodiumTextStyle style);

    [LibraryImport("sodium", EntryPoint = "SodiumDrawTextFont")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial void DrawTextFont(SodiumFont font, byte* text, float x, float y,
                                            SodiumColor tint);

    [LibraryImport("sodium", EntryPoint = "SodiumDrawTextFontStyle")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial void DrawTextFontStyle(SodiumFont font, byte* text, float x, float y,
                                                 SodiumTextStyle style, SodiumColor tint);

    [LibraryImport("sodium", EntryPoint = "SodiumMeasureTextFont")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial SodiumVec2 MeasureTextFont(SodiumFont font, byte* text);

    [LibraryImport("sodium", EntryPoint = "SodiumMeasureTextFontStyle")]
    [UnmanagedCallConv(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static partial SodiumVec2 MeasureTextFontStyle(SodiumFont font, byte* text,
                                                          SodiumTextStyle style);
}
