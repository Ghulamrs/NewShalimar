# windows.py - 2026-12-23 - G. R. Akhtar
# Every case on a Windows machine: python tests/windows.py <package folder> [jobs]
# The package is shalimar.exe with its lib folder, and masm.exe and link.exe beside it.
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = Path(sys.argv[1]).resolve()
JOBS = int(sys.argv[2]) if len(sys.argv) > 2 else 2
OUT = Path("tests/out")
LIMIT = 60


def text(path):
    return path.read_bytes().replace(b"\r", b"") if path.exists() else b""


def run(program, *arguments):
    done = subprocess.run([str(program), *map(str, arguments)], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=LIMIT, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    return done.returncode & 0xFFFFFFFF, done.stdout.replace(b"\r", b"")


def fault(compiler, case):
    check, expected = text(case.with_suffix(".check")), case.with_suffix(".expected")
    refused = b": error: " in check or any(line.startswith(b"Error: ") for line in check.splitlines())
    status, said = run(compiler, "--check", case.as_posix())
    if status != refused or said != check:
        return "diagnostics"
    if refused or not expected.exists():
        return None

    program = OUT / ("_".join(case.with_suffix("").parts) + ".exe")
    status, said = run(compiler, case.as_posix(), "-o", program)
    if status:
        return "did not build: " + said.decode(errors="replace").strip()
    status, printed = run(program.resolve())
    return None if said + printed == text(expected) else "output, exit 0x%X" % status


def attempt(compiler, case):
    try:
        return fault(compiler, case)
    except subprocess.TimeoutExpired:
        return "ran past %d s" % LIMIT


os.chdir(ROOT)
OUT.mkdir(exist_ok=True)
cases = [case for folder in ("tests/cases", "tests/load", "examples") for case in sorted(Path(folder).glob("*.shm"))]
with ThreadPoolExecutor(JOBS) as pool:
    faults = list(pool.map(lambda case: attempt(PACKAGE / "shalimar.exe", case), cases))

# The tools beside the compiler, in a folder with a space in its name.
spaced = OUT / "a package"
shutil.copytree(PACKAGE / "lib", spaced / "lib", dirs_exist_ok=True)
for tool in ("shalimar.exe", "masm.exe", "link.exe"):
    shutil.copy(PACKAGE / tool, spaced)
cases.append(Path("examples/factorial.shm"))
faults.append(attempt(spaced.resolve() / "shalimar.exe", cases[-1]))

for case, reason in zip(cases, faults):
    if reason:
        print("FAIL %s (%s)" % (case.as_posix(), reason))
failed = sum(1 for reason in faults if reason)
print("%d passed, %d failed" % (len(cases) - failed, failed))
sys.exit(failed != 0)
