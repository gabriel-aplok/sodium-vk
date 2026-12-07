using System.Globalization;
using Sodium.Native;

namespace Sodium;

/// <summary>String helpers that mirror the library text functions.</summary>
public static class Text
{
    /// <summary>Formats a composite string with invariant culture.</summary>
    public static string Format(string format, params object?[] arguments)
    {
        return string.Format(CultureInfo.InvariantCulture, format, arguments);
    }

    /// <summary>Returns the upper-case form.</summary>
    public static string? ToUpper(string text)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumTextToUpper(text));
    }

    /// <summary>Returns the lower-case form.</summary>
    public static string? ToLower(string text)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumTextToLower(text));
    }

    /// <summary>Returns a substring, clamped to the text bounds.</summary>
    public static string? Subtext(string text, int position, int length)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumTextSubtext(text, position, length));
    }

    /// <summary>Replaces all occurrences of one string with another.</summary>
    public static string? Replace(string text, string replace, string by)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumTextReplace(text, replace, by));
    }

    /// <summary>Joins values with a delimiter.</summary>
    public static string Join(IEnumerable<string> values, string delimiter)
    {
        return string.Join(delimiter, values);
    }

    /// <summary>Splits text on a delimiter.</summary>
    public static string[] Split(string text, char delimiter)
    {
        return text.Split(delimiter);
    }

    /// <summary>Parses an integer, returning 0 on failure.</summary>
    public static int ToInteger(string text)
    {
        return SodiumNative.SodiumTextToInteger(text);
    }

    /// <summary>Parses a float, returning 0 on failure.</summary>
    public static float ToFloat(string text)
    {
        return SodiumNative.SodiumTextToFloat(text);
    }

    /// <summary>Returns the text length in codepoints.</summary>
    public static int Length(string text)
    {
        return SodiumNative.SodiumTextLength(text);
    }

    /// <summary>Compares two strings.</summary>
    public static bool IsEqual(string first, string second)
    {
        return SodiumNative.SodiumTextIsEqual(first, second) != 0;
    }
}
