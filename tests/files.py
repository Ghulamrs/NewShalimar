# files.py - 2026-12-26 - G. R. Akhtar
# A build leaves the user's files alone: python tests/files.py <package folder>
# The package is as for interface.py. A program that calls C is built for this machine and for the C6747 at once,
# in a folder with a trying name, where the user keeps files of the same name. They must stay as they were, nothing may be added but
# the program, no tool may say a word of a build that succeeds, and the temporary folder must be left empty - also when the build
# is refused or told to stop. What a killed build leaves there, the next one clears: that and nothing else, and never the files of a
# build still running.
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = Path(sys.argv[1]).resolve()
FOLDER = ROOT / "tests" / "out" / "users 50%PATH%x files"
TEMPORARY = ROOT / "tests" / "out" / "temporary"
TARGETS = {{"win32": "x86_64-windows", "darwin": "arm64-darwin"}.get(sys.platform, "x86_64-linux"): "prog.exe", "tms6747": "prog.out"}
TOOLCHAIN = ["--toolchain=" + os.environ["TOOLCHAIN"]] if "TOOLCHAIN" in os.environ else []
SOURCES = {
    "plain.shm": "fun <> = main() {\n  ? 42\n}\n",
    "prog.shm": "uses <int> = twice(n: int)\nfun <> = main() {\n  ? twice(21)\n}\n",
    "refused.shm": "uses <real> = halved(x: real)\nfun <> = main() {\n  ? halved(21.0)\n}\n",
    "twice.h": "int twice(int n);\n",
    "twice.c": '#include "twice.h"\nint twice(int n) { return 2 * n; }\n',
    "halved.h": "float halved(float x);\n",
}
SLOW = 3
ENDINGS = ["asm", "s", "obj", "o", "c", "cpp", "exe.lnk.cmd", "out.lnk.cmd", "map", "cmd", "lib", "exp", "ilk"] + [
    "foreign%d.%s" % (number, ending) for number in (0, 1) for ending in ("cpp", "obj", "obj.asm", "obj.s", "c", "c.out")]


def build(source, target, output, **more):
    return subprocess.Popen([str(PACKAGE / "shalimar.exe"), "--target=" + target, *TOOLCHAIN, str(FOLDER / source),
                             "--with=" + str(FOLDER / "twice.c"), "-o", str(FOLDER / output)],
                            cwd=str(FOLDER), env=dict(os.environ, TEMP=str(TEMPORARY), TMP=str(TEMPORARY), TMPDIR=str(TEMPORARY), **more),
                            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)


def working():
    return sorted(path.relative_to(TEMPORARY).as_posix() for path in TEMPORARY.glob("*/*"))


def begun(assembler):
    """A build that has written its assembly and waits for an assembler that takes SLOW seconds to fail."""
    done = build("plain.shm", "tms6747", "plain.out", SHALIMAR_AS=str(assembler))
    limit = time.time() + 30
    while not any(TEMPORARY.glob("*/program.*")) and time.time() < limit:
        time.sleep(0.05)
    return done


def stopped_builds():
    if os.name == "nt":
        assembler = TEMPORARY.parent / "slow.cmd"
        assembler.write_text('@"%s" -c "import time; time.sleep(%d)"\n@exit /b 1\n' % (sys.executable, SLOW))
    else:
        assembler = TEMPORARY.parent / "slow"
        assembler.write_text("#!/bin/sh\nsleep %d\nexit 1\n" % SLOW)
        assembler.chmod(0o755)
    running = begun(assembler)
    held = working()
    other = build("prog.shm", "tms6747", "prog.out")
    other.communicate()
    if other.returncode or not held or working() != held:
        faults.append("a build did not leave alone the working files of one still running: %s, then %s" % (held, working()))
    if os.name != "nt":
        running.send_signal(signal.SIGTERM)
        running.communicate()
        if running.returncode != -signal.SIGTERM or working():
            faults.append("a build told to stop ended with %d and left %s" % (running.returncode, working()))
        for folder in TEMPORARY.iterdir():
            shutil.rmtree(str(folder))
        running = begun(assembler)
    running.kill()
    running.communicate()
    time.sleep(SLOW + 1)
    left = [next(TEMPORARY.iterdir()) / "theirs.txt", TEMPORARY / "shalimar-1" / "program.s"]
    left[1].parent.mkdir()
    for path in left:
        path.write_text("not the compiler's\n")
    other = build("prog.shm", "tms6747", "prog.out")
    other.communicate()
    if other.returncode or working() != sorted(path.relative_to(TEMPORARY).as_posix() for path in left):
        faults.append("after a killed build the next one left %s" % working())
    for path in left:
        shutil.rmtree(str(path.parent))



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
    elif said:
        faults.append("the %s build said: %s" % (target, said[-300:]))
for target, output in TARGETS.items():
    refused = build("refused.shm", target, output.replace("prog", "refused"))
    refused.communicate()
    if refused.returncode == 0:
        faults.append("refused.shm compiled for " + target)
stopped_builds()

for name, text in sorted(files.items()):
    if not (FOLDER / name).exists():
        faults.append(name + " was deleted")
    elif (FOLDER / name).read_text() != text:
        faults.append(name + " was overwritten")
products = set(TARGETS.values())
faults += ["%s was left behind" % path.name for path in sorted(FOLDER.iterdir()) if path.name not in files and path.name not in products]
faults += ["%s was left among the temporary files" % path.name for path in sorted(TEMPORARY.iterdir())]
for reason in faults:
    print("FAIL " + reason)
print("files: %d faults" % len(faults))
sys.exit(len(faults) != 0)
