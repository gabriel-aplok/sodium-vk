using Sodium.Native;

namespace Sodium;

/// <summary>Loads a texture atlas and draws its named frames.</summary>
public sealed class Atlas : NativeResource
{
    private readonly nint handle;

    private Atlas(nint handle)
    {
        this.handle = handle;
    }

    /// <summary>Returns true when the atlas loaded.</summary>
    public bool IsValid => !IsDisposed && handle != 0;

    /// <summary>Loads an atlas from a file.</summary>
    public static Atlas Load(string fileName)
    {
        return new Atlas(SodiumNative.SodiumLoadAtlas(fileName));
    }

    private unsafe SodiumAtlas* Pointer
    {
        get
        {
            ThrowIfDisposed();
            return (SodiumAtlas*)handle;
        }
    }

    /// <summary>Returns the atlas texture.</summary>
    public unsafe SodiumTexture Texture => SodiumNative.SodiumAtlasTexture(Pointer);

    /// <summary>Returns the number of named frames.</summary>
    public unsafe int FrameCount => SodiumNative.SodiumGetAtlasFrameCount(Pointer);

    /// <summary>Looks up a frame rectangle by name.</summary>
    public unsafe bool TryGetFrame(string name, out SodiumRectangle rectangle)
    {
        SodiumRectangle value;
        int result = SodiumNative.SodiumGetAtlasFrame(Pointer, name, &value);
        rectangle = value;
        return result != 0;
    }

    /// <summary>Returns the frame name at an index.</summary>
    public unsafe string? FrameName(int index)
    {
        return NativeText.FromUtf8(SodiumNative.SodiumGetAtlasFrameName(Pointer, index));
    }

    /// <summary>Draws a named frame at a destination rectangle.</summary>
    public unsafe void DrawFrame(string name, SodiumRectangle destination, SodiumVec2 origin,
                                 float rotation, bool flipX, bool flipY, SodiumColor tint)
    {
        SodiumNative.SodiumDrawAtlasFrame(Pointer, name, destination, origin, rotation,
                                          flipX ? 1 : 0, flipY ? 1 : 0, tint);
    }

    /// <summary>Queues the atlas for release.</summary>
    public void Unload()
    {
        Dispose();
    }

    protected override unsafe void ReleaseNative()
    {
        if (handle == 0)
        {
            return;
        }
        if (DeferredReleases.TryEnqueue(PendingRelease.ForPointer(ReleaseKind.Atlas, handle)))
        {
            return;
        }
        SodiumNative.SodiumUnloadAtlas((SodiumAtlas*)handle);
    }
}
