using Sodium.Native;

namespace Sodium;

/// <summary>Compiles and dispatches compute shaders.</summary>
public static class Compute
{
    /// <summary>Compiles a compute shader.</summary>
    public static SodiumComputeShader Load(string code)
    {
        return SodiumNative.SodiumLoadComputeShader(code);
    }

    /// <summary>Frees a compute shader.</summary>
    public static void Unload(SodiumComputeShader shader)
    {
        SodiumNative.SodiumUnloadComputeShader(shader);
    }

    /// <summary>Writes one vec4 push constant slot.</summary>
    public static bool SetValue(SodiumComputeShader shader, int slot, float x, float y, float z,
                                float w)
    {
        return SodiumNative.SodiumSetComputeValue(shader, slot, x, y, z, w) != 0;
    }

    /// <summary>Binds a storage buffer to a shader slot.</summary>
    public static bool BindStorage(SodiumComputeShader shader, int slot, SodiumStorageBuffer buffer)
    {
        return SodiumNative.SodiumBindComputeStorageBuffer(shader, slot, buffer) != 0;
    }

    /// <summary>Dispatches work groups.</summary>
    public static bool Dispatch(SodiumComputeShader shader, int groupsX, int groupsY, int groupsZ)
    {
        return SodiumNative.SodiumDispatchCompute(shader, groupsX, groupsY, groupsZ) != 0;
    }
}

/// <summary>Creates, updates, and reads GPU storage buffers.</summary>
public static class StorageBuffers
{
    /// <summary>Creates a storage buffer from initial bytes.</summary>
    public static unsafe SodiumStorageBuffer Load(ReadOnlySpan<byte> data)
    {
        fixed (byte* pointer = data)
        {
            return SodiumNative.SodiumLoadStorageBuffer(data.Length, (nint)pointer);
        }
    }

    /// <summary>Uploads new bytes to a storage buffer.</summary>
    public static unsafe bool Update(SodiumStorageBuffer buffer, ReadOnlySpan<byte> data)
    {
        fixed (byte* pointer = data)
        {
            return SodiumNative.SodiumUpdateStorageBuffer(buffer, (nint)pointer, data.Length) != 0;
        }
    }

    /// <summary>Reads bytes from a storage buffer.</summary>
    public static unsafe bool Read(SodiumStorageBuffer buffer, Span<byte> data)
    {
        fixed (byte* pointer = data)
        {
            return SodiumNative.SodiumReadStorageBuffer(buffer, (nint)pointer, data.Length) != 0;
        }
    }

    /// <summary>Frees a storage buffer.</summary>
    public static void Unload(SodiumStorageBuffer buffer)
    {
        SodiumNative.SodiumUnloadStorageBuffer(buffer);
    }
}
