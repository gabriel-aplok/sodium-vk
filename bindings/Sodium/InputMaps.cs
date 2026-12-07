using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
using Sodium.Native;

namespace Sodium;

internal sealed class InputMapHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    public InputMapHandle(nint pointer) : base(true)
    {
        SetHandle(pointer);
    }

    protected override unsafe bool ReleaseHandle()
    {
        SodiumNative.SodiumDestroyInputMap((SodiumInputMap*)handle);
        return true;
    }
}

/// <summary>Binds keys, buttons, and axes to action indices.</summary>
public sealed class InputMap : IDisposable
{
    private readonly InputMapHandle handle;

    /// <summary>Creates a map with a fixed number of actions.</summary>
    public InputMap(int actionCount)
    {
        handle = new InputMapHandle(SodiumNative.SodiumCreateInputMap(actionCount));
    }

    /// <summary>Returns true when the map was created.</summary>
    public bool IsValid => !handle.IsInvalid && !handle.IsClosed;

    private unsafe SodiumInputMap* Pointer
    {
        get
        {
            if (handle.IsClosed)
            {
                throw new ObjectDisposedException(nameof(InputMap));
            }
            return (SodiumInputMap*)handle.DangerousGetHandle();
        }
    }

    /// <summary>Binds a key to an action. Returns false when rejected.</summary>
    public unsafe bool BindKey(int action, SodiumKey key)
    {
        return SodiumNative.SodiumBindActionKey(Pointer, action, key) != 0;
    }

    /// <summary>Binds a gamepad button to an action. Returns false when rejected.</summary>
    public unsafe bool BindButton(int action, SodiumGamepadButton button)
    {
        return SodiumNative.SodiumBindActionButton(Pointer, action, button) != 0;
    }

    /// <summary>Binds a gamepad axis to an action with a deadzone.</summary>
    public unsafe bool BindAxis(int action, SodiumGamepadAxis axis, float deadzone)
    {
        return SodiumNative.SodiumBindActionAxis(Pointer, action, axis, deadzone) != 0;
    }

    /// <summary>Removes every binding.</summary>
    public unsafe void Clear()
    {
        SodiumNative.SodiumClearInputMap(Pointer);
    }

    /// <summary>Samples the bindings for the current frame.</summary>
    public unsafe void Update()
    {
        SodiumNative.SodiumUpdateInputMap(Pointer);
    }

    /// <summary>Returns true while the action is held.</summary>
    public unsafe bool IsActionDown(int action)
    {
        return SodiumNative.SodiumIsActionDown(Pointer, action) != 0;
    }

    /// <summary>Returns true on the frame the action goes down.</summary>
    public unsafe bool IsActionPressed(int action)
    {
        return SodiumNative.SodiumIsActionPressed(Pointer, action) != 0;
    }

    /// <summary>Returns the analog value of an action.</summary>
    public unsafe float ActionValue(int action)
    {
        return SodiumNative.SodiumGetActionValue(Pointer, action);
    }

    /// <summary>Frees the map.</summary>
    public void Dispose()
    {
        handle.Dispose();
    }
}
