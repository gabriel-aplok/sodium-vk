using System.Runtime.InteropServices;

namespace Sodium;

internal static class NativeText
{
    public static string? FromUtf8(nint pointer)
    {
        return pointer == 0 ? null : Marshal.PtrToStringUTF8(pointer);
    }

    public static string? TakeUtf8(nint pointer)
    {
        if (pointer == 0)
        {
            return null;
        }
        string? value = Marshal.PtrToStringUTF8(pointer);
        Sodium.Native.SodiumNative.SodiumFree(pointer);
        return value;
    }
}
