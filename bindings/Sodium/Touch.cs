using Sodium.Native;

namespace Sodium;

/// <summary>Touch points and gestures.</summary>
public static class Touch
{
    /// <summary>Returns the number of active touch points.</summary>
    public static int Count => SodiumNative.SodiumGetTouchCount();

    /// <summary>Returns the position of a touch point in window pixels.</summary>
    public static SodiumVec2 Position(int index)
    {
        return SodiumNative.SodiumGetTouchPosition(index);
    }

    /// <summary>Enables the gesture detectors with a flag combination.</summary>
    public static void SetGesturesEnabled(SodiumGesture flags)
    {
        SodiumNative.SodiumSetGesturesEnabled((uint)flags);
    }

    /// <summary>Returns the enabled gesture flags.</summary>
    public static SodiumGesture GesturesEnabled =>
        (SodiumGesture)SodiumNative.SodiumGetGesturesEnabled();

    /// <summary>Returns the gesture detected this frame.</summary>
    public static SodiumGesture Detected => (SodiumGesture)SodiumNative.SodiumGetGestureDetected();

    /// <summary>Returns true when the given gesture was detected this frame.</summary>
    public static bool IsDetected(SodiumGesture gesture)
    {
        return SodiumNative.SodiumIsGestureDetected((uint)gesture) != 0;
    }

    /// <summary>Returns how long the current hold lasted in seconds.</summary>
    public static float HoldDuration => SodiumNative.SodiumGetGestureHoldDuration();

    /// <summary>Returns the drag movement for this frame.</summary>
    public static SodiumVec2 DragVector => SodiumNative.SodiumGetGestureDragVector();

    /// <summary>Returns the drag angle in degrees.</summary>
    public static float DragAngle => SodiumNative.SodiumGetGestureDragAngle();

    /// <summary>Returns the pinch amount for this frame.</summary>
    public static SodiumVec2 PinchVector => SodiumNative.SodiumGetGesturePinchVector();

    /// <summary>Returns the pinch angle in degrees.</summary>
    public static float PinchAngle => SodiumNative.SodiumGetGesturePinchAngle();
}

/// <summary>Keyboard queue helpers beyond the key state queries.</summary>
public static class Keyboard
{
    /// <summary>Returns the next key pressed this frame, or Unknown when empty.</summary>
    public static SodiumKey NextPressed => SodiumNative.SodiumGetKeyPressed();

    /// <summary>Returns the next UTF-32 codepoint typed this frame, or 0 when empty.</summary>
    public static int NextChar => SodiumNative.SodiumGetCharPressed();

    /// <summary>Returns true on the frame the key goes up.</summary>
    public static bool IsKeyReleased(SodiumKey key)
    {
        return SodiumNative.SodiumIsKeyReleased(key) != 0;
    }
}
