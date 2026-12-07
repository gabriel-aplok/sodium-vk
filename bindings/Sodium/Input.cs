using Sodium.Native;

namespace Sodium;

/// <summary>Reads keyboard and mouse state for the current frame.</summary>
public static class Input
{
    /// <summary>Returns true while the key is held.</summary>
    public static bool IsKeyDown(SodiumKey key)
    {
        return SodiumNative.SodiumIsKeyDown(key) != 0;
    }

    /// <summary>Returns true on the frame the key goes down.</summary>
    public static bool IsKeyPressed(SodiumKey key)
    {
        return SodiumNative.SodiumIsKeyPressed(key) != 0;
    }

    /// <summary>Returns true while the mouse button is held.</summary>
    public static bool IsMouseButtonDown(SodiumMouseButton button)
    {
        return SodiumNative.SodiumIsMouseButtonDown(button) != 0;
    }

    /// <summary>Returns true on the frame the mouse button goes down.</summary>
    public static bool IsMouseButtonPressed(SodiumMouseButton button)
    {
        return SodiumNative.SodiumIsMouseButtonPressed(button) != 0;
    }

    /// <summary>Returns the mouse movement in pixels for this frame.</summary>
    public static SodiumVec2 MouseDelta => SodiumNative.SodiumGetMouseDelta();

    /// <summary>Returns the mouse position in window pixels.</summary>
    public static SodiumVec2 MousePosition => SodiumNative.SodiumGetMousePosition();

    /// <summary>Returns the wheel delta for this frame.</summary>
    public static float MouseWheel => SodiumNative.SodiumGetMouseWheel();
}
