using Sodium.Native;

namespace Sodium;

/// <summary>Starts the audio device and controls global mix settings.</summary>
public static class Audio
{
    /// <summary>Starts the audio device. Returns false on failure.</summary>
    public static bool Init()
    {
        return AudioLifetime.Init();
    }

    /// <summary>Stops the audio device and releases voices.</summary>
    public static void Shutdown()
    {
        AudioLifetime.Shutdown();
    }

    /// <summary>Returns the last audio error text, or null.</summary>
    public static string? LastError => NativeText.FromUtf8(SodiumAudioNative.SodiumAudioGetLastError());

    /// <summary>Sets the master output volume.</summary>
    public static void SetMasterVolume(float volume)
    {
        SodiumAudioNative.SodiumSetMasterVolume(volume);
    }

    /// <summary>Sets one bus volume.</summary>
    public static void SetBusVolume(SodiumAudioBus bus, float volume)
    {
        SodiumAudioNative.SodiumSetBusVolume(bus, volume);
    }

    /// <summary>Sets the 2D listener position.</summary>
    public static void SetListener(float x, float y)
    {
        SodiumAudioNative.SodiumSetAudioListener(x, y);
    }

    /// <summary>Sets reverb wetness, room size, and damping.</summary>
    public static void SetReverb(float wet, float room, float damping)
    {
        SodiumAudioNative.SodiumSetReverb(wet, room, damping);
    }

    /// <summary>Sets the mix format. Call before Init.</summary>
    public static bool SetFormat(SodiumAudioFormat format, int sampleRate, int channels)
    {
        return SodiumAudioNative.SodiumSetAudioFormat(format, sampleRate, channels) != 0;
    }
}
