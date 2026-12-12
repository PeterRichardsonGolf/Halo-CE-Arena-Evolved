#!/usr/bin/env python3
"""A function's declaration in a header and its definition in a C file must agree (return type and parameter types).

Where the defining unit does not include the declaring header, the compiler never compares the two: the mismatch
links on one platform and misbehaves, or fails to link, on another (a long that is 4 bytes on Windows, a parameter
dropped in a merge). This reads the text of the tree's C files (no build needed), finds each prototype in a header and
each definition outside it, and compares the normalised signatures. A prototype that matches no definition's
signature is reported. Parameter names, `extern`, `static`, `inline`, qualifiers, struct/union/enum words, array
brackets and `void` lists do not count. Scalar typedefs are resolved (boolean, real, pixel32, uint32_t ...); int and
long are one class (the game is a 32-bit model), so a mismatch is a different count, a pointer against a value, a
different scalar size or kind (float against int), or a different return class. An unresolved named type (a struct
typedef) matches any other unresolved named type, and `void*` matches any pointer.

A rename header (a `*_names.h` of `#define old new` lines, as cev/cev_names.h gives the Custom Edition copy
its own names) applies from its `#include` to an `#undef` of that name, in the file that includes it: a definition
there is the renamed function, not the one the header elsewhere declares.

Accepted today: tools/ae_decl_def_baseline.txt, one `name | prototype file | definition file` per line
(--update rewrites it). Usage: ae_decl_def_check.py [--update] [files...]  (default: every tracked .c/.h/.inc outside
third_party, tools/, tests/, contrib/ (stand-ins and samples) and server/). Exit 1 on a mismatch the baseline lacks.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASELINE = ROOT / "tools" / "ae_decl_def_baseline.txt"
HEADER = "# Mismatches tools/ae_decl_def_check.py accepts today: name | prototype file | definition file. Rewrite with --update."
KEYWORDS = {"int", "char", "short", "long", "float", "double", "void", "unsigned", "signed", "const", "volatile",
            "struct", "union", "enum", "_Bool", "restrict", "__restrict"}
NOT_FUNCTIONS = {"if", "for", "while", "switch", "return", "sizeof", "defined", "else", "do", "typedef", "case"}
SIGNATURE = re.compile(
    r"(?P<ret>(?:[A-Za-z_]\w*[\s\*]+)+?)(?P<name>[A-Za-z_]\w*)\s*\((?P<params>(?:[^;{}()]|\([^()]*\))*)\)\s*(?P<end>[;{])")


def strip_source(text):
    """Comments, preprocessor lines, string and character literals removed; line structure kept."""
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\\n])+'", "0", text)
    out = []
    continued = False
    for line in text.split("\n"):
        if continued or line.lstrip().startswith("#"):
            continued = line.rstrip().endswith("\\")
            out.append("")
        else:
            out.append(line)
    return "\n".join(out)


def split_params(params):
    parts, depth, current = [], 0, ""
    for ch in params:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += ch
    parts.append(current)
    return [p.strip() for p in parts]


def normal_type(text, drop_name):
    """One type as a canonical string: no storage words or qualifiers, no struct/union/enum tag word, no
    parameter name, arrays as pointers."""
    if "(" in text:
        return re.sub(r"\s+", "", text)  # function pointer: as written
    text = re.sub(r"\[[^\]]*\]", "*", text)
    text = re.sub(r"\b(?:struct|union|enum)\s+", "", text)
    skip = ("WINAPI", "__stdcall", "__cdecl", "CALLBACK", "APIENTRY", "extern", "static", "inline", "register", "__inline", "__inline__", "const", "volatile", "restrict")
    words = [w for w in re.findall(r"\*|[A-Za-z_]\w*", text) if w not in skip]
    if drop_name and len(words) >= 2 and words[-1] not in KEYWORDS and words[-1] != "*":
        words = words[:-1]
    return " ".join(words).replace(" *", "*").replace("* ", "*")


SCALARS = {
    "char": "i8", "signed char": "i8", "unsigned char": "i8", "short": "i16", "unsigned short": "i16",
    "short int": "i16", "int": "i32", "unsigned": "i32", "unsigned int": "i32", "signed": "i32", "signed int": "i32",
    "long": "i32", "unsigned long": "i32", "long int": "i32", "unsigned long int": "i32",
    "VOID": "void", "long long": "i64", "unsigned long long": "i64", "float": "f32", "double": "f64", "void": "void",
    "_Bool": "i8", "bool": "i8", "int8_t": "i8", "uint8_t": "i8", "int16_t": "i16", "uint16_t": "i16",
    "int32_t": "i32", "uint32_t": "i32", "int64_t": "i64", "uint64_t": "i64", "size_t": "size", "ssize_t": "size",
    "intptr_t": "size", "uintptr_t": "size", "ptrdiff_t": "size",
}
ALIAS = re.compile(r"^typedef\s+((?:unsigned\s+|signed\s+|long\s+|short\s+)*(?:char|short|int|long|float|double|\w+_t))\s+(\w+)\s*;", re.M)


def collect_aliases(texts):
    """Scalar typedefs of the tree (`typedef unsigned long pixel32;`) added to the builtin scalar names."""
    table = dict(SCALARS)
    for _ in range(3):
        for text in texts:
            for base, name in ALIAS.findall(strip_source(text)):
                base = " ".join(base.split())
                if base in table and name not in table:
                    table[name] = table[base]
    return table


def classify(text, table):
    """'i32', 'f32', ... for a scalar, 'i32*' for a pointer to one, '*' for a void or unresolved pointer,
    'named' for an unresolved value type, or the text itself for a function pointer."""
    if text.startswith("(") or "(" in text:
        return "fn"
    stars = text.count("*")
    base = text.replace("*", "").strip()
    kind = table.get(base)
    if stars == 0:
        return kind or "named"
    if kind in (None, "void") or stars > 1:
        return "*"
    return kind + "*"


def compatible(one, two):
    if one == two:
        return True
    if "fn" in (one, two):
        return True
    if one == "*" and two.endswith("*") or two == "*" and one.endswith("*"):
        return True
    if "named" in (one, two) and (one in ("named", "*") or two in ("named", "*")):
        return True  # a handle typedef against a void pointer
    return False


def signature(match):
    ret = normal_type(match["ret"], False)
    params = match["params"].strip()
    if params in ("", "void"):
        return ret, ()
    items = tuple(normal_type(p, True) for p in split_params(params))
    if items and items[-1] == "":  # a trailing ellipsis leaves an empty type
        items = items[:-1] + ("...",)
    return ret, items


def same_signature(table, declared, defined):
    if not compatible(classify(declared[0], table), classify(defined[0], table)):
        return False
    if not declared[1]:
        return True  # `int f();` leaves the parameters unspecified in C
    if len(declared[1]) != len(defined[1]):
        return False
    return all(compatible(classify(a, table), classify(b, table)) for a, b in zip(declared[1], defined[1]))


def scan(path, text):
    """[(name, signature, line, is_definition)] for the file's prototypes and definitions at brace depth 0."""
    found = []
    depth = 0
    source = strip_source(text)
    # blank out function bodies so only file-level signatures are matched
    flat = []
    for ch in source:
        if ch == "{":
            depth += 1
            flat.append("{" if depth == 1 else (" " if ch != "\n" else ch))
        elif ch == "}":
            depth -= 1
            flat.append("}" if depth == 0 else " ")
        else:
            flat.append(ch if depth == 0 or ch == "\n" else " ")
    flat = "".join(flat)
    for match in SIGNATURE.finditer(flat):
        name = match["name"]
        words = match["ret"].split()
        if name in NOT_FUNCTIONS or not words or words[0] in ("typedef", "return", "else") or "=" in match["ret"]:
            continue
        if "static" in words or "typedef" in match["ret"]:
            continue
        line = flat.count("\n", 0, match.start("name")) + 1
        found.append((name, signature(match), line, match["end"] == "{"))
    return found


