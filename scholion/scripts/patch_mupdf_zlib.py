"""
Convert K&R function definitions in MuPDF's bundled zutil.c to ANSI-C prototypes.

Clang 17 (Xcode 16, macOS 15) defaults to C23, which removes K&R syntax as a
parse error. MuPDF 1.24.11's bundled zlib still uses K&R style in zutil.c.
This script patches those definitions in place before the MuPDF build.

Usage: python3 patch_mupdf_zlib.py <path/to/zutil.c>
"""

import re
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "thirdparty/zlib/zutil.c"

# Also patch zutil.h: it defines `fdopen` as a NULL macro for platforms that
# lack the function. On macOS 15 / Xcode 16 this macro is still set when
# _stdio.h is processed, turning the fdopen declaration into a syntax error.
# Guard the macro so it only applies where fdopen is genuinely absent.
path_h = path.replace("zutil.c", "zutil.h")
try:
    src_h = open(path_h).read()
    old_guard = "#ifndef fdopen\n#  define fdopen(fd, mode) NULL /* No fdopen() */\n#endif"
    new_guard = "#if !defined(__APPLE__) && !defined(fdopen)\n#  define fdopen(fd, mode) NULL /* No fdopen() */\n#endif"
    if old_guard in src_h:
        src_h = src_h.replace(old_guard, new_guard)
        open(path_h, "w").write(src_h)
        print(f"Patched {path_h}: fdopen macro guarded for non-Apple platforms")
    else:
        print(f"WARNING: fdopen guard not found in {path_h} — may already be patched or layout differs")
except FileNotFoundError:
    print(f"WARNING: {path_h} not found, skipping")

src = open(path).read()

# Match K&R function definition:
#   ret_type ZEXPORT func(p1, p2)\n
#       type p1;\n
#       type p2;\n
# Note: .*? (non-greedy) instead of [\w *]+\s+ — the greedy character class
# would consume the space before ZEXPORT, leaving \s+ nothing to match.
pattern = (
    r"(?m)^(.*?ZEXPORT\s+\w+)\s*\(([^)]+)\)\s*\n"
    r"((?:[ \t]+[\w *]+[ \t]+[\w]+;[ \t]*\n)+)"
)

def to_ansi(m):
    sig  = m.group(1)
    raw  = m.group(2)
    decls = m.group(3)
    names = [p.strip() for p in raw.split(",")]
    types = {}
    for line in decls.splitlines():
        line = line.strip().rstrip(";")
        if line:
            parts = line.rsplit(None, 1)
            if len(parts) == 2:
                types[parts[1]] = parts[0]
    ansi = ", ".join(f"{types.get(n, 'int')} {n}" for n in names)
    return f"{sig}({ansi})\n"

matches = re.findall(pattern, src)
if not matches:
    print(f"WARNING: no K&R definitions found in {path} — may already be patched or regex mismatch")
result = re.sub(pattern, to_ansi, src)
open(path, "w").write(result)
print(f"Patched {path}: {len(matches)} K&R definition(s) converted")
