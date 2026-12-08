# Build and run

See [README.md](../README.md) for the project overview.

## Dependencies

    sudo apt install libvulkan-dev glslc libsdl3-dev libsdl3-image-dev libsdl3-ttf-dev libshaderc-dev libvorbis-dev vulkan-validationlayers mesa-vulkan-drivers

`libshaderc-dev` is only needed when runtime GLSL compilation is enabled. Both
build systems can turn it off, and it is on by default.

xmake is installed separately from https://xmake.io.

## xmake

    xmake f -m debug
    xmake
    ./build/linux/x86_64/debug/shapes [picture.png] [font.ttf]
    ./build/linux/x86_64/debug/game

Debug builds enable the Khronos validation layer. Release builds use
`xmake f -m release`.

Runtime shaderc compiles user shaders. `xmake f --runtime_shaderc=n` drops the
dependency. The built-in shaders still work, and `SodiumLoadShader`,
`SodiumLoadMeshShader`, and `SodiumLoadComputeShader` then report an error. The
test suite skips the custom shader checks in that configuration.

## CMake

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    cmake --install build --prefix /usr/local

Use `-DBUILD_SHARED_LIBS=ON` for shared libraries and
`-DSODIUM_BUILD_EXAMPLES=OFF` to skip the examples. Use
`-DSODIUM_RUNTIME_SHADER_COMPILER=OFF` to build without shaderc. The install
provides `sodium.pc` and `sodium_audio.pc` for pkg-config, plus a CMake package
with `sodium::sodium` and `sodium::sodium_audio`.

## Examples

Each example focuses on one feature and saves a PNG when asked to:

    camera   pan, rotate, zoom, world scissors      s -> camera.png
    mesh     grid and triangle meshes               s -> mesh.png
    text     wrap strings, styles, TTF, UTF-8       s -> text.png
    blend    alpha, additive, multiply, replace     s -> blend.png
    msaa     1x, 4x, 8x sample counts               s -> msaa.png
    effects  sprites, nine-slice, particles         s -> effects.png
    textinput text editing, mouse, selection        ctrl+s -> textinput.png
    atlas    atlas frames, refcount, hot reload     ctrl+s -> atlas.png
    image    resize, crop, flip, rotate, tint       s -> image.png
    input    key edges, key queue, delta, touch     s -> input.png
    world3d  3D camera, lights, animation           s -> world3d.png
    gltf     glTF static models                     s -> gltf.png
    skinned  skinned glTF, joints, animation        s -> skinned.png
    space    procedural solar system, atmosphere    --screenshot -> space.png
    window   state, opacity, cursor, fullscreen     s -> window.png
    demo     small playable scene with music        p -> demo.png

The demo finds `examples/assets/music.ogg` from the project root, or takes a
music path as its first argument. `xmake` also copies the asset next to the
binary.

## box3d example

`examples/box3d.c` shows a free camera over a box3d physics playground. It is
optional and only builds when a box3d prefix is given, the same way the Windows
cross build takes a dependency prefix. Build box3d first, then pass its prefix:

    xmake f --box3d_dir=/path/to/box3d/prefix -y
    xmake -y box3d

or with CMake:

    cmake -S . -B build -DSODIUM_BOX3D_ROOT=/path/to/box3d/prefix
    cmake --build build --target box3d

The prefix needs `include/box3d/box3d.h` and `lib/libbox3d.a`. `BOX3D_DIR` works
as a fallback for both build systems. Without it the target is skipped and the
rest of the examples build as usual.

## Windows cross-build

Install `mingw-w64`, `wine64`, `ninja-build`, `zstd`, and `curl`. Then build the
dependency prefix and the library:

    scripts/windows-deps.sh
    scripts/build-windows.sh
    scripts/build-windows.sh --run

`windows-deps.sh` downloads the SDL3 MinGW packages and the MSYS2 shaderc and
Vorbis packages, builds a prefix under `$HOME/.cache/sodium-windows-deps`, and
generates the Vulkan import library from Wine's `vulkan-1.dll`.
`build-windows.sh` uses `cmake/mingw-w64.cmake` and `SODIUM_WINDOWS_DEPS`, builds
`sodium`, `sodium_audio`, and `window`, and copies the runtime DLLs next to the
executable. `--run` starts the window example under Wine. Press `s` in the
example to save `window.png`.

