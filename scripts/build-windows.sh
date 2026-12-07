#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
deps=${SODIUM_WINDOWS_DEPS:-"$HOME/.cache/sodium-windows-deps/prefix"}
build="$root/build-windows"
run=0

usage() {
    echo "usage: scripts/build-windows.sh [--deps PATH] [--build DIR] [--run]"
    echo "  --deps PATH  MinGW dependency prefix from windows-deps.sh"
    echo "  --build DIR  build directory, default build-windows"
    echo "  --run        start window.exe under Wine after the build"
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --deps)
            deps=$2
            shift 2
            ;;
        --build)
            build=$2
            shift 2
            ;;
        --run)
            run=1
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo "unknown argument: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

if [ ! -d "$deps/include" ] || [ ! -d "$deps/lib" ]; then
    echo "dependency prefix not found: $deps" >&2
    echo "run scripts/windows-deps.sh first" >&2
    exit 1
fi

cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DSODIUM_WINDOWS_DEPS="$deps" \
    -DSODIUM_BUILD_EXAMPLES=ON \
    -DSODIUM_BUILD_TESTS=OFF
cmake --build "$build" --target sodium sodium_audio window world3d gltf skinned

cp -L "$deps/bin/"*.dll "$build/"

if [ "$run" -eq 1 ]; then
    wine=${WINE64:-/usr/lib/wine/wine64}
    WINEDEBUG=-all "$wine" "$build/window.exe"
else
    echo "run: WINEDEBUG=-all /usr/lib/wine/wine64 $build/window.exe"
fi
