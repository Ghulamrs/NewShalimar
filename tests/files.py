# files.py - 2026-12-26 - G. R. Akhtar
# A build leaves the user's files alone: python tests/files.py <package folder>
# The package is as for interface.py. A program that calls C is built for this machine and for the C6747 at once,
# in a folder with a trying name, where the user keeps files of the same name. They must stay as they were, nothing may be added but
# the program and the linker's map, and the temporary folder must be left empty - also when the build is refused.
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = Path(sys.argv[1]).resolve()
FOLDER = ROOT / "tests" / "out" / "users 50%PATH%x files"
TEMPORARY = ROOT / "tests" / "out" / "temporary"
TARGETS = {{"win32": "x86_64-windows", "darwin": "arm64-darwin"}.get(sys.platform, "x86_64-linux"): "prog.exe", "tms6747": "prog.out"}
TOOLCHAIN = ["--toolchain=" + os.environ["TOOLCHAIN"]] if "TOOLCHAIN" in os.environ else []
SOURCES = {
    "prog.shm": "uses <int> = twice(n: int)\nfun <> = main() {\n  ? twice(21)\n}\n",
    "refused.shm": "uses <real> = halved(x: real)\nfun <> = main() {\n  ? halved(21.0)\n}\n",
    "twice.h": "int twice(int n);\n",
    "twice.c": '#include "twice.h"\nint twice(int n) { return 2 * n; }\n',
    "halved.h": "float halved(float x);\n",
}
ENDINGS = ["asm", "s", "obj", "o", "c", "cpp", "exe.lnk.cmd", "out.lnk.cmd"] + [
    "foreign%d.%s" % (number, ending) for number in (0, 1) for ending in ("cpp", "obj", "obj.asm", "obj.s", "c", "c.out")]


def build(source, target, output):
    return subprocess.Popen([str(PACKAGE / "shalimar.exe"), "--target=" + target, *TOOLCHAIN, str(FOLDER / source),
                             "--with=" + str(FOLDER / "twice.c"), "-o", str(FOLDER / output)],
                            cwd=str(FOLDER), env=dict(os.environ, TEMP=str(TEMPORARY), TMP=str(TEMPORARY), TMPDIR=str(TEMPORARY)),
                            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)


for folder in (FOLDER, TEMPORARY):
    shutil.rmtree(str(folder), ignore_errors=True)
    folder.mkdir(parents=True)
files = dict(SOURCES)
files.update(("%s.%s" % (stem, ending), "the user's %s.%s\n" % (stem, ending)) for stem in ("prog", "refused") for ending in ENDINGS)
for name, text in files.items():
    (FOLDER / name).write_text(text)

faults = []
builds = [(target, output, build("prog.shm", target, output)) for target, output in TARGETS.items()]
for target, output, done in builds:
    said = done.communicate()[0].decode("latin1")
    if done.returncode:
        faults.append("%s did not build: %s" % (target, said[-300:]))
for target, output in TARGETS.items():
    refused = build("refused.shm", target, output.replace("prog", "refused"))
    refused.communicate()
    if refused.returncode == 0:
        faults.append("refused.shm compiled for " + target)

for name, text in sorted(files.items()):
    if not (FOLDER / name).exists():
        faults.append(name + " was deleted")
    elif (FOLDER / name).read_text() != text:
        faults.append(name + " was overwritten")
products = set(TARGETS.values()) | {"prog.map", "refused.map"}
faults += ["%s was left behind" % path.name for path in sorted(FOLDER.iterdir()) if path.name not in files and path.name not in products]
faults += ["%s was left among the temporary files" % path.name for path in sorted(TEMPORARY.iterdir())]
for reason in faults:
    print("FAIL " + reason)
print("files: %d faults" % len(faults))
sys.exit(len(faults) != 0)
