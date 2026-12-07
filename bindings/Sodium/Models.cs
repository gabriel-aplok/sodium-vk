using Sodium.Native;

namespace Sodium;

/// <summary>Creates and frees models from CPU meshes.</summary>
public static class Models
{
    /// <summary>Uploads a mesh and returns a model handle.</summary>
    public static SodiumModel FromMesh(SodiumMesh mesh)
    {
        return SodiumNative.SodiumLoadModelFromMesh(mesh);
    }

    /// <summary>Generates a cube mesh.</summary>
    public static SodiumMesh Cube(float width, float height, float length)
    {
        return SodiumNative.SodiumGenMeshCube(width, height, length);
    }

    /// <summary>Generates a sphere mesh.</summary>
    public static SodiumMesh Sphere(float radius, int rings, int slices)
    {
        return SodiumNative.SodiumGenMeshSphere(radius, rings, slices);
    }

    /// <summary>Frees a model and its GPU resources.</summary>
    public static void Unload(SodiumModel model)
    {
        SodiumNative.SodiumUnloadModel(model);
    }

    /// <summary>Frees the CPU arrays of a mesh.</summary>
    public static unsafe void UnloadMesh(ref SodiumMesh mesh)
    {
        fixed (SodiumMesh* pointer = &mesh)
        {
            SodiumNative.SodiumUnloadMesh(pointer);
        }
    }
}

/// <summary>Creates materials and assigns them to model meshes.</summary>
public static class Materials
{
    /// <summary>Returns a default material with no texture.</summary>
    public static SodiumMaterial Default()
    {
        return SodiumNative.SodiumLoadMaterialDefault();
    }

    /// <summary>Adds a material copy to a model and returns its index, or -1.</summary>
    public static int Add(SodiumModel model, SodiumMaterial material)
    {
        return SodiumNative.SodiumAddModelMaterial(model, material);
    }

    /// <summary>Assigns a material index to a model mesh. Returns false on failure.</summary>
    public static bool SetMesh(SodiumModel model, int mesh, int material)
    {
        return SodiumNative.SodiumSetModelMeshMaterial(model, mesh, material) != 0;
    }
}
