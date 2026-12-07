using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Sodium.Native;
using Xunit;

namespace Sodium.Tests;

public sealed class HandleTests
{
    [Fact]
    public void SettingsRoundTripValues()
    {
        using Settings settings = new();
        Assert.True(settings.IsValid);

        settings.SetInt("window.width", 1920);
        settings.SetFloat("volume.master", 0.75f);
        settings.SetString("player.name", "voxel");

        Assert.Equal(1920, settings.GetInt("window.width", 0));
        Assert.Equal(0.75f, settings.GetFloat("volume.master", 0.0f), 4);
        Assert.Equal("voxel", settings.GetString("player.name", "none"));
    }

    [Fact]
    public void InputMapBindsAndClears()
    {
        using InputMap map = new(4);
        Assert.True(map.IsValid);
        Assert.True(map.BindKey(0, SodiumKey.SODIUM_KEY_W));
        Assert.True(map.BindButton(1, SodiumGamepadButton.SODIUM_GAMEPAD_A));
        Assert.True(map.BindAxis(2, SodiumGamepadAxis.SODIUM_GAMEPAD_LEFT_X, 0.2f));

        map.Clear();
        map.Update();
    }

    [Fact]
    public void Utf8MeasureTextIsAllocationFree()
    {
        ReadOnlySpan<byte> text = "fps 120"u8;
        _ = Draw.MeasureText(text, 20.0f);

        long before = GC.GetAllocatedBytesForCurrentThread();
        for (int index = 0; index < 1000; index++)
        {
            _ = Draw.MeasureText(text, 20.0f);
        }
        long allocated = GC.GetAllocatedBytesForCurrentThread() - before;

        Assert.True(allocated < 1024, $"allocated {allocated} bytes");
    }

    [Fact]
    public void TextFormatUsesDotNetFormatting()
    {
        Assert.Equal("score 42", Text.Format("score {0}", 42));
    }

    [Fact]
    public void DiagnosticsFiltersAndLogsWithoutFormatting()
    {
        Diagnostics.SetLogLevel(SodiumLogLevel.SODIUM_LOG_WARNING);
        Diagnostics.Log(SodiumLogLevel.SODIUM_LOG_INFO, "filtered 100%");
        Diagnostics.SetLogLevel(SodiumLogLevel.SODIUM_LOG_INFO);
        Diagnostics.Log(SodiumLogLevel.SODIUM_LOG_INFO, "bindings test 100%");
    }

    [Fact]
    public void ZeroActionInputMapIsInvalid()
    {
        using InputMap map = new(0);
        Assert.False(map.IsValid);
    }

    private static unsafe void OnAudio(float* samples, int frameCount, int channels, nint userData)
    {
        _ = samples;
        _ = frameCount;
        _ = channels;
        _ = userData;
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static unsafe void OnAudioUnmanaged(float* samples, int frameCount, int channels,
                                                nint userData)
    {
        _ = samples;
        _ = frameCount;
        _ = channels;
        _ = userData;
    }

    [Fact]
    public unsafe void AudioCallbackRegistersAndClears()
    {
        Environment.SetEnvironmentVariable("SDL_AUDIODRIVER", "dummy");
        bool started = Audio.Init();
        if (!started)
        {
            return;
        }
        try
        {
            using (AudioCallback.Set(OnAudio, 0))
            {
                GC.Collect();
                GC.WaitForPendingFinalizers();
                GC.Collect();
            }
            AudioCallback.Clear();
        }
        finally
        {
            Audio.Shutdown();
        }
    }

    [Fact]
    public unsafe void AudioCallbackAcceptsFunctionPointer()
    {
        Environment.SetEnvironmentVariable("SDL_AUDIODRIVER", "dummy");
        if (!Audio.Init())
        {
            return;
        }
        try
        {
            using (AudioCallback.Set(&OnAudioUnmanaged, 0))
            {
            }
            AudioCallback.Clear();
        }
        finally
        {
            Audio.Shutdown();
        }
    }

    [Fact]
    public void AudioAssetManagerQueuesRelease()
    {
        AudioAssetManager manager = new();
        Assert.True(manager.IsValid);

        manager.Dispose();
        Assert.True(manager.IsDisposed);
        Assert.Throws<ObjectDisposedException>(() => manager.Update());
        Resources.ProcessDeferred();
    }

    [Fact]
    public void InvalidWaveDisposesWithoutError()
    {
        Wave wave = Wave.FromMemory(new byte[] { 0 });
        Assert.False(wave.IsValid);

        wave.Dispose();
        Resources.ProcessDeferred();
    }

    [Fact]
    public void SafeAreaIsEmptyWithoutAWindow()
    {
        SodiumRectangle safe = Window.SafeArea;
        Assert.Equal(0.0f, safe.width);
        Assert.Equal(0.0f, safe.height);
    }

    [Fact]
    public void SettingsThrowAfterDispose()
    {
        Settings settings = new();
        settings.Dispose();
        Assert.False(settings.IsValid);
        Assert.Throws<ObjectDisposedException>(() => settings.GetInt("x", 0));
    }

    [Fact]
    public void InputMapThrowsAfterDispose()
    {
        InputMap map = new(1);
        map.Dispose();
        Assert.False(map.IsValid);
        Assert.Throws<ObjectDisposedException>(() => map.Update());
    }

    [Fact]
    public void AudioStartsOrReportsAnError()
    {
        Environment.SetEnvironmentVariable("SDL_AUDIODRIVER", "dummy");
        bool started = Audio.Init();
        if (started)
        {
            Audio.Shutdown();
            return;
        }
        Assert.NotNull(Audio.LastError);
    }
}
