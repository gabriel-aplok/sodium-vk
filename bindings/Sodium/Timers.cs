using Sodium.Native;

namespace Sodium;

/// <summary>Counts down a duration and can repeat.</summary>
public unsafe struct Timer
{
    private SodiumTimer value;

    /// <summary>Creates and starts a timer.</summary>
    public Timer(double duration, bool repeating)
    {
        value = default;
        Start(duration, repeating);
    }

    /// <summary>Starts or restarts the timer.</summary>
    public void Start(double duration, bool repeating)
    {
        SodiumTimer local = value;
        SodiumNative.SodiumStartTimer(&local, duration, repeating ? 1 : 0);
        value = local;
    }

    /// <summary>Stops the timer.</summary>
    public void Stop()
    {
        SodiumTimer local = value;
        SodiumNative.SodiumStopTimer(&local);
        value = local;
    }

    /// <summary>Advances the timer by a delta in seconds.</summary>
    public void Update(double deltaTime)
    {
        SodiumTimer local = value;
        SodiumNative.SodiumUpdateTimer(&local, deltaTime);
        value = local;
    }

    /// <summary>Returns true while the timer runs.</summary>
    public bool IsRunning
    {
        get
        {
            SodiumTimer local = value;
            return SodiumNative.SodiumIsTimerRunning(&local) != 0;
        }
    }

    /// <summary>Returns true when the timer finished.</summary>
    public bool IsDone
    {
        get
        {
            SodiumTimer local = value;
            return SodiumNative.SodiumIsTimerDone(&local) != 0;
        }
    }

    /// <summary>Returns progress from 0 to 1.</summary>
    public double Progress
    {
        get
        {
            SodiumTimer local = value;
            return SodiumNative.SodiumGetTimerProgress(&local);
        }
    }

    /// <summary>Returns the remaining time in seconds.</summary>
    public double Remaining
    {
        get
        {
            SodiumTimer local = value;
            return SodiumNative.SodiumGetTimerRemaining(&local);
        }
    }
}

/// <summary>Interpolates one float from a start value to an end value.</summary>
public unsafe struct Tween
{
    private SodiumTween value;

    /// <summary>Creates and starts a tween.</summary>
    public Tween(float from, float to, float duration, SodiumEase ease)
    {
        value = default;
        Start(from, to, duration, ease);
    }

    /// <summary>Starts or restarts the tween.</summary>
    public void Start(float from, float to, float duration, SodiumEase ease)
    {
        SodiumTween local = value;
        SodiumNative.SodiumStartTween(&local, from, to, duration, ease);
        value = local;
    }

    /// <summary>Advances the tween and returns the current value.</summary>
    public float Update(float deltaTime)
    {
        SodiumTween local = value;
        float result = SodiumNative.SodiumUpdateTween(&local, deltaTime);
        value = local;
        return result;
    }

    /// <summary>Returns the current interpolated value.</summary>
    public float Value
    {
        get
        {
            SodiumTween local = value;
            return SodiumNative.SodiumGetTweenValue(&local);
        }
    }

    /// <summary>Returns true when the tween finished.</summary>
    public bool IsDone
    {
        get
        {
            SodiumTween local = value;
            return SodiumNative.SodiumIsTweenDone(&local) != 0;
        }
    }
}
