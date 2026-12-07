using Sodium.Native;

namespace Sodium;

/// <summary>Draws into offscreen color and depth attachments.</summary>
public sealed class RenderTarget : NativeResource
{
    private readonly SodiumRenderTarget handle;

    private RenderTarget(SodiumRenderTarget handle)
    {
        this.handle = handle;
    }

    /// <summary>Returns true when the target exists.</summary>
    public bool IsValid => !IsDisposed && handle.id != 0;

    private SodiumRenderTarget Handle
    {
        get
        {
            ThrowIfDisposed();
            return handle;
        }
    }

    /// <summary>Creates a color render target.</summary>
    public static RenderTarget Load(int width, int height)
    {
        return new RenderTarget(SodiumNative.SodiumLoadRenderTarget(width, height));
    }

    /// <summary>Creates a single-sample target with a sampleable depth texture.</summary>
    public static RenderTarget LoadDepth(int width, int height)
    {
        return new RenderTarget(SodiumNative.SodiumLoadRenderTargetDepth(width, height));
    }

    /// <summary>Creates a target from an explicit description.</summary>
    public static unsafe RenderTarget Load(in SodiumRenderTargetDesc description)
    {
        fixed (SodiumRenderTargetDesc* pointer = &description)
        {
            return new RenderTarget(SodiumNative.SodiumLoadRenderTargetEx(pointer));
        }
    }

    /// <summary>Returns the number of color attachments.</summary>
    public int ColorCount => SodiumNative.SodiumRenderTargetColorCount(Handle);

    /// <summary>Returns one color attachment texture.</summary>
    public SodiumTexture ColorTexture(int color)
    {
        return SodiumNative.SodiumRenderTargetColorTexture(Handle, color);
    }

    /// <summary>Returns the depth texture.</summary>
    public SodiumTexture DepthTexture => SodiumNative.SodiumRenderTargetDepthTexture(Handle);

    /// <summary>Returns the first color texture.</summary>
    public SodiumTexture Texture => SodiumNative.SodiumRenderTargetTexture(Handle);

    /// <summary>Resizes the attachments. Returns false on failure.</summary>
    public bool Resize(int width, int height)
    {
        return SodiumNative.SodiumResizeRenderTarget(Handle, width, height) != 0;
    }

    /// <summary>Starts drawing into this target.</summary>
    public void Begin()
    {
        SodiumNative.SodiumBeginRenderTarget(Handle);
    }

    /// <summary>Starts drawing into this target with explicit clear options.</summary>
    public void Begin(SodiumPassOptions options)
    {
        SodiumNative.SodiumBeginRenderTargetEx(Handle, options);
    }

    /// <summary>Ends the current render target pass.</summary>
    public static void End()
    {
        SodiumNative.SodiumEndRenderTarget();
    }

    /// <summary>Queues the target for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override unsafe void ReleaseNative()
    {
        if (handle.id == 0)
        {
            return;
        }
        if (DeferredReleases.TryEnqueue(PendingRelease.ForId(ReleaseKind.RenderTarget, handle.id)))
        {
            return;
        }
        SodiumNative.SodiumUnloadRenderTarget(new SodiumRenderTarget { id = handle.id });
    }
}
