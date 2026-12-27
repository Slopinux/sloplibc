#!/usr/bin/env python3
"""Run recipe/build.sh.in on the build machine, as `spam build` runs it on Slopinux.

run-recipe.py OUT COMPILER --sources FILE... --files PLACE...

The script gets only the SOURCES, laid out as in the release's archive, and COMPILER, the payload
of the package slopcc-bootstrap. slopsh runs it, from the test image in the SDK. It must write
exactly the FILES, which are then in OUT/tree. SPAM's sandbox gives the script the paths /build and
/deps; here they are directories in OUT, so the script is a copy with other paths.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

COMPONENT = "sloplibc"


def from_image(image, wanted):
    """One file of an uncompressed cpio archive (newc)."""
    data = image.read_bytes()
    at = 0
    while data[at:at + 6] == b"070701":
        field = [int(data[at + 6 + 8 * i:at + 14 + 8 * i], 16) for i in range(13)]
        size, length = field[6], field[11]
        name = data[at + 110:at + 110 + length - 1].decode()
        start = (at + 110 + length + 3) & ~3
        if name.removeprefix("./").lstrip("/") == wanted:
            return data[start:start + size]
        at = (start + size + 3) & ~3
    raise SystemExit(f"run-recipe.py: {image} has no {wanted}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out", type=Path)
    parser.add_argument("compiler", type=Path)
    parser.add_argument("--sources", nargs="+", required=True)
    parser.add_argument("--files", nargs="+", required=True)
    args = parser.parse_args()
    out = args.out.resolve()
    if out.exists():
        shutil.rmtree(out)
    for name in args.sources:
        # As release.py source: what is in another directory goes into sloplibc/ itself.
        inside = name if name.startswith(f"{COMPONENT}/") else f"{COMPONENT}/{Path(name).name}"
        place = out / "build/src" / inside
        place.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(name, place)
    slopsh = out / "slopsh"
    slopsh.write_bytes(from_image(Path("sdk/image/base.cpio"), "bin/slopsh"))
    slopsh.chmod(0o755)
    (out / "deps").mkdir()
    (out / "deps/slopcc-bootstrap").symlink_to(args.compiler.resolve())
    text = Path("recipe/build.sh.in").read_text()
    for path in ("/build", "/deps"):
        if text.count(f"={path}/") + text.count(f" {path}/") != text.count(f"{path}/"):
            raise SystemExit(f"run-recipe.py: cannot replace {path}/ in recipe/build.sh.in")
        text = text.replace(f"={path}/", f"={out}{path}/").replace(f" {path}/", f" {out}{path}/")
    script = out / "build.sh"
    script.write_text(text)
    result = subprocess.run([slopsh, script], cwd=out, stdin=subprocess.DEVNULL, check=False,
                            env={"PATH": "/usr/bin:/bin", "DESTDIR": str(out / "tree")})
    if result.returncode:
        raise SystemExit(f"run-recipe.py: the recipe failed with status {result.returncode}")
    tree = out / "tree"
    # A link, and a directory with nothing in it, count as files that nobody asked for.
    made = sorted(p.relative_to(tree).as_posix() for p in tree.rglob("*")
                  if p.is_symlink() or not p.is_dir() or not any(p.iterdir()))
    if made != sorted(args.files):
        raise SystemExit("run-recipe.py: not the files of the package: "
                         f"{sorted(set(made) ^ set(args.files))}")


if __name__ == "__main__":
    sys.exit(main())
