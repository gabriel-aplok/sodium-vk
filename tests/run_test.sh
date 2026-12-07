#!/usr/bin/env bash
set -euo pipefail

binary=$1
shift

leaks=1
explicit_icd=0
if [ -n "${VK_ICD_FILENAMES:-}" ]; then
    explicit_icd=1
    case "$VK_ICD_FILENAMES" in
        *lvp*|*lavapipe*)
            leaks=0
            ;;
    esac
fi
if [ "$leaks" -eq 1 ] && [ "$explicit_icd" -eq 0 ] && [ -n "${DISPLAY:-}" ] &&
    command -v xdpyinfo >/dev/null 2>&1; then
    if ! xdpyinfo -queryExtensions 2>/dev/null | grep -q DRI3; then
        leaks=0
    fi
fi
if [ "$leaks" -eq 0 ]; then
    ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1}
    case ",$ASAN_OPTIONS," in
        *,detect_leaks=0,*)
            ;;
        *)
            ASAN_OPTIONS="$ASAN_OPTIONS:detect_leaks=0"
            ;;
    esac
    export ASAN_OPTIONS
fi

exec "$binary" "$@"
