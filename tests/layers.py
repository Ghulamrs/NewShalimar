# layers.py - 2026-12-26 - G. R. Akhtar
# Which part of the compiler may include which: python3 tests/layers.py
# The table of section 30 of the design document, checked against every #include in shalimar.
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "shalimar"
PARTS = {"Source": "common", "Diag": "common", "Text": "common", "Tools": "common", "WorkFolder": "common", "Target": "common",
         "Toolchain": "common", "Types": "tree", "Ast": "tree", "Ir": "ir", "main": "driver", "Build": "driver", "Prelude": "driver"}
MAY = {"common": "", "tree": "common", "parser": "common tree", "interface": "common tree", "sema": "common tree interface", "ir": "common",
       "irgen": "common ir tree sema interface", "backend": "common ir", "driver": "common tree parser interface sema ir irgen backend"}
SHARED = {"BackEnd", "Lower", "Debug", "Dwarf", "CodeView"}   # what the emitters share; none of them includes another

SOURCES = sorted(path for path in ROOT.rglob("*") if path.suffix in (".h", ".cpp", ".inc"))
faults = []
owner = {}
for path in SOURCES:
    part = path.parent.name if path.parent != ROOT else PARTS.get(path.stem)
    if part not in MAY:
        faults.append("%s belongs to no part" % path.name)
    owner[path.name] = part
count = 0
for path in SOURCES:
    for name in re.findall(r'^#include "([^"/]+)"', path.read_text("utf-8"), re.M):
        count += 1
        part, used = owner[path.name], owner.get(name)
        if used is None:
            faults.append("%s includes %s, which is not there" % (path.name, name))
        elif used != part and used not in MAY.get(part, "").split():
            faults.append("%s, of %s, includes %s, of %s" % (path.name, part, name, used))
        elif part == used == "backend" and Path(name).stem not in SHARED:
            faults.append("%s includes the emitter %s" % (path.name, name))
for fault in faults:
    print("FAIL " + fault)
print("layers: %d includes, %d faults" % (count, len(faults)))
sys.exit(len(faults) != 0)
