#!/usr/bin/env python3
import re
import sys
from pathlib import Path

root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
headers = [root / "include/sodium.h", root / "include/sodium_audio.h"]
docs = root / "docs/api.md"
wrapper = root / "include/sodium.hpp"

declared = set()
for header in headers:
    declared.update(re.findall(r"\b(Sodium[A-Za-z0-9_]*)\s*\(", header.read_text()))

documented = set(re.findall(r"\b(Sodium[A-Za-z0-9_]*)\b", docs.read_text()))
wrapped = set(re.findall(r"\b(Sodium[A-Za-z0-9_]*)\s*\(", wrapper.read_text()))

missing_docs = sorted(declared - documented)
missing_declarations = sorted(wrapped - declared)

for name in missing_docs:
    print(f"undocumented public function: {name}")
for name in missing_declarations:
    print(f"wrapper calls undeclared function: {name}")

if missing_docs or missing_declarations:
    sys.exit(1)
print(f"api sync ok: {len(declared)} public functions")
