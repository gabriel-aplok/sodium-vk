#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from collections import defaultdict
from dataclasses import dataclass

DEFAULT_MIN_LINES = 8
DEFAULT_MIN_TOKENS = 40
DEFAULT_THRESHOLD = 0.85
NEAR_MIN_TOKENS = 25
MAX_SHINGLE_FANOUT = 30
SHINGLE_SIZE = 5

KEYWORDS = frozenset(
    "auto break case catch char class const continue default delete do double else enum explicit "
    "export extern false float for friend goto if inline int long mutable namespace new noexcept "
    "nullptr operator private protected public register return short signed sizeof static struct "
    "switch template this throw true try typedef typename union unsigned using virtual void "
    "volatile while bool constexpr override final".split()
)

TOKEN_RE = re.compile(
    r"""
    (?P<string>"(?:\\.|[^"\\])*")
    | (?P<char>'(?:\\.|[^'\\])*')
    | (?P<comment>//[^\n]*|/\*.*?\*/)
    | (?P<number>\b\d[\w.]*)
    | (?P<ident>[A-Za-z_]\w*)
    | (?P<op>->\*|->|\+\+|--|<<=|>>=|<=|>=|==|!=|&&|\|\||<<|>>|\+=|-=|\*=|/=|%=|&=|\|=|\^=|::|\.\*|\.\.\.)
    | (?P<punct>\S)
    """,
    re.VERBOSE | re.DOTALL,
)

JOBS = (
    ("c", ("*.c", "*.h")),
    ("cpp", ("*.cpp", "*.cc", "*.cxx", "*.hpp", "*.hh", "*.hxx")),
)


@dataclass
class FunctionInfo:
    file: str
    start: int
    end: int
    name: str
    tokens: tuple
    digest: str

    @property
    def lines(self):
        return self.end - self.start + 1

    def label(self):
        return f"{self.file}:{self.start}-{self.end} {self.name}"

    def as_dict(self):
        return {"file": self.file, "line": self.start, "endLine": self.end, "name": self.name}


def function_name(text):
    match = re.search(r"([A-Za-z_]\w*)\s*\(", text)
    return match.group(1) if match else "?"


def body_tokens(text):
    # signature stays out, type and parameter names differ between copies
    tokens = []
    in_body = False
    for match in TOKEN_RE.finditer(text):
        kind = match.lastgroup
        value = match.group()
        if kind == "comment":
            continue
        if value == "{":
            in_body = True
        if not in_body:
            continue
        if kind == "string":
            tokens.append("STR")
        elif kind == "char":
            tokens.append("CHR")
        elif kind == "number":
            tokens.append("NUM")
        elif kind == "ident":
            tokens.append(value if value in KEYWORDS else "ID")
        else:
            tokens.append(value)
    return tuple(tokens)


def fail(message, code=2):
    print(message, file=sys.stderr)
    raise SystemExit(code)


def collect(binary, paths):
    functions = []
    for lang, globs in JOBS:
        cmd = [binary, "run", "--lang", lang, "--kind", "function_definition", "--json=stream"]
        for glob in globs:
            cmd += ["--globs", glob]
        cmd += paths
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            # ast-grep exits 1 with no output when no file matches the language, errors always write to stderr
            if not result.stdout and not result.stderr.strip():
                continue
            fail(result.stderr.strip() or f"ast-grep failed for language {lang}")
        for line in result.stdout.splitlines():
            line = line.strip()
            if not line.startswith("{"):
                continue
            node = json.loads(line)
            text = node.get("text", "")
            tokens = body_tokens(text)
            if not tokens:
                continue
            start = node["range"]["start"]["line"] + 1
            end = node["range"]["end"]["line"] + 1
            digest = hashlib.sha256(" ".join(tokens).encode()).hexdigest()[:12]
            functions.append(
                FunctionInfo(node["file"], start, end, function_name(text), tokens, digest)
            )
    return functions


