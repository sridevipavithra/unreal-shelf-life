"""
Rebuild every Shelf Life asset (.blend + FBX), then render the previews.

    blender --background --factory-startup \
        --python ShelfLifeArt/Blender/Scripts/build_all.py -- ShelfLifeArt

Each build_*.py starts from an empty factory scene, so they run independently.
Prints a PASS/FAIL summary of every asset's bounds check at the end.
"""

import io
import runpy
import sys
from contextlib import redirect_stdout
from pathlib import Path

HERE = Path(__file__).resolve().parent
results = []
for script in sorted(HERE.glob("build_S*_*.py")):
    buf = io.StringIO()
    try:
        with redirect_stdout(buf):
            runpy.run_path(str(script), run_name="__main__")
        out = buf.getvalue()
        sys.stdout.write(out)
        results.append((script.stem, "PASS" if "bounds check: PASS" in out else "FAIL"))
    except Exception as exc:  # keep going so one broken asset doesn't block the rest
        sys.stdout.write(buf.getvalue())
        results.append((script.stem, f"ERROR: {exc!r}"))

runpy.run_path(str(HERE / "render_previews.py"), run_name="__main__")

print("\n==== Shelf Life asset build summary ====")
for name, status in results:
    print(f"  {status:<6} {name.replace('build_', '')}")
