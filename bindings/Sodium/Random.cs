using Sodium.Native;

namespace Sodium;

/// <summary>Uses the library random sequence.</summary>
public static class Random
{
    /// <summary>Seeds the sequence. Seed 0 is valid.</summary>
    public static void SetSeed(uint seed)
    {
        SodiumNative.SodiumSetRandomSeed(seed);
    }

    /// <summary>Returns an integer in the inclusive range.</summary>
    public static int Value(int min, int max)
    {
        return SodiumNative.SodiumGetRandomValue(min, max);
    }

    /// <summary>Returns a float in the inclusive range.</summary>
    public static float Float(float min, float max)
    {
        return SodiumNative.SodiumGetRandomFloat(min, max);
    }

    /// <summary>Returns unique integers in the inclusive range.</summary>
    public static unsafe int[] Sequence(int count, int min, int max)
    {
        if (count <= 0)
        {
            return Array.Empty<int>();
        }

        nint pointer = SodiumNative.SodiumLoadRandomSequence(count, min, max);
        if (pointer == 0)
        {
            return Array.Empty<int>();
        }

        int[] result = new int[count];
        new ReadOnlySpan<int>((void*)pointer, count).CopyTo(result);
        SodiumNative.SodiumUnloadRandomSequence((int*)pointer);
        return result;
    }
}
