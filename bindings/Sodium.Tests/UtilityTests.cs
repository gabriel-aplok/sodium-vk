using Sodium.Native;
using Xunit;

namespace Sodium.Tests;

public sealed class UtilityTests
{
    [Fact]
    public void FileSaveLoadRoundTrips()
    {
        string path = Path.Combine(Path.GetTempPath(), $"sodium-test-{Guid.NewGuid():N}.txt");
        try
        {
            Assert.True(Files.SaveText(path, "hello 世界"));
            Assert.True(Files.Exists(path));
            Assert.True(Files.GetLength(path) > 0);
            Assert.Equal("hello 世界", Files.LoadText(path));
            Assert.Equal(".txt", Files.GetExtension(path));
            Assert.Equal(Path.GetFileNameWithoutExtension(path),
                         Files.GetFileNameWithoutExtension(path));
            Assert.Equal(
                Path.GetDirectoryName(path)?.TrimEnd(Path.DirectorySeparatorChar),
                Files.GetDirectoryPath(path)?.TrimEnd(Path.DirectorySeparatorChar));
        }
        finally
        {
            File.Delete(path);
        }
    }

    [Fact]
    public void DirectoryEnumerationFindsFiles()
    {
        string directory = Path.Combine(Path.GetTempPath(), $"sodium-dir-{Guid.NewGuid():N}");
        Directory.CreateDirectory(directory);
        try
        {
            File.WriteAllText(Path.Combine(directory, "one.txt"), "x");
            File.WriteAllText(Path.Combine(directory, "two.txt"), "y");

            string[] names = Files.Enumerate(directory).OrderBy(name => name).ToArray();
            Assert.Equal(new[] { "one.txt", "two.txt" }, names);
        }
        finally
        {
            Directory.Delete(directory, true);
        }
    }

    private static byte[] CreateWave()
    {
        using MemoryStream stream = new();
        using BinaryWriter writer = new(stream);
        writer.Write("RIFF"u8);
        writer.Write(36 + 4);
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);
        writer.Write((short)1);
        writer.Write((short)1);
        writer.Write(8000);
        writer.Write(8000);
        writer.Write((short)1);
        writer.Write((short)8);
        writer.Write("data"u8);
        writer.Write(4);
        writer.Write(new byte[] { 128, 128, 128, 128 });
        return stream.ToArray();
    }

    [Fact]
    public void WaveReleasesWhenAudioIsStopped()
    {
        Wave wave = Wave.FromMemory(CreateWave());
        Assert.True(wave.IsValid);

        wave.Dispose();
        Resources.ProcessDeferred();
        Assert.True(wave.IsDisposed);
    }

    [Fact]
    public void SoundReleasesWhileAudioIsAlive()
    {
        Environment.SetEnvironmentVariable("SDL_AUDIODRIVER", "dummy");
        if (!Audio.Init())
        {
            return;
        }
        try
        {
            Wave wave = Wave.FromMemory(CreateWave());
            Assert.True(wave.IsValid);

            Sound sound = Sound.FromWave(wave);
            Assert.True(sound.IsValid);

            wave.Dispose();
            sound.Dispose();
            Assert.True(sound.IsDisposed);
        }
        finally
        {
            Audio.Shutdown();
        }
    }

    [Fact]
    public void TextHelpersRoundTrip()
    {
        Assert.Equal("HELLO", Text.ToUpper("hello"));
        Assert.Equal("hello", Text.ToLower("HELLO"));
        Assert.Equal("ell", Text.Subtext("hello", 1, 3));
        Assert.Equal("hxllo", Text.Replace("hello", "e", "x"));
        Assert.Equal(42, Text.ToInteger("42"));
        Assert.Equal(4.5f, Text.ToFloat("4.5"), 3);
        Assert.Equal(5, Text.Length("hello"));
        Assert.True(Text.IsEqual("a", "a"));
        Assert.False(Text.IsEqual("a", "b"));
        Assert.Equal("a,b", Text.Join(new[] { "a", "b" }, ","));
        Assert.Equal(new[] { "a", "b" }, Text.Split("a,b", ','));
    }

    [Fact]
    public void RandomSequenceIsUniqueAndInRange()
    {
        Random.SetSeed(1234);
        int[] values = Random.Sequence(16, 10, 100);

        Assert.Equal(16, values.Length);
        Assert.All(values, value => Assert.InRange(value, 10, 100));
        Assert.Equal(values.Length, values.Distinct().Count());
    }

    [Fact]
    public void TimerProgressesAndFinishes()
    {
        Timer timer = new(1.0, false);
        Assert.True(timer.IsRunning);

        timer.Update(0.5);
        Assert.InRange(timer.Progress, 0.49, 0.51);
        Assert.False(timer.IsDone);

        timer.Update(0.6);
        Assert.True(timer.IsDone);
    }

    [Fact]
    public void TweenInterpolates()
    {
        Tween tween = new(0.0f, 10.0f, 1.0f, SodiumEase.SODIUM_EASE_LINEAR);

        float value = tween.Update(0.5f);
        Assert.InRange(value, 4.9f, 5.1f);

        tween.Update(0.6f);
        Assert.True(tween.IsDone);
    }
}