RENAME = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*$", re.M)
RENAME_INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]*_names\.h)"')
UNDEF = re.compile(r"^\s*#\s*undef\s+([A-Za-z_]\w*)")


def rename_tables(texts):
    """{header path: {old name: new name}} for the tree's rename headers (`*_names.h`)."""
    return {rel: dict(RENAME.findall(text)) for rel, text in texts.items() if rel.endswith("_names.h")}


def renamer(text, tables):
    """A function (name, line) -> the name the compiler sees at that line of this file, or None when the file
    includes no rename header. A rename applies from its header's #include to an #undef of the old name."""
    events = []
    for number, line in enumerate(text.split("\n"), 1):
        include = RENAME_INCLUDE.match(line)
        if include:
            wanted = Path(include[1]).name
            table = next((t for rel, t in tables.items() if Path(rel).name == wanted), None)
            if table:
                events.append((number, "add", table))
        undef = UNDEF.match(line)
        if undef:
            events.append((number, "undef", undef[1]))
    if not any(kind == "add" for _, kind, _ in events):
        return None

    def apply(name, line):
        active = {}
        for number, kind, payload in events:
            if number >= line:
                break
            if kind == "add":
                active.update(payload)
            else:
                active.pop(payload, None)
        return active.get(name, name)
    return apply


