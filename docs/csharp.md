# C# bindings

.NET 10 bindings generated from the C headers.

- `bindgen/` parses `include/sodium.h` and `include/sodium_audio.h` and writes
  `bindings/Sodium.Native/Generated/`.
- `bindings/Sodium.Native/` holds the raw `[LibraryImport]` calls, structs,
  enums, and constants.
- `bindings/Sodium/` is a thin safe layer over the raw bindings. It covers the
  gameplay loop: window, input, 2D and 3D drawing, models, textures, shaders,
  audio, fonts, atlases, settings, input maps, and render targets.
- `bindings/Sodium.Sample/` renders a voxel terrain with a live FPS readout.

## Build and run

    scripts/build-csharp-native.sh
    dotnet run --project bindings/Sodium.Sample

Regenerate after a header change and verify the checked-in output:

    dotnet run --project bindgen -- --root .
    dotnet run --project bindgen -- --root . --check

`scripts/test-csharp.sh` runs the generator check, native build, `dotnet test`,
and the ABI check. The ABI check compares C `sizeof` and `offsetof` with .NET
reflection.

Windows native assets use `scripts/build-csharp-native.sh --windows`.

## Design

The raw layer keeps the exact C names in `Sodium.Native`. Variadic functions are
listed in `Generated/Unsupported-*.txt` and are not generated.
`Diagnostics.Log` and `Text.Format` cover them.

Text drawing has string overloads and UTF-8 `ReadOnlySpan<byte>` overloads. The
span overloads avoid per-call marshalling. Both C# assemblies disable runtime
marshalling.

Audio callbacks use `AudioCallback.Set`, which pins the managed delegate until
the returned registration is disposed. A second overload takes a
`delegate* unmanaged[Cdecl]` callback for NativeAOT and trimming.

`Settings` and `InputMap` use `SafeHandle`. Atlas and render target handles are
finalizable classes whose releases are queued and drained on the render thread
by `Draw.Begin`, `Window.Close`, or `Resources.ProcessDeferred`. Audio handles
release directly because the native audio functions are mutex-protected, and
`Audio.Shutdown` holds the same lock across teardown.

## Packaging

    scripts/pack-csharp.sh
    scripts/pack-csharp.sh --windows

The packages land in `dist/nuget`. `Sodium.Safe` depends on `Sodium.Native`.
`Sodium.Native` carries the `linux-x64` and `win-x64` native libraries.

The repo pins .NET SDK 10.0.404 in `global.json`. SDK 10.0.404 uses
`Microsoft.DotNet.ILCompiler` 10.0.15. Older 10.0.3xx SDKs pull 10.0.9, which
has a NuGet advisory.

Publish a self-contained app for a target RID. Native assets are copied from the
matching `runtimes` folder:

    dotnet publish bindings/Sodium.Sample -c Release -r win-x64 \
        --self-contained true -o dist/win-x64

## macOS

Requires the Xcode command line tools and Homebrew packages:

    brew install cmake ninja sdl3 sdl3_image sdl3_ttf shaderc molten-vk vulkan-headers libvorbis

    scripts/build-csharp-native.sh
    dotnet test bindings/Sodium.Tests
    dotnet run --project bindings/Sodium.Sample

The script copies `libsodium.dylib` and `libsodium_audio.dylib` into
`runtimes/osx-arm64` or `runtimes/osx-x64` based on the host architecture.

The opt-in `macos` CI job builds the native libraries, runs the C tests
including allocation failure injection, runs `test_audio` and `test_graphics`,
runs the C# tests, and opens the sample window on Metal through MoltenVK. It
runs only when a pushed commit message contains `[macos]`. A normal push and the
`Run workflow` button both skip it.

The library enables `VK_KHR_portability_enumeration` and
`VK_KHR_portability_subset` when present. Without them the Vulkan loader does
not list MoltenVK as a device. The job links the Homebrew Vulkan loader, points
it at MoltenVK through `VK_ICD_FILENAMES`, and loads the Khronos validation
layer through `VK_LAYER_PATH`.
