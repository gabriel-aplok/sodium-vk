using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
using Sodium.Native;

namespace Sodium;

internal sealed class SettingsHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    public SettingsHandle(nint pointer) : base(true)
    {
        SetHandle(pointer);
    }

    protected override unsafe bool ReleaseHandle()
    {
        SodiumNative.SodiumDestroySettings((SodiumSettings*)handle);
        return true;
    }
}

/// <summary>Holds typed key and value settings that can be saved to a file.</summary>
public sealed class Settings : IDisposable
{
    private readonly SettingsHandle handle;

    /// <summary>Creates an empty settings store.</summary>
    public Settings()
    {
        handle = new SettingsHandle(SodiumNative.SodiumCreateSettings());
    }

    /// <summary>Returns true when the store was created.</summary>
    public bool IsValid => !handle.IsInvalid && !handle.IsClosed;

    private unsafe SodiumSettings* Pointer
    {
        get
        {
            if (handle.IsClosed)
            {
                throw new ObjectDisposedException(nameof(Settings));
            }
            return (SodiumSettings*)handle.DangerousGetHandle();
        }
    }

    /// <summary>Loads settings from a file. Returns false on failure.</summary>
    public unsafe bool Load(string fileName)
    {
        return SodiumNative.SodiumLoadSettings(Pointer, fileName) != 0;
    }

    /// <summary>Saves settings to a file. Returns false on failure.</summary>
    public unsafe bool Save(string fileName)
    {
        return SodiumNative.SodiumSaveSettings(Pointer, fileName) != 0;
    }

    /// <summary>Returns an integer value or the fallback.</summary>
    public unsafe int GetInt(string key, int fallback)
    {
        return SodiumNative.SodiumGetSettingInt(Pointer, key, fallback);
    }

    /// <summary>Returns a float value or the fallback.</summary>
    public unsafe float GetFloat(string key, float fallback)
    {
        return SodiumNative.SodiumGetSettingFloat(Pointer, key, fallback);
    }

    /// <summary>Returns a string value or the fallback.</summary>
    public unsafe string? GetString(string key, string fallback)
    {
        return NativeText.FromUtf8(SodiumNative.SodiumGetSettingString(Pointer, key, fallback));
    }

    /// <summary>Sets an integer value.</summary>
    public unsafe void SetInt(string key, int value)
    {
        SodiumNative.SodiumSetSettingInt(Pointer, key, value);
    }

    /// <summary>Sets a float value.</summary>
    public unsafe void SetFloat(string key, float value)
    {
        SodiumNative.SodiumSetSettingFloat(Pointer, key, value);
    }

    /// <summary>Sets a string value.</summary>
    public unsafe void SetString(string key, string value)
    {
        SodiumNative.SodiumSetSettingString(Pointer, key, value);
    }

    /// <summary>Frees the settings store.</summary>
    public void Dispose()
    {
        handle.Dispose();
    }
}
