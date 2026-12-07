using Sodium.Native;

namespace Sodium;

/// <summary>Holds decoded audio samples that can be turned into sounds.</summary>
public sealed class Wave : NativeResource
{
    private readonly SodiumWave handle;

    internal Wave(SodiumWave handle)
    {
        this.handle = handle;
    }

    internal SodiumWave Handle
    {
        get
        {
            ThrowIfDisposed();
            return handle;
        }
    }

    /// <summary>Returns true when the wave holds samples.</summary>
    public bool IsValid => !IsDisposed && handle.data != 0;

    /// <summary>Loads a wave from an audio file.</summary>
    public static Wave Load(string fileName)
    {
        return new Wave(SodiumAudioNative.SodiumLoadWave(fileName));
    }

    /// <summary>Decodes a wave from memory.</summary>
    public static unsafe Wave FromMemory(ReadOnlySpan<byte> data)
    {
        fixed (byte* pointer = data)
        {
            return new Wave(SodiumAudioNative.SodiumLoadWaveFromMemory(pointer, data.Length));
        }
    }

    /// <summary>Returns true when the wave is ready to play.</summary>
    public bool IsReady => !IsDisposed && SodiumAudioNative.SodiumIsWaveReady(handle) != 0;

    /// <summary>Queues the decoded samples for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override void ReleaseNative()
    {
        if (handle.data != 0)
        {
            AudioLifetime.UnloadWave(handle);
        }
    }
}

/// <summary>Plays a fully loaded sound with one or more voices.</summary>
public sealed class Sound : NativeResource
{
    private readonly SodiumSound handle;

    internal Sound(SodiumSound handle)
    {
        this.handle = handle;
    }

    private SodiumSound Handle
    {
        get
        {
            ThrowIfDisposed();
            return handle;
        }
    }

    /// <summary>Returns true when the sound exists.</summary>
    public bool IsValid => !IsDisposed && handle.id != 0;

    /// <summary>Loads a sound from an audio file.</summary>
    public static Sound Load(string fileName)
    {
        return new Sound(SodiumAudioNative.SodiumLoadSound(fileName));
    }

    /// <summary>Creates a sound from a decoded wave.</summary>
    public static Sound FromWave(Wave wave)
    {
        ArgumentNullException.ThrowIfNull(wave);
        return new Sound(SodiumAudioNative.SodiumLoadSoundFromWave(wave.Handle));
    }

    /// <summary>Starts a new voice.</summary>
    public void Play()
    {
        SodiumAudioNative.SodiumPlaySound(Handle);
    }

    /// <summary>Stops every voice of this sound.</summary>
    public void Stop()
    {
        SodiumAudioNative.SodiumStopSound(Handle);
    }

    /// <summary>Sets the sound volume.</summary>
    public void SetVolume(float volume)
    {
        SodiumAudioNative.SodiumSetSoundVolume(Handle, volume);
    }

    /// <summary>Sets the playback pitch.</summary>
    public void SetPitch(float pitch)
    {
        SodiumAudioNative.SodiumSetSoundPitch(Handle, pitch);
    }

    /// <summary>Sets the stereo pan.</summary>
    public void SetPan(float pan)
    {
        SodiumAudioNative.SodiumSetSoundPan(Handle, pan);
    }

    /// <summary>Sets the low-pass cutoff in hertz.</summary>
    public void SetFilter(float cutoffHz)
    {
        SodiumAudioNative.SodiumSetSoundFilter(Handle, cutoffHz);
    }

    /// <summary>Enables or disables looping.</summary>
    public void SetLooping(bool looping)
    {
        SodiumAudioNative.SodiumSetSoundLooping(Handle, looping ? 1 : 0);
    }

    /// <summary>Sets a 2D position with a maximum audible distance.</summary>
    public void SetPosition(float x, float y, float maxDistance)
    {
        SodiumAudioNative.SodiumSetSoundPosition(Handle, x, y, maxDistance);
    }

    /// <summary>Returns true while any voice plays.</summary>
    public bool IsPlaying => !IsDisposed && SodiumAudioNative.SodiumIsSoundPlaying(handle) != 0;

    /// <summary>Returns true when looping is enabled.</summary>
    public bool IsLooping => !IsDisposed && SodiumAudioNative.SodiumIsSoundLooping(handle) != 0;

    /// <summary>Returns the first voice time in seconds.</summary>
    public double Time => !IsDisposed ? SodiumAudioNative.SodiumGetSoundTime(handle) : 0.0;

