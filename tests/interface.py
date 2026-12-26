# interface.py - 2026-12-25 - G. R. Akhtar
# Shalimar calling C and C++: python tests/interface.py <package folder> [sim6747] [jobs]
# The package is as for windows.py, with c90, cpp11, asm6x and lnk6x beside the compiler; on Linux and macOS it is this folder
# and TOOLCHAIN names the one gride-toolchain.sh made. Everything is built for this machine and for the C6747; what
# builds is run, the C6747's in sim6747 when that is named.
#   tests/interface/refused.txt    declarations that must not compile, and what the refusal must say, on Linux and macOS where that differs
#   tests/interface/*.shm          programs: '// refused: words', or an .expected and '// with: sources'
#   examples/interface/*.shm       the guide's examples, all of them run
# Every function has a header of its own name. Where a case has none, one is written that includes the header of
# the source that it is built with: c.h or p.h where it names no source.
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = Path(sys.argv[1]).resolve()
SIMULATOR = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
JOBS = int(sys.argv[3]) if len(sys.argv) > 3 else 2
CASES = Path("tests/interface")
OUT = Path("tests/out")
HOST = {"win32": "x86_64-windows", "darwin": "arm64-darwin"}.get(sys.platform, "x86_64-linux")
TARGETS = {HOST: ".exe", "tms6747": ".out"}
TOOLCHAIN = ["--toolchain=" + os.environ["TOOLCHAIN"]] if "TOOLCHAIN" in os.environ else []
ENVIRONMENT = dict(os.environ, LC_ALL="C")


def run(*arguments):
    done = subprocess.run([str(a) for a in arguments], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          timeout=60, env=ENVIRONMENT, creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
    return done.returncode, done.stdout.decode("latin1").replace("\r", "")


def noted(case, word):
    for line in case.read_text().splitlines():
        if line.startswith("// %s: " % word):
            return line.split(": ", 1)[1]
    return ""


def words_for(target, words, on_system):
    return on_system if on_system and target in ("x86_64-linux", "arm64-darwin") else words


def give_headers(declaring, sources, written):
    bases = {Path(name).suffix: Path(name).stem + ".h" for name in ("c.c p.cpp " + sources).split()}
    for scope, name in re.findall(r"^uses <.*?> = ([\w:]*?)(\w+)\(", declaring, re.M):
        header, text = CASES / (name + ".h"), '#include "%s"\n' % bases[".cpp" if scope else ".c"]
        if header in written:
            assert header.read_text() == text, header
        elif not header.exists():
            header.write_text(text)
            written.append(header)


def fault(case, target, words):
    program = OUT / ("%s_%s_%s%s" % (case.parent.name, case.stem, target, TARGETS[target]))
    sources = ["--with=" + (case.parent / name).as_posix() for name in noted(case, "with").split()]
    status, said = run(PACKAGE / "shalimar.exe", "--target=" + target, *TOOLCHAIN, case.as_posix(), *sources, "-o", program)
    if words:
        if status == 0:
            return "compiled"
        return None if any(each in said for each in words.split("|")) else "refused, but not for that: " + said[:300]
    if status:
        return "did not build: " + said[-400:]
    if target == "tms6747" and not SIMULATOR:
        return None
    status, printed = run(program.resolve()) if target != "tms6747" else run(SIMULATOR, "--run", program)
    expected = case.with_suffix(".expected").read_text()
    said = "\n".join(line for line in said.split("\n") if not line.startswith("lnk6x: note"))
    return None if said + printed == expected else "printed: " + said + printed


def attempt(job):
    try:
        return fault(*job)
    except (OSError, subprocess.TimeoutExpired) as error:
        return str(error)


os.chdir(ROOT)
OUT.mkdir(exist_ok=True)
(OUT / "g.h").write_text("int g(int a);\n")   # beside what is built, and not the header that header_folder declares
jobs, written = [], []
for number, line in enumerate((CASES / "refused.txt").read_text().splitlines(), 1):
    if line and not line.startswith("#"):
        declaration, words, on_system = (line.split(" => ") + [""])[:3]
        if not words.endswith(".h"):
            give_headers(declaration, "", written)
        case = CASES / ("refused_%d.shm" % number)
        case.write_text(declaration + "\nfun <> = main() {\n}\n")
        written.append(case)
        jobs += [(case, target, words_for(target, words, on_system)) for target in TARGETS]
for case in sorted(CASES.glob("*.shm")) + sorted(Path("examples/interface").glob("*.shm")):
    if case not in written:
        if case.parent == CASES and case.stem != "missing_header":
            give_headers(case.read_text(), noted(case, "with"), written)
        jobs += [(case, target, words_for(target, noted(case, "refused"), noted(case, "refused on Linux and macOS"))) for target in TARGETS]
jobs = [job for job in jobs if job[2] != "-"]

with ThreadPoolExecutor(JOBS) as pool:
    faults = list(pool.map(attempt, jobs))
for (case, target, words), reason in zip(jobs, faults):
    if reason:
        print("FAIL %s for %s (%s)" % (case.as_posix(), target, reason))
for case in written:
    case.unlink()
failed = sum(1 for reason in faults if reason)
print("interface: %d passed, %d failed" % (len(jobs) - failed, failed))
sys.exit(failed != 0)
