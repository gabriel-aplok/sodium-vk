using Sodium.Native;

namespace Sodium;

internal enum ReleaseKind : byte
{
    RenderTarget,
    Atlas
}

internal readonly struct PendingRelease
{
    public readonly ReleaseKind Kind;
    public readonly nint Pointer;
    public readonly uint Id;

    private PendingRelease(ReleaseKind kind, nint pointer, uint id)
    {
        Kind = kind;
        Pointer = pointer;
        Id = id;
    }

    public static PendingRelease ForId(ReleaseKind kind, uint id)
    {
        return new PendingRelease(kind, 0, id);
    }

    public static PendingRelease ForPointer(ReleaseKind kind, nint pointer)
    {
        return new PendingRelease(kind, pointer, 0);
    }
}

internal static unsafe class DeferredReleases
{
    private static readonly object Sync = new();
    private static readonly Queue<PendingRelease> Queue = new();
    private static bool rendererAlive;

    public static bool RendererAlive
    {
        get
        {
            lock (Sync)
            {
                return rendererAlive;
            }
        }
    }

    public static void SetRendererAlive()
    {
        lock (Sync)
        {
            rendererAlive = true;
        }
    }

    public static int Count
    {
        get
        {
            lock (Sync)
            {
                return Queue.Count;
            }
        }
    }

    public static bool TryEnqueue(in PendingRelease release)
    {
        lock (Sync)
        {
            if (!rendererAlive)
            {
                return false;
            }
            Queue.Enqueue(release);
            return true;
        }
    }

    public static void Drain()
    {
        PendingRelease[] items;
        lock (Sync)
        {
            if (Queue.Count == 0)
            {
                return;
            }
            items = Queue.ToArray();
            Queue.Clear();
        }
        ReleaseAll(items);
    }

    public static void Shutdown(Action shutdownNative)
    {
        lock (Sync)
        {
            rendererAlive = false;
            PendingRelease[] items = Queue.ToArray();
            Queue.Clear();
            ReleaseAll(items);
            shutdownNative();
        }
    }

    private static void ReleaseAll(PendingRelease[] items)
    {
        foreach (PendingRelease release in items)
        {
            Release(release);
        }
    }

    private static void Release(in PendingRelease release)
    {
        switch (release.Kind)
        {
            case ReleaseKind.RenderTarget:
                SodiumNative.SodiumUnloadRenderTarget(new SodiumRenderTarget { id = release.Id });
                break;
            case ReleaseKind.Atlas:
                SodiumNative.SodiumUnloadAtlas((SodiumAtlas*)release.Pointer);
                break;
        }
    }
}

/// <summary>Drains native releases queued by finalizers and Dispose.</summary>
public static class Resources
{
    /// <summary>
    /// Releases queued atlas and render target handles on this thread.
    /// Audio handles release directly because the audio functions are
    /// mutex-protected.
    /// </summary>
    public static void ProcessDeferred()
    {
        DeferredReleases.Drain();
    }

    /// <summary>Returns the number of queued atlas and render target releases.</summary>
    public static int PendingCount => DeferredReleases.Count;
}
