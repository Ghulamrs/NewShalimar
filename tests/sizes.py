# sizes.py - 2026-12-26 - G. R. Akhtar
# How much code each case makes: python3 tests/sizes.py <compiler> [--record]
# tests/sizes.txt keeps, for every case that compiles, the lines of assembly and the bytes of all its frames for
# Windows and for the C6747. A change in the code generated shows here though every program still prints what it did;
# where it is meant, --record keeps the new numbers.
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

COMPILER = str(Path(sys.argv[1]).resolve())
TESTS = Path(__file__).resolve().parent
RECORD = TESTS / "sizes.txt"
FRAMES = {"x86_64-windows": r"\.ALLOCSTACK\t(\d+)", "tms6747": r"\tMVKL?\t(\d+), A3\n(?:\tMVKH\t\d+, A3\n)?\tSUB\tB15, A3, B15"}


def measured(case):
    numbers = []
    for target, frame in FRAMES.items():
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder, "case.s")
            done = subprocess.run([COMPILER, "-S", "--target=" + target, str(case), "-o", str(path)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
            if done.returncode:
                return None
            text = path.read_text("latin1").replace("\r", "")
        numbers += [text.count("\n"), sum(map(int, re.findall(frame, text)))]
    return "%s %d %d %d %d" % ((case.stem,) + tuple(numbers))


with ThreadPoolExecutor(8) as workers:
    now = [line for line in workers.map(measured, sorted((TESTS / "cases").glob("*.shm"))) if line]
if "--record" in sys.argv:
    RECORD.write_text("# case, lines and frame bytes for Windows, lines and frame bytes for the C6747\n" + "\n".join(now) + "\n")
    print("sizes: %d cases recorded" % len(now))
    sys.exit(0)
kept = {line.split()[0]: line for line in RECORD.read_text().split("\n")[1:] if line}
new = {line.split()[0]: line for line in now}
faults = ["%s, recorded %s" % (new.get(name, name + " does not compile"), kept.get(name, "nothing").partition(" ")[2]) for name in sorted({**kept, **new}) if kept.get(name) != new.get(name)]
for fault in faults[:20]:
    print("FAIL " + fault)
print("sizes: %d cases, %d differ" % (len(now), len(faults)))
sys.exit(len(faults) != 0)