def tracked(patterns):
    """The tree's source files: git's list, or a walk where the tree has no .git (the build box's copies)."""
    out = subprocess.run(["git", "ls-files", "-z", *patterns], cwd=ROOT, capture_output=True, text=True)
    if out.returncode == 0:
        return [p for p in out.stdout.split("\0") if p and "third_party" not in p]
    found = []
    for pattern in patterns:
        found += [str(p.relative_to(ROOT)) for p in ROOT.rglob(pattern)
                  if p.is_file() and "third_party" not in p.parts and "build" not in p.relative_to(ROOT).parts[:1]]
    return sorted(found)


def family(rel):
    """Ports with their own host layer (android, switch, ps5, web, macos) define same-named functions of their own;
    a prototype is only compared with definitions of its own family (everything else is one)."""
    parts = rel.split("/")
    if parts[0] == "port" and len(parts) > 2 and parts[1] in ("android", "switch", "ps5", "web", "macos"):
        return parts[1]
    return "core"


def check(files):
    protos, defs = {}, {}
    texts = {}
    for rel in files:
        try:
            texts[rel] = (ROOT / rel).read_text(errors="replace")
        except OSError:
            continue
    table = collect_aliases(texts.values())
    renames = rename_tables(texts)
    for rel, text in texts.items():
        rename = renamer(text, renames) if renames else None
        for name, sig, line, is_def in scan(rel, text):
            if rename:
                name = rename(name, line)
            if rel.endswith(".h") and not is_def:
                protos.setdefault(name, []).append((sig, rel, line))
            elif not rel.endswith(".h") and is_def:
                defs.setdefault(name, []).append((sig, rel, line))
    bad = []
    for name, declared in protos.items():
        for sig, rel, line in defs.get(name, []):
            near = [d for d in declared if family(d[1]) == family(rel)]
            if near and not any(same_signature(table, d[0], sig) for d in near):
                shown = near[0]
                bad.append((name, shown[1], rel, shown[2], line, shown[0], sig))
    return bad


def in_scope(rel):
    return (not rel.startswith(("tools/", "server/")) and "/tools/" not in rel and "/tests/" not in rel
            and "/contrib/" not in rel)


def read_baseline():
    if not BASELINE.exists():
        return set()
    return {l for l in BASELINE.read_text().splitlines() if l and not l.startswith("#")}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--update", action="store_true")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    files = args.files or [f for f in tracked(["*.c", "*.h", "*.inc"]) if in_scope(f)]
    bad = check(files)
    keys = {f"{n} | {h} | {d}" for n, h, d, *_ in bad}
    if args.update:
        BASELINE.write_text(HEADER + "\n" + "\n".join(sorted(keys)) + "\n")
        print(f"baseline written: {len(keys)} mismatches over {len(files)} files")
        return 0
    known = read_baseline()
    new = [b for b in bad if f"{b[0]} | {b[1]} | {b[2]}" not in known]
    for name, header, source, hl, sl, hs, ds in sorted(new):
        print(f"mismatch {name}: {header}:{hl} {hs} vs {source}:{sl} {ds}")
    print(f"{len(files)} files, {len(keys)} mismatches, {len(new)} not in the baseline")
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
