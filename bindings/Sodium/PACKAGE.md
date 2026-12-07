# Sodium.Safe

Safe .NET 10 wrapper for the sodium Vulkan 2D and 3D library.
It depends on `Sodium.Native` for the raw bindings and native runtimes.

```csharp
using Sodium;
using Sodium.Native;

if (!Window.Init(1280, 720, "sodium"))
{
    return;
}

while (!Window.ShouldClose())
{
    Draw.Begin();
    Draw.Clear(new SodiumColor(10, 12, 18));
    Draw.End();
}

Window.Close();
```

The namespace is `Sodium`. The assembly is `Sodium.Safe` to avoid a name
collision with native `sodium.dll` on Windows.
