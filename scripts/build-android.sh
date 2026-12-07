#!/usr/bin/env bash
# builds SDL3, SDL3_image, SDL3_ttf, libogg, libvorbis, and sodium for Android arm64.
# output goes to android/prebuilt and android/app/libs/arm64-v8a.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
: "${ANDROID_NDK_HOME:?set ANDROID_NDK_HOME}"
toolchain="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake"
api=android-33
# downloads and builds are cached under ~/.cache/sodium-android so a second run
# is fast and offline. override with SODIUM_ANDROID_CACHE.
cache="${SODIUM_ANDROID_CACHE:-$HOME/.cache/sodium-android}"
work="$cache/work"
prefix="$cache/prefix"

SDL3_VERSION=3.4.20
SDL3_IMAGE_VERSION=3.4.10
SDL3_TTF_VERSION=3.2.2

mkdir -p "$cache" "$work" "$prefix/lib" "$prefix/include"

fetch() {
    local name=$1 url=$2
    if [ ! -f "$work/$name" ]; then
        curl -fsSL -o "$work/$name.part" "$url"
        mv "$work/$name.part" "$work/$name"
    fi
    if [ ! -d "$work/${name%.tar.gz}" ]; then
        tar -xzf "$work/$name" -C "$work"
    fi
}

fetch "SDL3-$SDL3_VERSION.tar.gz" \
    "https://github.com/libsdl-org/SDL/releases/download/release-$SDL3_VERSION/SDL3-$SDL3_VERSION.tar.gz"
fetch "SDL3_image-$SDL3_IMAGE_VERSION.tar.gz" \
    "https://github.com/libsdl-org/SDL_image/releases/download/release-$SDL3_IMAGE_VERSION/SDL3_image-$SDL3_IMAGE_VERSION.tar.gz"
fetch "SDL3_ttf-$SDL3_TTF_VERSION.tar.gz" \
    "https://github.com/libsdl-org/SDL_ttf/releases/download/release-$SDL3_TTF_VERSION/SDL3_ttf-$SDL3_TTF_VERSION.tar.gz"

sdl="$work/SDL3-$SDL3_VERSION"
sdl_image="$work/SDL3_image-$SDL3_IMAGE_VERSION"
sdl_ttf="$work/SDL3_ttf-$SDL3_TTF_VERSION"

# sdlsatellite releases ship without their vendored dependencies
ensure_submodule() {
    local repo=$1 branch=$2 target=$3
    if [ ! -d "$target" ]; then
        git clone --depth 1 -b "$branch" "https://github.com/libsdl-org/$repo.git" "$target"
    fi
}

ensure_submodule zlib v1.3.1-SDL "$sdl_image/external/zlib"
ensure_submodule libpng v1.6.59-SDL "$sdl_image/external/libpng"
ensure_submodule freetype VER-2-13-2-SDL "$sdl_ttf/external/freetype"
ensure_submodule plutosvg v0.0.6-SDL "$sdl_ttf/external/plutosvg"
ensure_submodule plutovg v0.0.12-SDL "$sdl_ttf/external/plutovg"

ensure_submodule ogg v1.3.6 "$work/ogg" 2>/dev/null || true
if [ ! -d "$work/ogg" ]; then
    git clone --depth 1 -b v1.3.6 https://github.com/xiph/ogg.git "$work/ogg"
fi
if [ ! -d "$work/vorbis" ]; then
    git clone --depth 1 -b v1.3.7 https://github.com/xiph/vorbis.git "$work/vorbis"
fi

cmake_android() {
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DANDROID_ABI=arm64-v8a \
        -DANDROID_PLATFORM="$api" -DCMAKE_BUILD_TYPE=Release "$@"
}

build="$cache/build"
mkdir -p "$build"
cmake_android -S "$sdl" -B "$build/sdl" \
    -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF \
    -DSDL_EXAMPLES=OFF -DSDL_ANDROID_JAR=OFF >/dev/null
cmake --build "$build/sdl" --target SDL3-shared >/dev/null
cmake --install "$build/sdl" --prefix "$prefix" >/dev/null