def exact_groups(functions, min_lines, min_tokens):
    groups = defaultdict(list)
    for func in functions:
        if func.lines >= min_lines and len(func.tokens) >= min_tokens:
            groups[func.digest].append(func)
    result = [group for group in groups.values() if len(group) > 1]
    result.sort(key=lambda g: (-(g[0].lines * len(g)), g[0].file, g[0].start))
    return result


def shingles(tokens):
    return {tokens[i : i + SHINGLE_SIZE] for i in range(len(tokens) - SHINGLE_SIZE + 1)}


def near_pairs(functions, min_lines, min_tokens, threshold):
    pool = [
        func
        for func in functions
        if func.lines >= min_lines
        and len(func.tokens) >= max(min_tokens, NEAR_MIN_TOKENS)
    ]
    shingle_sets = [shingles(func.tokens) for func in pool]
    index = defaultdict(list)
    for position, func_shingles in enumerate(shingle_sets):
        for shingle in func_shingles:
            index[shingle].append(position)
    candidates = set()
    for positions in index.values():
        if len(positions) > MAX_SHINGLE_FANOUT:
            continue
        for left in range(len(positions)):
            for right in range(left + 1, len(positions)):
                candidates.add((positions[left], positions[right]))
    pairs = []
    for left, right in candidates:
        first, second = pool[left], pool[right]
        if first.digest == second.digest:
            continue
        union = shingle_sets[left] | shingle_sets[right]
        if not union:
            continue
        score = len(shingle_sets[left] & shingle_sets[right]) / len(union)
        if score >= threshold:
            pairs.append((score, first, second))
    pairs.sort(key=lambda item: (-item[0], item[1].file, item[1].start))
    return pairs


def main():
    parser = argparse.ArgumentParser(description="Find duplicate function bodies with ast-grep.")
    parser.add_argument("paths", nargs="*", default=["."], help="files or directories to scan")
    parser.add_argument("--min-lines", type=int, default=DEFAULT_MIN_LINES)
    parser.add_argument("--min-tokens", type=int, default=DEFAULT_MIN_TOKENS)
    parser.add_argument("--threshold", type=float, default=DEFAULT_THRESHOLD)
    parser.add_argument("--json", metavar="PATH", help="write the report as JSON to PATH")
    parser.add_argument("--fail-on-find", action="store_true", help="exit 1 when a group is found")
    args = parser.parse_args()
    if args.min_lines < 1:
        fail("--min-lines must be at least 1")
    if args.min_tokens < 1:
        fail("--min-tokens must be at least 1")
    if not 0 < args.threshold <= 1:
        fail("--threshold must be in the range (0, 1]")
    binary = shutil.which("ast-grep")
    if binary is None:
        fail("ast-grep not found on PATH, install @ast-grep/cli first")

    functions = collect(binary, args.paths)
    exact = exact_groups(functions, args.min_lines, args.min_tokens)
    near = near_pairs(functions, args.min_lines, args.min_tokens, args.threshold)

    print(f"functions analysed: {len(functions)}")
    print(f"exact duplicate groups: {len(exact)}")
    for group in exact:
        print(f"\n{group[0].digest} lines={group[0].lines} tokens={len(group[0].tokens)} count={len(group)}")
        for func in group:
            print(f"  {func.label()}")
    print(f"\nnear duplicate pairs (score >= {args.threshold}): {len(near)}")
    for score, first, second in near:
        print(f"{score:.2f}  {first.label()}  <->  {second.label()}")

    if args.json:
        report = {
            "functionsAnalysed": len(functions),
            "exactGroups": [
                {
                    "digest": group[0].digest,
                    "lines": group[0].lines,
                    "tokens": len(group[0].tokens),
                    "functions": [func.as_dict() for func in group],
                }
                for group in exact
            ],
            "nearPairs": [
                {"score": round(score, 4), "first": first.as_dict(), "second": second.as_dict()}
                for score, first, second in near
            ],
        }
        with open(args.json, "w", encoding="utf-8") as handle:
            json.dump(report, handle, indent=2)
            handle.write("\n")
    if args.fail_on_find and (exact or near):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
