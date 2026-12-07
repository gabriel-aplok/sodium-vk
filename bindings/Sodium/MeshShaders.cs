using Sodium.Native;

namespace Sodium;

/// <summary>Uses the optional mesh shader path when the GPU supports it.</summary>
public static class MeshShaders
{
    /// <summary>Returns true when the GPU supports mesh shaders.</summary>
    public static bool IsSupported()
    {
        return SodiumNative.SodiumIsMeshShaderSupported() != 0;
    }

    /// <summary>Compiles a mesh shader and fragment shader pair.</summary>
    public static SodiumShader Load(string meshCode, string fragmentCode)
    {
        return SodiumNative.SodiumLoadMeshShader(meshCode, fragmentCode);
    }

    /// <summary>Dispatches mesh shader work groups for one texture.</summary>
    public static void DrawTasks(SodiumShader shader, SodiumTexture texture, int groupsX,
                                 int groupsY, int groupsZ)
    {
        SodiumNative.SodiumDrawMeshShaderTasks(shader, texture, groupsX, groupsY, groupsZ);
    }
}