cmake_android -S "$sdl_image" -B "$build/sdl-image" \
    -DSDL3_DIR="$prefix/lib/cmake/SDL3" -DSDLIMAGE_VENDORED=ON -DSDLIMAGE_SAMPLES=OFF \
    -DSDLIMAGE_JPG=OFF -DSDLIMAGE_WEBP=OFF -DSDLIMAGE_TIF=OFF -DSDLIMAGE_JXL=OFF \
    -DSDLIMAGE_AVIF=OFF >/dev/null
cmake --build "$build/sdl-image" >/dev/null
cmake --install "$build/sdl-image" --prefix "$prefix" >/dev/null

cmake_android -S "$sdl_ttf" -B "$build/sdl-ttf" \
    -DSDL3_DIR="$prefix/lib/cmake/SDL3" -DSDLTTF_VENDORED=ON -DSDLTTF_SAMPLES=OFF \
    -DSDLTTF_HARFBUZZ=OFF >/dev/null
cmake --build "$build/sdl-ttf" >/dev/null
cmake --install "$build/sdl-ttf" --prefix "$prefix" >/dev/null

cmake_android -S "$work/ogg" -B "$build/ogg" -DBUILD_SHARED_LIBS=ON -DINSTALL_DOCS=OFF >/dev/null
cmake --build "$build/ogg" >/dev/null
cp "$build/ogg"/libogg.so "$prefix/lib/"

cmake_android -S "$work/vorbis" -B "$build/vorbis" -DBUILD_SHARED_LIBS=ON \
    -DOGG_INCLUDE_DIR="$build/ogg/include;$work/ogg/include" \
    -DOGG_LIBRARY="$build/ogg/libogg.so" >/dev/null
cmake --build "$build/vorbis" >/dev/null
cp "$build/vorbis"/lib/libvorbis*.so "$prefix/lib/"

mkdir -p "$prefix/include/ogg" "$prefix/include/vorbis"
cp "$work/ogg/include/ogg/"*.h "$prefix/include/ogg/"
cp "$build/ogg/include/ogg/config_types.h" "$prefix/include/ogg/"
cp "$work/vorbis/include/vorbis/"*.h "$prefix/include/vorbis/"
cat > "$prefix/lib/pkgconfig/vorbisfile.pc" <<EOF
Name: vorbisfile
Description: vorbisfile library
Version: 1.3.7
Libs: $prefix/lib/libvorbisfile.so $prefix/lib/libvorbis.so $prefix/lib/libogg.so
Cflags: -I$prefix/include
EOF

# sodium needs pkg-config to resolve vorbisfile. The build directory records the
# prefix path, so drop it when the cache moves.
if [ -f "$root/build-android/CMakeCache.txt" ] &&
   ! grep -q "$prefix" "$root/build-android/CMakeCache.txt"; then
    rm -rf "$root/build-android"
fi
PKG_CONFIG_PATH="$prefix/lib/pkgconfig" cmake -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM="$api" \
    -DCMAKE_BUILD_TYPE=Debug -DBUILD_SHARED_LIBS=ON \
    -DSODIUM_BUILD_EXAMPLES=OFF -DSODIUM_BUILD_TESTS=OFF \
    -DSODIUM_RUNTIME_SHADER_COMPILER=OFF \
    -DSDL3_DIR="$prefix/lib/cmake/SDL3" \
    -DSDL3_image_DIR="$prefix/lib/cmake/SDL3_image" \
    -DSDL3_ttf_DIR="$prefix/lib/cmake/SDL3_ttf" \
    -S "$root" -B "$root/build-android" >/dev/null
cmake --build "$root/build-android" --target sodium sodium_audio >/dev/null

rm -rf "$root/android/prebuilt/lib" "$root/android/prebuilt/include" "$root/android/prebuilt/java"
mkdir -p "$root/android/prebuilt/lib" "$root/android/prebuilt/include" "$root/android/prebuilt/java"
cp "$prefix/lib"/lib*.so "$root/android/prebuilt/lib/"
cp "$root/build-android"/libsodium.so "$root/build-android"/libsodium_audio.so \
    "$root/android/prebuilt/lib/"
cp -r "$prefix/include/SDL3" "$root/android/prebuilt/include/"
cp -r "$sdl/android-project/app/src/main/java/org" "$root/android/prebuilt/java/"

mkdir -p "$root/android/app/libs/arm64-v8a"
cp "$root/android/prebuilt/lib"/*.so "$root/android/app/libs/arm64-v8a/"

echo "android packages ready in $root/android/prebuilt"
