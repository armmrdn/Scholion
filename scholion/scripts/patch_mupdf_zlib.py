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
    sentinel = "/* Scholion CI patch: undef fdopen on Apple */"
    if sentinel not in src_h:
        # zutil.h defines fdopen(fd,mode) as NULL for old Macintosh targets.
        # On macOS 15 / Xcode 16, TARGET_OS_MAC is set by the SDK so this macro
        # fires, then _stdio.h tries to declare FILE *fdopen(...) and the
        # preprocessor substitutes NULL -> parse error. Appending an #undef
        # after all existing content avoids touching any indented blocks.
        patch_h = (
            "\n" + sentinel + "\n"
            "#ifdef __APPLE__\n"
            "#  undef fdopen\n"
            "#endif\n"
        )
        open(path_h, "w").write(src_h + patch_h)
        print(f"Patched {path_h}: appended fdopen undef for Apple targets")
    else:
        print(f"{path_h}: already patched, skipping")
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
