#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
destination=${1:-"$HOME/.cache/sodium-windows-deps"}
src="$destination/src"
prefix="$destination/prefix"

sdl_version=3.4.20
sdl_image_version=3.4.10
sdl_ttf_version=3.2.2
shaderc_version=2026.4-1
vorbis_version=1.3.7-3
ogg_version=1.3.6-1

for tool in curl tar zstd objdump x86_64-w64-mingw32-dlltool python3; do
    command -v "$tool" >/dev/null || {
        echo "missing tool: $tool" >&2
        exit 1
    }
done

for directory in /usr/include/vulkan /usr/include/vk_video; do
    if [ ! -d "$directory" ]; then
        echo "missing Vulkan headers: $directory" >&2
        exit 1
    fi
done

vulkan_dll=/usr/lib/x86_64-linux-gnu/wine/x86_64-windows/vulkan-1.dll
if [ ! -f "$vulkan_dll" ]; then
    echo "missing Wine Vulkan loader: $vulkan_dll" >&2
    exit 1
fi

mkdir -p "$src" "$prefix/include" "$prefix/lib" "$prefix/bin"

fetch() {
    local url=$1
    local file=$2
    if [ ! -f "$src/$file" ]; then
        curl -fsSL --retry 2 -o "$src/$file" "$url"
    fi
}

fetch "https://github.com/libsdl-org/SDL/releases/download/release-$sdl_version/SDL3-devel-$sdl_version-mingw.tar.gz" SDL3.tar.gz
fetch "https://github.com/libsdl-org/SDL_image/releases/download/release-$sdl_image_version/SDL3_image-devel-$sdl_image_version-mingw.tar.gz" SDL3_image.tar.gz
fetch "https://github.com/libsdl-org/SDL_ttf/releases/download/release-$sdl_ttf_version/SDL3_ttf-devel-$sdl_ttf_version-mingw.tar.gz" SDL3_ttf.tar.gz
fetch "https://repo.msys2.org/mingw/mingw64/mingw-w64-x86_64-shaderc-$shaderc_version-any.pkg.tar.zst" shaderc.pkg.tar.zst
fetch "https://repo.msys2.org/mingw/mingw64/mingw-w64-x86_64-libvorbis-$vorbis_version-any.pkg.tar.zst" libvorbis.pkg.tar.zst
fetch "https://repo.msys2.org/mingw/mingw64/mingw-w64-x86_64-libogg-$ogg_version-any.pkg.tar.zst" libogg.pkg.tar.zst

tar -xzf "$src/SDL3.tar.gz" -C "$src"
tar -xzf "$src/SDL3_image.tar.gz" -C "$src"
tar -xzf "$src/SDL3_ttf.tar.gz" -C "$src"
mkdir -p "$src/msys"
tar --zstd -xf "$src/shaderc.pkg.tar.zst" -C "$src/msys"
tar --zstd -xf "$src/libvorbis.pkg.tar.zst" -C "$src/msys"
tar --zstd -xf "$src/libogg.pkg.tar.zst" -C "$src/msys"

sdl="$src/SDL3-$sdl_version/x86_64-w64-mingw32"
sdl_image="$src/SDL3_image-$sdl_image_version/x86_64-w64-mingw32"
sdl_ttf="$src/SDL3_ttf-$sdl_ttf_version/x86_64-w64-mingw32"
msys="$src/msys/mingw64"

rm -rf "$prefix"
mkdir -p "$prefix/include" "$prefix/lib" "$prefix/bin"
ln -s "$sdl/include/SDL3" "$prefix/include/SDL3"
ln -s "$sdl_image/include/SDL3_image" "$prefix/include/SDL3_image"
ln -s "$sdl_ttf/include/SDL3_ttf" "$prefix/include/SDL3_ttf"
ln -s "$msys/include/ogg" "$prefix/include/ogg"
ln -s "$msys/include/shaderc" "$prefix/include/shaderc"
ln -s "$msys/include/vorbis" "$prefix/include/vorbis"
ln -s /usr/include/vulkan "$prefix/include/vulkan"
ln -s /usr/include/vk_video "$prefix/include/vk_video"

for directory in "$sdl/lib" "$sdl_image/lib" "$sdl_ttf/lib" "$msys/lib"; do
    find "$directory" -maxdepth 1 -type f \( -name '*.a' -o -name '*.dll.a' \) \
        -exec ln -sf {} "$prefix/lib/" \;
done
for directory in "$sdl/bin" "$sdl_image/bin" "$sdl_ttf/bin" "$msys/bin"; do
    find "$directory" -maxdepth 1 -type f -name '*.dll' -exec ln -sf {} "$prefix/bin/" \;
done
if [ -f /usr/x86_64-w64-mingw32/lib/libwinpthread-1.dll ]; then
    ln -sf /usr/x86_64-w64-mingw32/lib/libwinpthread-1.dll "$prefix/bin/"
fi

python3 - "$vulkan_dll" "$destination/vulkan-1.def" <<'PY'
import re
import subprocess
import sys

dll, output = sys.argv[1], sys.argv[2]
text = subprocess.check_output(["objdump", "-p", dll], text=True)
names = []
for line in text.splitlines():
    match = re.search(r"Forwarder RVA -- winevulkan\.(vk\w+)", line)
    if match:
        names.append(match.group(1))
with open(output, "w") as handle:
    handle.write("LIBRARY vulkan-1.dll\nEXPORTS\n")
    for name in sorted(set(names)):
        handle.write(name + "\n")
PY
x86_64-w64-mingw32-dlltool -d "$destination/vulkan-1.def" -l "$prefix/lib/libvulkan-1.a"

echo "SODIUM_WINDOWS_DEPS=$prefix"