    /// <summary>Returns the sound length in seconds.</summary>
    public double TimeLength =>
        !IsDisposed ? SodiumAudioNative.SodiumGetSoundTimeLength(handle) : 0.0;

    /// <summary>Returns the current pitch.</summary>
    public float Pitch => !IsDisposed ? SodiumAudioNative.SodiumGetSoundPitch(handle) : 0.0f;

    /// <summary>Returns the number of active voices.</summary>
    public int VoiceCount => !IsDisposed ? SodiumAudioNative.SodiumGetSoundVoiceCount(handle) : 0;

    /// <summary>Seeks the first voice.</summary>
    public void Seek(double seconds)
    {
        SodiumAudioNative.SodiumSeekSound(Handle, seconds);
    }

    /// <summary>Queues the sound for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override void ReleaseNative()
    {
        if (handle.id != 0)
        {
            AudioLifetime.UnloadSound(handle);
        }
    }
}

/// <summary>Streams a music track from its file.</summary>
public sealed class Music : NativeResource
{
    private readonly SodiumMusic handle;

    internal Music(SodiumMusic handle)
    {
        this.handle = handle;
    }

    private SodiumMusic Handle
    {
        get
        {
            ThrowIfDisposed();
            return handle;
        }
    }

    /// <summary>Returns true when the music exists.</summary>
    public bool IsValid => !IsDisposed && handle.id != 0;

    /// <summary>Loads music from a file.</summary>
    public static Music Load(string fileName)
    {
        return new Music(SodiumAudioNative.SodiumLoadMusic(fileName));
    }

    /// <summary>Opens music from memory.</summary>
    public static unsafe Music FromMemory(ReadOnlySpan<byte> data)
    {
        fixed (byte* pointer = data)
        {
            return new Music(SodiumAudioNative.SodiumLoadMusicStreamFromMemory(pointer, data.Length));
        }
    }

    /// <summary>Starts or resumes playback.</summary>
    public void Play()
    {
        SodiumAudioNative.SodiumPlayMusic(Handle);
    }

    /// <summary>Pauses playback.</summary>
    public void Pause()
    {
        SodiumAudioNative.SodiumPauseMusic(Handle);
    }

    /// <summary>Resumes playback.</summary>
    public void Resume()
    {
        SodiumAudioNative.SodiumResumeMusic(Handle);
    }

    /// <summary>Stops playback.</summary>
    public void Stop()
    {
        SodiumAudioNative.SodiumStopMusic(Handle);
    }

    /// <summary>Seeks to a time in seconds.</summary>
    public void Seek(double seconds)
    {
        SodiumAudioNative.SodiumSeekMusic(Handle, seconds);
    }

    /// <summary>Sets the music volume.</summary>
    public void SetVolume(float volume)
    {
        SodiumAudioNative.SodiumSetMusicVolume(Handle, volume);
    }

    /// <summary>Sets the stereo pan.</summary>
    public void SetPan(float pan)
    {
        SodiumAudioNative.SodiumSetMusicPan(Handle, pan);
    }

    /// <summary>Sets the low-pass cutoff in hertz.</summary>
    public void SetFilter(float cutoffHz)
    {
        SodiumAudioNative.SodiumSetMusicFilter(Handle, cutoffHz);
    }

    /// <summary>Enables or disables looping.</summary>
    public void SetLooping(bool looping)
    {
        SodiumAudioNative.SodiumSetMusicLooping(Handle, looping ? 1 : 0);
    }

    /// <summary>Sets a 2D position with a maximum audible distance.</summary>
    public void SetPosition(float x, float y, float maxDistance)
    {
        SodiumAudioNative.SodiumSetMusicPosition(Handle, x, y, maxDistance);
    }

    /// <summary>Returns true while playing.</summary>
    public bool IsPlaying => !IsDisposed && SodiumAudioNative.SodiumIsMusicPlaying(handle) != 0;

    /// <summary>Returns the current time in seconds.</summary>
    public double Time => !IsDisposed ? SodiumAudioNative.SodiumGetMusicTime(handle) : 0.0;

    /// <summary>Returns the track length in seconds.</summary>
    public double TimeLength =>
        !IsDisposed ? SodiumAudioNative.SodiumGetMusicTimeLength(handle) : 0.0;

    /// <summary>Queues the music for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override void ReleaseNative()
    {
        if (handle.id != 0)
        {
            AudioLifetime.UnloadMusic(handle);
        }
    }
}

/// <summary>Streams a sound from its file without loading it fully.</summary>
public sealed class StreamSound : NativeResource
{
    private readonly SodiumStreamSound handle;

    internal StreamSound(SodiumStreamSound handle)
    {
        this.handle = handle;
    }

