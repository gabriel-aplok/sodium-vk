#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
out="$root/dist/nuget"
windows=()

for argument in "$@"; do
    case "$argument" in
        --windows) windows=(--windows) ;;
        *)
            echo "unknown argument: $argument" >&2
            exit 1
            ;;
    esac
done

mkdir -p "$out"
bash "$root/scripts/build-csharp-native.sh" --release "${windows[@]}"
dotnet run --project "$root/bindgen/Sodium.BindGen.csproj" -- --root "$root" --check
dotnet pack "$root/bindings/Sodium.Native/Sodium.Native.csproj" -c Release -o "$out"
dotnet pack "$root/bindings/Sodium/Sodium.csproj" -c Release -o "$out"
ls -l "$out"
