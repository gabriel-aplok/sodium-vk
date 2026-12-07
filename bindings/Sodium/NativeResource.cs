using System.Threading;

namespace Sodium;

/// <summary>
/// Base for native handles that must be released on the render thread.
/// Dispose and the finalizer enqueue the release. The render thread drains the
/// queue at a safe point.
/// </summary>
public abstract class NativeResource : IDisposable
{
    private int disposed;

    /// <summary>Returns true after Dispose or finalization.</summary>
    public bool IsDisposed => Volatile.Read(ref disposed) != 0;

    protected bool BeginDispose()
    {
        return Interlocked.Exchange(ref disposed, 1) == 0;
    }

    protected void ThrowIfDisposed()
    {
        if (IsDisposed)
        {
            throw new ObjectDisposedException(GetType().Name);
        }
    }

    /// <summary>Releases the native handle. Safe to call once.</summary>
    public void Dispose()
    {
        if (!BeginDispose())
        {
            return;
        }
        ReleaseNative();
        GC.SuppressFinalize(this);
    }

    ~NativeResource()
    {
        if (!BeginDispose())
        {
            return;
        }
        ReleaseNative();
    }

    /// <summary>Releases the native handle. Called once by Dispose or the finalizer.</summary>
    protected abstract void ReleaseNative();
}
