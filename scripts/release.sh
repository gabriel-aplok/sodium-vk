#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build-release"
dist="$root/dist"
version=${SODIUM_VERSION:-$(sed -n 's/^set(SODIUM_VERSION "\(.*\)" CACHE STRING.*/\1/p' "$root/CMakeLists.txt")}
publish=0

usage() {
    echo "usage: scripts/release.sh [--publish]"
    echo "  builds, tests, benchmarks, documents, and packages the current version"
    echo "  --publish also creates and pushes the v<version> tag"
}

for argument in "$@"; do
    case "$argument" in
        --publish)
            publish=1
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo "unknown argument: $argument" >&2
            usage >&2
            exit 1
            ;;
    esac
done

if [ -z "$version" ]; then
    echo "cannot read SODIUM_VERSION from CMakeLists.txt" >&2
    exit 1
fi

if [ "$publish" -eq 1 ]; then
    git -C "$root" rev-parse --is-inside-work-tree >/dev/null 2>&1 || {
        echo "publishing needs a git repository" >&2
        exit 1
    }
    if [ -n "$(git -C "$root" status --porcelain)" ]; then
        echo "publishing needs a clean worktree" >&2
        exit 1
    fi
    git -C "$root" remote get-url origin >/dev/null 2>&1 || {
        echo "publishing needs an origin remote" >&2
        exit 1
    }
    if git -C "$root" rev-parse -q --verify "refs/tags/v$version" >/dev/null; then
        echo "tag v$version already exists" >&2
        exit 1
    fi
fi

echo "sodium $version"
rm -rf "$build" "$dist"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DSODIUM_VERSION="$version"
cmake --build "$build"

if [ -n "${DISPLAY:-}" ]; then
    ctest --test-dir "$build" --output-on-failure
else
    xvfb-run -a ctest --test-dir "$build" --output-on-failure
fi

"$build/bench" --check
cmake --build "$build" --target docs
cpack --config "$build/CPackConfig.cmake" -B "$dist"
tar -czf "$dist/sodium-docs.tar.gz" -C "$root/docs" api
ls -l "$dist"

if [ "$publish" -eq 1 ]; then
    git -C "$root" tag -a "v$version" -m "sodium $version"
    git -C "$root" push origin "v$version"
    echo "pushed v$version, the release workflow will publish the artifacts"
fi
