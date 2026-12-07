using System.Buffers.Text;
using Sodium;
using Sodium.Native;

namespace Sodium.Sample;

internal static class Program
{
    private const int WindowWidth = 1280;
    private const int WindowHeight = 720;
    private const int TerrainWidth = 32;
    private const int TerrainDepth = 32;
    private const int TerrainMaxHeight = 8;
    private const float VoxelSize = 1.0f;
    private const float CameraMinDistance = 6.0f;
    private const float CameraMaxDistance = 90.0f;
    private const float OrbitSensitivity = 0.006f;
    private const float ZoomStep = 0.86f;
    private const float FieldOfView = 45.0f;

    private static int Main(string[] args)
    {
        bool screenshot = args.Contains("--screenshot");
        bool resourceTest = args.Contains("--resource-test");

        if (!Window.Init(WindowWidth, WindowHeight, "sodium csharp voxels"))
        {
            Console.Error.WriteLine(Diagnostics.LastError ?? "init failed");
            return 1;
        }
        Window.SetTargetFps(0);

        if (resourceTest)
        {
            RenderTarget target = RenderTarget.Load(64, 64);
            if (!target.IsValid)
            {
                Window.Close();
                return 2;
            }
            target.Dispose();

            Draw.Begin();
            Draw.End();
            if (Resources.PendingCount != 0)
            {
                Window.Close();
                return 3;
            }
            Window.Close();
            return 0;
        }

        SodiumMesh mesh = Models.Cube(VoxelSize, VoxelSize, VoxelSize);
        SodiumModel model = Models.FromMesh(mesh);
        Models.UnloadMesh(ref mesh);

        SodiumImage whiteImage = Images.Color(1, 1, SodiumColor.White);
        SodiumTexture whiteTexture = Textures.FromImage(whiteImage);
        Images.Unload(ref whiteImage);

        SodiumMaterial material = Materials.Default();
        material.texture = whiteTexture;
        int materialIndex = Materials.Add(model, material);
        if (materialIndex >= 0)
        {
            Materials.SetMesh(model, 0, materialIndex);
        }

        SodiumInstance3D[] instances = new SodiumInstance3D[TerrainWidth * TerrainDepth * TerrainMaxHeight];
        int instanceCount = BuildTerrain(instances);

        Graphics3D.SetAmbient(0.35f);
        Graphics3D.SetLightDirection(SodiumVec3.Normalize(new SodiumVec3(0.4f, 0.9f, 0.3f)));
        Graphics3D.SetCullMode(SodiumCullMode3D.SODIUM_CULL_BACK);

        SodiumCamera3D camera = new()
        {
            position = new SodiumVec3(24.0f, 22.0f, 24.0f),
            target = new SodiumVec3(0.0f, 4.0f, 0.0f),
            up = SodiumVec3.UnitY,
            fovy = FieldOfView,
            projection = SodiumProjection.SODIUM_PROJECTION_PERSPECTIVE
        };

        float yaw = 0.7853982f;
        float pitch = 0.62f;
        float distance = 46.0f;
        int frame = 0;
        Span<byte> fpsText = stackalloc byte[32];

        while (!Window.ShouldClose())
        {
            if (Input.IsKeyPressed(SodiumKey.SODIUM_KEY_ESCAPE))
            {
                break;
            }
            if (Input.IsMouseButtonDown(SodiumMouseButton.SODIUM_MOUSE_LEFT))
            {
                SodiumVec2 delta = Input.MouseDelta;
                yaw -= delta.x * OrbitSensitivity;
                pitch += delta.y * OrbitSensitivity;
                pitch = Math.Clamp(pitch, -1.45f, 1.45f);
            }
            float wheel = Input.MouseWheel;
            if (wheel != 0.0f)
            {
                distance *= MathF.Pow(ZoomStep, wheel);
            }
            if (Input.IsKeyDown(SodiumKey.SODIUM_KEY_W))
            {
                distance -= 12.0f * (float)Window.FrameTime;
            }
            if (Input.IsKeyDown(SodiumKey.SODIUM_KEY_S))
            {
                distance += 12.0f * (float)Window.FrameTime;
            }
            distance = Math.Clamp(distance, CameraMinDistance, CameraMaxDistance);

            SodiumVec3 offset = new(
                MathF.Cos(pitch) * MathF.Sin(yaw) * distance,
                MathF.Sin(pitch) * distance,
                MathF.Cos(pitch) * MathF.Cos(yaw) * distance);
            camera.position = camera.target + offset;

            Draw.Begin();
            if (screenshot && frame == 2)
            {
                Draw.Screenshot("voxels.png");
            }
            Draw.Clear(new SodiumColor(10, 12, 18, 255));
            Graphics3D.Begin(camera);
            Graphics3D.ModelInstanced(model, instances.AsSpan(0, instanceCount));
            Graphics3D.End();
            "fps "u8.CopyTo(fpsText);
            Utf8Formatter.TryFormat(Window.Fps, fpsText[4..], out int fpsLength);
            Draw.Text(fpsText[..(4 + fpsLength)], 20.0f, 18.0f, 20.0f,
                      new SodiumColor(180, 210, 240));
            Draw.Text("drag orbit   wheel or W/S zoom"u8, 20.0f, 46.0f, 14.0f,
                      new SodiumColor(120, 140, 165));
            Draw.End();

            frame++;
            if (screenshot && frame >= 3)
            {
                break;
            }
        }

        Models.Unload(model);
        Textures.Unload(whiteTexture);
        Window.Close();
        return 0;
    }

    private static int BuildTerrain(SodiumInstance3D[] instances)
    {
        int count = 0;
        for (int x = 0; x < TerrainWidth; x++)
        {
            for (int z = 0; z < TerrainDepth; z++)
            {
                int height = TerrainHeight(x, z);
                for (int y = 0; y < height; y++)
                {
                    float worldX = x - TerrainWidth * 0.5f;
                    float worldZ = z - TerrainDepth * 0.5f;
                    instances[count].position = new SodiumVec3(worldX, y + 0.5f, worldZ);
                    instances[count].rotationAxis = SodiumVec3.UnitY;
                    instances[count].rotationAngle = 0.0f;
                    instances[count].scale = 1.0f;
                    instances[count].tint = VoxelColor(x, y, z, height);
                    count++;
                }
            }
        }
        return count;
    }

    private static int TerrainHeight(int x, int z)
    {
        float hills = 3.2f + 2.4f * MathF.Sin(x * 0.45f) + 1.9f * MathF.Cos(z * 0.38f);
        int height = (int)hills;
        return Math.Clamp(height, 1, TerrainMaxHeight);
    }

    private static SodiumColor VoxelColor(int x, int y, int z, int height)
    {
        SodiumColor baseColor;
        if (y == height - 1)
        {
            baseColor = new SodiumColor(86, 150, 74);
            if (((x + z) & 1) == 0)
            {
                baseColor = new SodiumColor(74, 134, 64);
            }
        }
        else if (y > height - 4)
        {
            baseColor = new SodiumColor(122, 96, 66);
        }
        else
        {
            baseColor = new SodiumColor(88, 88, 96);
        }

        uint hash = (uint)(x * 73856093) ^ (uint)(y * 19349663) ^ (uint)(z * 83492791);
        float variation = 0.9f + 0.14f * ((hash & 255u) / 255.0f);
        return new SodiumColor(
            (byte)Math.Clamp(baseColor.r * variation, 0.0f, 255.0f),
            (byte)Math.Clamp(baseColor.g * variation, 0.0f, 255.0f),
            (byte)Math.Clamp(baseColor.b * variation, 0.0f, 255.0f));
    }
}
