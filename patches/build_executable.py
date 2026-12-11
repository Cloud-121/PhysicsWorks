#!/usr/bin/env python3
"""Build the single-file Linux executable for the PhysicsWorks patcher UI.

Produces dist/PhysicsWorksPatcher (by default): a zipapp -- a zip archive
with a `#!/usr/bin/env python3` shebang -- containing patch_ui.py,
apply_patch.py and the hunks/*.json patch definitions embedded. Run it
directly (`./dist/PhysicsWorksPatcher [stormworks64.exe]`); no installation
or other repo files are needed, though an external --patches-dir still
overrides the embedded patches. Requires python3 + tkinter on PATH (the
same requirements as running patch_ui.py), nothing else: this builder is
stdlib-only, like the rest of patches/.

Usage:
    python3 patches/build_executable.py [--output dist/PhysicsWorksPatcher]
"""
import argparse
import shutil
import sys
import tempfile
import zipapp
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_OUTPUT = HERE.parent / "dist" / "PhysicsWorksPatcher"

MAIN_PY = """\
from patch_ui import main

if __name__ == "__main__":
    raise SystemExit(main())
"""


def build(output=DEFAULT_OUTPUT) -> Path:
    """Assemble the executable at `output` and mark it executable."""
    output = Path(output)
    with tempfile.TemporaryDirectory(prefix="pw-patcher-app-") as td:
        staging = Path(td) / "app"
        staging.mkdir()
        for name in ("patch_ui.py", "apply_patch.py"):
            shutil.copy2(HERE / name, staging / name)
        shutil.copytree(HERE / "hunks", staging / "hunks")
        (staging / "__main__.py").write_text(MAIN_PY, encoding="utf-8")
        output.parent.mkdir(parents=True, exist_ok=True)
        if output.exists():
            output.unlink()
        zipapp.create_archive(staging, target=output,
                              interpreter="/usr/bin/env python3", compressed=True)
    output.chmod(0o755)
    return output


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--output", default=str(DEFAULT_OUTPUT),
                    help="executable to write (default: %(default)s)")
    args = ap.parse_args(argv)
    out = build(args.output)
    print(f"built {out} ({out.stat().st_size} bytes, executable)")
    print(f"run it with: {out} [path/to/stormworks64.exe]")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
