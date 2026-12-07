# sodium

A small C 2D and 3D library on top of Vulkan, with an optional C++ wrapper and
some extras like audio. It is not a game engine.

- One window per context, plain C11 API with a `Sodium` prefix.
- Batched 2D and 3D rendering, sprites, atlases, fonts, models, glTF, shaders.
- Input, gestures, text input, timers, tweens, math, collision, spatial grid.
- Audio in its own library, so the renderer never pulls it in.
- Generated .NET 10 bindings in `bindings/`.
- Optional Dear ImGui backend in `extensions/imgui/`.

## Install dependencies

    sudo apt install libvulkan-dev glslc libsdl3-dev libsdl3-image-dev libsdl3-ttf-dev libshaderc-dev libvorbis-dev vulkan-validationlayers mesa-vulkan-drivers

`libshaderc-dev` is only needed for runtime GLSL compilation, which is on by
default and can be turned off in both build systems.

## Build

xmake, for the fast local loop:

    xmake f -m debug
    xmake
    ./build/linux/x86_64/debug/shapes

CMake, for CI, install, and packaging:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    cmake --install build --prefix /usr/local

## Minimal loop

```c
#include <sodium.h>

int main(void) {
    if (!SodiumInitWindow(800, 450, "sodium")) {
        return 1;
    }
    while (!SodiumWindowShouldClose()) {
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){18, 20, 28, 255});
        SodiumDrawText("hello", 20, 20, 24, (SodiumColor){235, 240, 250, 255});
        SodiumEndDrawing();
    }
    SodiumCloseWindow();
    return 0;
}
```

## Documentation

- [docs/build.md](docs/build.md): dependencies, xmake and CMake, examples,
  Windows cross-build, tests, benchmark, packaging, release.
- [docs/api.md](docs/api.md): full function list and per-area notes.
- [docs/csharp.md](docs/csharp.md): .NET bindings, generator, packing, macOS.
- [extensions/imgui/README.md](extensions/imgui/README.md): optional ImGui backend.
- [android/README.md](android/README.md): test app for Android arm64 devices.
- [CONTRIBUTING.md](CONTRIBUTING.md): scope, style, and commit rules.

## Requirements

Vulkan 1.3 with dynamic rendering and `maintenance4`. Debug builds enable the
Khronos validation layer when it is installed.

## AI usage

Not vibe coded. Chat AI, not agents, is used for analysis: spotting missing
docs, reviewing issues, checking test coverage. The code and fixes are written
by hand from those findings.

If you want to contribute, please understand the code you touch. Do not paste
in generated code you cannot explain. Reviews will ask why it works.

## License

zlib. See [LICENSE](LICENSE).
