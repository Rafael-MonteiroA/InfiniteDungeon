"""Generate the Companion skill catalog from the firmware definitions."""
import argparse
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / "firmware/src/Skills.cpp").read_text(encoding="utf-8")
pattern = r'\{"([^"]*)","([^"]*)",(\d+),(-?\d+),(\d+)\}'
entries = re.findall(pattern, source)
if not entries:
    raise SystemExit("Skill definitions not found")
catalog = [
    dict(id=i, name=name, description=description, level=int(level),
         prerequisite=int(prerequisite), branch=int(branch))
    for i, (name, description, level, prerequisite, branch) in enumerate(entries)
]
output = root / "companion/src/skillCatalog.json"
content = json.dumps(catalog, ensure_ascii=False, indent=2) + "\n"
parser = argparse.ArgumentParser()
parser.add_argument("--check", action="store_true")
args = parser.parse_args()
if args.check:
    if not output.exists() or output.read_text(encoding="utf-8") != content:
        raise SystemExit("Skill catalog is out of date")
else:
    output.write_text(content, encoding="utf-8")
