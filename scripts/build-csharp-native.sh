#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
mode=Debug
windows=0
host=$(uname -s)

for argument in "$@"; do
    case "$argument" in
        --release) mode=Release ;;
        --windows) windows=1 ;;
        *)
            echo "unknown argument: $argument" >&2
            exit 1
            ;;
    esac
done

if [ "$host" = "Darwin" ]; then
    if [ "$windows" -eq 1 ]; then
        echo "--windows is not supported on macOS" >&2
        exit 1
    fi
    case "$(uname -m)" in
        arm64) rid=osx-arm64 ;;
        x86_64) rid=osx-x64 ;;
        *)
            echo "unsupported macOS architecture: $(uname -m)" >&2
            exit 1
            ;;
    esac

    prefix=$(brew --prefix)
    molten=$(brew --prefix molten-vk)
    build="$root/build-csharp"
    cmake -S "$root" -B "$build" -G Ninja \
        -DCMAKE_BUILD_TYPE="$mode" \
        -DCMAKE_PREFIX_PATH="$prefix" \
        -DVulkan_LIBRARY="$molten/lib/libMoltenVK.dylib" \
        -DBUILD_SHARED_LIBS=ON \
        -DSODIUM_BUILD_EXAMPLES=OFF \
        -DSODIUM_BUILD_TESTS=OFF >/dev/null
    cmake --build "$build" --target sodium sodium_audio

    dest="$root/bindings/Sodium.Native/runtimes/$rid/native"
    mkdir -p "$dest"
    cp -L "$build/libsodium.dylib" "$dest/"
    cp -L "$build/libsodium_audio.dylib" "$dest/"
    echo "macos native assets copied to $dest"
    exit 0
fi

build="$root/build-csharp"
cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE="$mode" \
    -DBUILD_SHARED_LIBS=ON \
    -DSODIUM_BUILD_EXAMPLES=OFF \
    -DSODIUM_BUILD_TESTS=OFF >/dev/null
cmake --build "$build" --target sodium sodium_audio

dest="$root/bindings/Sodium.Native/runtimes/linux-x64/native"
mkdir -p "$dest"
cp -L "$build/libsodium.so" "$dest/"
cp -L "$build/libsodium_audio.so" "$dest/"
echo "linux native assets copied to $dest"

if [ "$windows" -eq 1 ]; then
    deps=${SODIUM_WINDOWS_DEPS:-"$HOME/.cache/sodium-windows-deps/prefix"}
    if [ ! -d "$deps/lib" ]; then
        echo "windows dependency prefix not found: $deps" >&2
        exit 1
    fi
    winbuild="$root/build-csharp-windows"
    cmake -S "$root" -B "$winbuild" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64.cmake" \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_SHARED_LIBS=ON \
        -DSODIUM_WINDOWS_DEPS="$deps" \
        -DSODIUM_BUILD_EXAMPLES=OFF \
        -DSODIUM_BUILD_TESTS=OFF >/dev/null
    cmake --build "$winbuild" --target sodium sodium_audio
    win="$root/bindings/Sodium.Native/runtimes/win-x64/native"
    mkdir -p "$win"
    cp -L "$winbuild/libsodium.dll" "$win/sodium.dll"
    cp -L "$winbuild/libsodium_audio.dll" "$win/sodium_audio.dll"
    cp -L "$deps/bin/"*.dll "$win/"
    gcc_runtime=$(x86_64-w64-mingw32-gcc -print-file-name=libgcc_s_seh-1.dll)
    if [ -f "$gcc_runtime" ]; then
        cp -L "$gcc_runtime" "$win/"
    fi
    echo "windows native assets copied to $win"
fi
