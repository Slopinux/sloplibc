#!/usr/bin/env python3
"""Checks the public headers of sloplibc from outside.

usage: header_test.py SLOPCC   (CC, CFLAGS and BUILD come from make)

With GCC, Clang (if this computer has it) and the slopcc that slopcc.release pins:
  - each header compiles alone and included twice;
  - all headers compile together, in two orders, also after the headers whose macros are
    ordinary words (`noreturn`, `bool`, `and`), and so does each header after these.
With GCC, whose own predefined macros and type sizes are the reference:
  - the limits and the characteristics of floating types are right;
  - every function that a header declares is in the library.
"""

import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get("BUILD", ROOT / "build"))
INCLUDE = ROOT / "sloplibc" / "include"
OUT = BUILD / "test" / "headers"
WORDS = ["stdnoreturn.h", "stdalign.h", "stdbool.h", "iso646.h"]
failures = 0
checks = 0

LIMITS = {
    "SCHAR_MAX": "__SCHAR_MAX__", "SHRT_MAX": "__SHRT_MAX__", "INT_MAX": "__INT_MAX__",
    "LONG_MAX": "__LONG_MAX__", "LLONG_MAX": "__LONG_LONG_MAX__", "CHAR_BIT": "__CHAR_BIT__",
    "UCHAR_MAX": "(unsigned char)-1", "USHRT_MAX": "(unsigned short)-1", "UINT_MAX": "-1U",
    "ULONG_MAX": "-1UL", "ULLONG_MAX": "-1ULL", "SCHAR_MIN": "(-__SCHAR_MAX__ - 1)",
    "SHRT_MIN": "(-__SHRT_MAX__ - 1)", "INT_MIN": "(-__INT_MAX__ - 1)",
    "LONG_MIN": "(-__LONG_MAX__ - 1L)", "LLONG_MIN": "(-__LONG_LONG_MAX__ - 1LL)",
    "CHAR_MIN": "SCHAR_MIN", "CHAR_MAX": "SCHAR_MAX",
}
FLOATS = ["MANT_DIG", "DIG", "DECIMAL_DIG", "MIN_EXP", "MIN_10_EXP", "MAX_EXP", "MAX_10_EXP",
          "MAX", "MIN", "EPSILON"]


def check(what, command, source):
    """Compiles source with command; it must succeed without a word."""
    global failures, checks
    checks += 1
    path = OUT / "test.c"
    path.write_text(source)
    result = subprocess.run([*command, str(path)], capture_output=True, text=True, timeout=120,
                            check=False)
    text = result.stdout + result.stderr
    if result.returncode != 0 or text:
        failures += 1
        print(f"header-test: FAIL: {what}\n{text}", file=sys.stderr)


def includes(names):
    return "".join(f"#include <{name}>\n" for name in names)


def all_orders(name, command, headers):
    end = "int header_test_end;\n"
    for header in headers:
        check(f"{name}: {header} alone", command, includes([header]) + end)
        check(f"{name}: {header} twice", command, includes([header, header]) + end)
        check(f"{name}: {header} after {' '.join(WORDS)}", command,
              includes([*WORDS, header]) + end)
    check(f"{name}: all headers", command, includes(headers) + end)
    check(f"{name}: all headers in the reverse order", command, includes(headers[::-1]) + end)


def reference_values():
    """The values of limits.h, float.h and stdint.h against GCC's."""
    lines = [includes(["limits.h", "float.h", "stddef.h", "stdint.h"])]
    same = "_Static_assert({0} == {1} && _Generic({0}, __typeof__(+{1}): 1), \"{0}\");\n"
    for name, value in LIMITS.items():
        lines.append(same.format(name, value))
    for prefix in ("FLT", "DBL", "LDBL"):
        for name in FLOATS:
            lines.append(same.format(f"{prefix}_{name}", f"__{prefix}_{name}__"))
        lines.append(same.format(f"{prefix}_TRUE_MIN", f"__{prefix}_DENORM_MIN__"))
    lines.append(same.format("DECIMAL_DIG", "__DECIMAL_DIG__"))
    lines.append("_Static_assert(__builtin_types_compatible_p(wchar_t, __WCHAR_TYPE__), \"\");\n")
    lines.append("_Static_assert(_Alignof(max_align_t) == __BIGGEST_ALIGNMENT__, \"\");\n")
    return "".join(lines)


def declared(gcc, headers):
    """The name of every function that a header declares, from GCC's -aux-info."""
    source, info = OUT / "all.c", OUT / "all.info"
    source.write_text(includes(headers))
    subprocess.run([*gcc, "-aux-info", str(info), str(source)], check=True, timeout=120)
    names = set()
    for line in info.read_text().splitlines():
        place, _, prototype = line.partition("*/")
        if "/sloplibc/include/" not in place and not place.startswith("/* sloplibc/include/"):
            continue
        # The first name before a '(' that is not an attribute; a function that returns a
        # pointer to a function has it after '(*'.
        prototype = re.sub(r"__attribute__\s*\(\(.*?\)\)", "", prototype)
        found = re.search(r"(\w+)\s*\(", prototype.replace("void (*", ""))
        names.add(found.group(1))
    return sorted(names)


def main():
    slopcc = sys.argv[1]
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    headers = sorted(str(path.relative_to(INCLUDE)) for path in INCLUDE.rglob("*.h"))
    # Without the options that write a file beside the object.
    flags = [flag for flag in shlex.split(os.environ["CFLAGS"]) if flag not in ("-MMD", "-MP")]
    gcc = [*shlex.split(os.environ.get("CC", "gcc")), *flags, "-c", "-o", str(OUT / "test.o")]

    all_orders("gcc", [*gcc, "-Wpedantic", "-Wstrict-prototypes"], headers)
    if shutil.which("clang"):
        all_orders("clang", ["clang", *flags, "-Wpedantic", "-c", "-o", str(OUT / "test.o")],
                   headers)
    else:
        print("header-test: SKIP: no clang on this computer")
    all_orders("slopcc", [slopcc, "-c", f"-I{INCLUDE}", "-o", str(OUT / "test.o")], headers)
    check("gcc: the values of limits.h, float.h and stddef.h", gcc, reference_values())

    names = declared(gcc, headers)
    table = "".join(f"    (void (*)(void)){name},\n" for name in names)
    check("compile the list of all functions", [*gcc, "-Wno-cast-function-type"],
          includes(headers) + f"void (*const all[])(void) = {{\n{table}}};\n"
          "int main(void)\n{\n    return all[0] == all[1];\n}\n")
    link = subprocess.run([*shlex.split(os.environ.get("CC", "gcc")), "-static", "-no-pie",
                           "-nostdlib", "-o", str(OUT / "all"), str(OUT / "test.o"),
                           str(BUILD / "lib" / "start.o"), str(BUILD / "lib" / "libsloplibc.a")],
                          capture_output=True, text=True, timeout=120, check=False)
    if link.returncode != 0 or len(names) < 300:
        print(f"header-test: FAIL: link all {len(names)} declared functions\n{link.stderr}",
              file=sys.stderr)
        return 1
    if failures:
        print(f"header-test: FAIL ({failures} of {checks})", file=sys.stderr)
        return 1
    print(f"header-test: PASS ({len(headers)} headers, {checks} compilations, "
          f"{len(names)} functions linked)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
