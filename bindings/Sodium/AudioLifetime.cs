using Sodium.Native;

namespace Sodium;

internal static unsafe class AudioLifetime
{
    private static readonly object Sync = new();

    public static bool Init()
    {
        lock (Sync)
        {
            return SodiumAudioNative.SodiumAudioInit() != 0;
        }
    }

    public static void Shutdown()
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumAudioShutdown();
        }
    }

    public static void UnloadWave(SodiumWave wave)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumUnloadWave(&wave);
        }
    }

    public static void UnloadSound(SodiumSound sound)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumUnloadSound(sound);
        }
    }

    public static void UnloadMusic(SodiumMusic music)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumUnloadMusic(music);
        }
    }

    public static void UnloadStreamSound(SodiumStreamSound sound)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumUnloadStreamSound(sound);
        }
    }

    public static void DestroyAssetManager(nint manager)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumDestroyAudioAssetManager((SodiumAudioAssetManager*)manager);
        }
    }
}