The same build works with xmake:

    xmake f -p mingw -a x86_64 -m release --windows_deps="$HOME/.cache/sodium-windows-deps/prefix" -y
    xmake build window

Windows tests are not wired into CTest yet, so the cross build disables them.
`-DBUILD_SHARED_LIBS=ON` produces `libsodium.dll` and `libsodium_audio.dll` with
the C API exported.

### Native Windows build

Without `SODIUM_WINDOWS_DEPS`, CMake uses installed packages, so MSVC and vcpkg
work:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

SDL3, SDL3_image, SDL3_ttf, and Vulkan come from `find_package`. Vorbis is found
through its CMake package, pkg-config, or a plain library lookup. shaderc is
found through vcpkg's `unofficial-shaderc` package, an installed `shaderc`
package, or a plain library lookup. With vcpkg, point `CMAKE_TOOLCHAIN_FILE` at
`vcpkg.cmake` and install the SDL3, Vulkan, Vorbis, and shaderc ports.
`-DSODIUM_RUNTIME_SHADER_COMPILER=OFF` skips shaderc entirely, which also lets a
C-only project link without a C++ runtime.

## Tests

The suite covers allocation failure paths, audio, images and atlases, 3D
drawing, shaders, render targets, MSAA, OBJ and glTF models, skins, animation,
morph targets, text, input, files, cameras, collision, rays, timers, tweens,
spatial queries, the C++ wrapper, and validation output.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    cmake --build build
    ctest --test-dir build --output-on-failure

`-DSODIUM_BUILD_TESTS=OFF` skips them. With xmake, run a suite by target name.
The targets are `test_audio`, `test_graphics`, `test_fuzz`, `test_gameplay`,
`test_text_input`, `test_input`, `test_oom`, and `test_cpp`. The graphics test
needs a display. Debug builds fail the test when the validation layer reports a
message.

Under a display without DRI3, Mesa selects the lavapipe software driver.
Lavapipe leaks driver allocations at exit, so `tests/run_test.sh` disables
LeakSanitizer for the graphics and fuzz tests in that environment. On a hardware
Vulkan device or a non-lavapipe ICD, leak checking stays enabled.

## Android

`android/` is a test harness, not a supported target. It builds a small app from
`examples/android_test.c` and installs it on a device through adb. See
`android/README.md` for the steps. `scripts/build-android.sh` builds every
native dependency and the sodium shared libraries for `arm64-v8a`.

On Android the window surface reports its physical size, so resizing and
rotation work without extra calls. `SodiumGetWindowSafeArea` returns the
notch-free area in pixels. The on-screen keyboard stays down until the app calls
`SodiumStartTextInput`, which touch games need.

The library requires Vulkan 1.3 with `dynamicRendering` and `maintenance4`, which
excludes most older Android devices. The test app uses `minSdkVersion 33`,
because the NDK Vulkan stub before API 33 lacks the 1.3 entry points.

## Benchmark and packaging

A benchmark binary measures overlap tests, ray hits, easing, particle updates,
timers, and tweens:

    cmake --build build --target bench
    ./build/bench
    ./build/bench --check

`--check` uses generous absolute limits. For real regression detection, compare
against the versioned baseline in `bench/baseline.txt`:

    ./build/bench --check-baseline          # reports, never fails
    ./build/bench --check-baseline --gate   # fails above baseline * 1.35
    ./build/bench --write-baseline > bench/baseline.txt

Only `--gate` changes the exit code, so a busy developer machine reports `over`
without breaking the build. CI adds `--gate` with `SODIUM_BENCH_SLOW_FACTOR=2.5`
to absorb shared-runner variance. Regenerate the baseline on a quiet machine.

Generated API documentation needs Doxygen:

    cmake --build build --target docs

`CPack` produces a versioned archive and a Debian package:

    cpack --config build/CPackConfig.cmake -B dist

The docs version and the DEB version follow `SODIUM_VERSION`.

## Release

CI runs the test suite with GCC and Clang. For a local release, run
`scripts/release.sh`. It builds, tests, benchmarks, documents, and packages the
current version. Add `--publish` to create and push the `v<version>` tag. The
release workflow then uploads the archives and the DEB.
