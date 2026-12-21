"""Embed the tested calibration analyzer in the single-file ESP32 UI."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
page = root / "src/page.h"
source = page.read_text()
start, end = "// BEGIN ANALYZER\n", "// END ANALYZER"
before, after = source.split(start)
_, after = after.split(end)
result = before + start + (root / "scripts/valve-analysis.js").read_text().rstrip() + "\n" + end + after
if "--check" in sys.argv:
    if result != source:
        sys.exit("Run python3 scripts/sync_analysis.py")
else:
    page.write_text(result)
