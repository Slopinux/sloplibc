#!/usr/bin/env python3
"""scripts/run-recipe.py must take a recipe that makes exactly the files of the package, and refuse
one that makes something else. The recipes here compile nothing."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
WORK = Path(os.environ["BUILD"]).resolve() / "test/run-recipe"
GOOD = 'mkdir -p "$DESTDIR/lib"\ncp /build/src/sloplibc/LICENSE "$DESTDIR/lib/a"\n'
# What is added to the good recipe, and what the message must name.
REFUSED = {
    "a file too many": (': > "$DESTDIR/lib/b"', "lib/b"),
    "a link to a directory": ('/bin/ln -s lib "$DESTDIR/other"', "other"),
    "a link to nothing": ('/bin/ln -s nothing "$DESTDIR/lib/b"', "lib/b"),
    "an empty directory": ('mkdir "$DESTDIR/lib/c"', "lib/c"),
    "a missing file": ('rm "$DESTDIR/lib/a"', "lib/a"),
    "a failure": ("exit 3", "status 3"),
}


def run(script):
    shutil.rmtree(WORK, ignore_errors=True)
    (WORK / "recipe").mkdir(parents=True)
    (WORK / "sdk").symlink_to(ROOT / "sdk")
    shutil.copy(ROOT / "LICENSE", WORK)
    (WORK / "recipe/build.sh.in").write_text("set -eu\n" + script)
    result = subprocess.run(
        [sys.executable, "-B", ROOT / "scripts/run-recipe.py", "out", "recipe",
         "--sources", "LICENSE", "--files", "lib/a"],
        cwd=WORK, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return result.returncode, result.stdout


def main():
    status, output = run(GOOD)
    if status or (WORK / "out/tree/lib/a").read_bytes() != (ROOT / "LICENSE").read_bytes():
        raise SystemExit(f"run-recipe-test: FAIL: the good recipe: {output}")
    for name, (added, message) in REFUSED.items():
        status, output = run(GOOD + added + "\n")
        if not status or "run-recipe.py: " not in output or message not in output:
            raise SystemExit(f"run-recipe-test: FAIL: {name}: status {status}: {output}")
    print(f"run-recipe-test: PASS ({len(REFUSED) + 1} recipes)")


if __name__ == "__main__":
    main()
