using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Sodium.Native;

namespace Sodium;

/// <summary>Installs an audio mix callback and keeps any managed delegate alive.</summary>
public static class AudioCallback
{
    private static readonly object Sync = new();
    private static nint currentPointer;
    private static SodiumAudioCallback? currentDelegate;

    /// <summary>
    /// Installs a managed callback. Dispose the result to remove it. Prefer the
    /// function pointer overload for NativeAOT and trimming.
    /// </summary>
    public static IDisposable Set(SodiumAudioCallback callback, nint userData)
    {
        ArgumentNullException.ThrowIfNull(callback);

        nint pointer = Marshal.GetFunctionPointerForDelegate(callback);
        return Register(pointer, callback, userData);
    }

    /// <summary>
    /// Installs an unmanaged callback from an <c>[UnmanagedCallersOnly]</c>
    /// method. No managed root is created.
    /// </summary>
    public static unsafe IDisposable Set(
        delegate* unmanaged[Cdecl]<float*, int, int, nint, void> callback, nint userData)
    {
        if (callback == null)
        {
            throw new ArgumentNullException(nameof(callback));
        }

        return Register((nint)callback, null, userData);
    }

    /// <summary>Removes the current callback.</summary>
    public static void Clear()
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumSetAudioCallback(0, 0);
            currentPointer = 0;
            currentDelegate = null;
        }
    }

    private static IDisposable Register(nint pointer, SodiumAudioCallback? root, nint userData)
    {
        lock (Sync)
        {
            SodiumAudioNative.SodiumSetAudioCallback(pointer, userData);
            currentPointer = pointer;
            currentDelegate = root;
            return new Registration(pointer);
        }
    }

    private sealed class Registration : IDisposable
    {
        private readonly nint pointer;
        private bool disposed;

        public Registration(nint pointer)
        {
            this.pointer = pointer;
        }

        public void Dispose()
        {
            if (disposed)
            {
                return;
            }
            disposed = true;
            lock (Sync)
            {
                if (currentPointer == pointer)
                {
                    SodiumAudioNative.SodiumSetAudioCallback(0, 0);
                    currentPointer = 0;
                    currentDelegate = null;
                }
            }
        }
    }
}