    private SodiumStreamSound Handle
    {
        get
        {
            ThrowIfDisposed();
            return handle;
        }
    }

    /// <summary>Returns true when the stream exists.</summary>
    public bool IsValid => !IsDisposed && handle.id != 0;

    /// <summary>Opens a stream sound from a file.</summary>
    public static StreamSound Load(string fileName)
    {
        return new StreamSound(SodiumAudioNative.SodiumLoadStreamSound(fileName));
    }

    /// <summary>Starts playback.</summary>
    public void Play()
    {
        SodiumAudioNative.SodiumPlayStreamSound(Handle);
    }

    /// <summary>Stops playback.</summary>
    public void Stop()
    {
        SodiumAudioNative.SodiumStopStreamSound(Handle);
    }

    /// <summary>Sets the volume.</summary>
    public void SetVolume(float volume)
    {
        SodiumAudioNative.SodiumSetStreamSoundVolume(Handle, volume);
    }

    /// <summary>Sets the stereo pan.</summary>
    public void SetPan(float pan)
    {
        SodiumAudioNative.SodiumSetStreamSoundPan(Handle, pan);
    }

    /// <summary>Sets the low-pass cutoff in hertz.</summary>
    public void SetFilter(float cutoffHz)
    {
        SodiumAudioNative.SodiumSetStreamSoundFilter(Handle, cutoffHz);
    }

    /// <summary>Sets a 2D position with a maximum audible distance.</summary>
    public void SetPosition(float x, float y, float maxDistance)
    {
        SodiumAudioNative.SodiumSetStreamSoundPosition(Handle, x, y, maxDistance);
    }

    /// <summary>Returns true while playing.</summary>
    public bool IsPlaying =>
        !IsDisposed && SodiumAudioNative.SodiumIsStreamSoundPlaying(handle) != 0;

    /// <summary>Returns the current time in seconds.</summary>
    public double Time => !IsDisposed ? SodiumAudioNative.SodiumGetStreamSoundTime(handle) : 0.0;

    /// <summary>Returns the stream length in seconds.</summary>
    public double TimeLength =>
        !IsDisposed ? SodiumAudioNative.SodiumGetStreamSoundTimeLength(handle) : 0.0;

    /// <summary>Returns the number of active voices.</summary>
    public int VoiceCount =>
        !IsDisposed ? SodiumAudioNative.SodiumGetStreamSoundVoiceCount(handle) : 0;

    /// <summary>Queues the stream for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override void ReleaseNative()
    {
        if (handle.id != 0)
        {
            AudioLifetime.UnloadStreamSound(handle);
        }
    }
}

/// <summary>Caches sound, music, and stream assets by file name.</summary>
public sealed class AudioAssetManager : NativeResource
{
    private readonly nint handle;

    /// <summary>Creates an empty asset manager.</summary>
    public AudioAssetManager()
    {
        handle = SodiumAudioNative.SodiumCreateAudioAssetManager();
    }

    /// <summary>Returns true when the manager exists.</summary>
    public bool IsValid => !IsDisposed && handle != 0;

    private unsafe SodiumAudioAssetManager* Pointer
    {
        get
        {
            ThrowIfDisposed();
            return (SodiumAudioAssetManager*)handle;
        }
    }

    /// <summary>Returns a cached sound, loading it when missing.</summary>
    public unsafe Sound GetSound(string fileName)
    {
        return new Sound(SodiumAudioNative.SodiumGetSoundAsset(Pointer, fileName));
    }

    /// <summary>Returns a cached music track, loading it when missing.</summary>
    public unsafe Music GetMusic(string fileName)
    {
        return new Music(SodiumAudioNative.SodiumGetMusicAsset(Pointer, fileName));
    }

    /// <summary>Returns a cached stream sound, opening it when missing.</summary>
    public unsafe StreamSound GetStreamSound(string fileName)
    {
        return new StreamSound(SodiumAudioNative.SodiumGetStreamSoundAsset(Pointer, fileName));
    }

    /// <summary>Reloads every cached asset. Returns false on failure.</summary>
    public unsafe bool Reload()
    {
        return SodiumAudioNative.SodiumReloadAudioAssets(Pointer) != 0;
    }

    /// <summary>Updates streamed assets. Returns false on failure.</summary>
    public unsafe bool Update()
    {
        return SodiumAudioNative.SodiumUpdateAudioAssets(Pointer) != 0;
    }

    protected override void ReleaseNative()
    {
        if (handle != 0)
        {
            AudioLifetime.DestroyAssetManager(handle);
        }
    }
}
