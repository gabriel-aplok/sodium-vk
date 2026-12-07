#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)

dotnet run --project "$root/bindgen/Sodium.BindGen.csproj" -- --root "$root" --check
bash "$root/scripts/build-csharp-native.sh"
dotnet build "$root/bindings/Sodium.Native/Sodium.Native.csproj" -v q
dotnet build "$root/bindings/Sodium/Sodium.csproj" -v q
dotnet build "$root/bindings/Sodium.Sample/Sodium.Sample.csproj" -v q
dotnet build "$root/bindings/Sodium.AbiCheck/Sodium.AbiCheck.csproj" -v q
dotnet test "$root/bindings/Sodium.Tests/Sodium.Tests.csproj" -v q

cc -I"$root/include" "$root/bindings/Sodium.Native/Generated/AbiLayout.c" \
    -o "$root/build-csharp/abi_layout"
"$root/build-csharp/abi_layout" > "$root/build-csharp/abi_layout.txt"
dotnet run --project "$root/bindings/Sodium.AbiCheck/Sodium.AbiCheck.csproj" -- \
    "$root/build-csharp/abi_layout.txt"

echo "csharp checks passed"
