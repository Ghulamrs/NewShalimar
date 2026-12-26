# interface.py - 2026-12-25 - G. R. Akhtar
# Shalimar calling C and C++: python tests/interface.py <package folder> [sim6747] [jobs]
# The package is as for windows.py, with c90, cpp11, asm6x and lnk6x beside the compiler; on Linux and macOS it is this folder
# and TOOLCHAIN names the one gride-toolchain.sh made. Everything is built for this machine and for the C6747; what
# builds is run, the C6747's in sim6747 when that is named.
#   tests/interface/refused.txt    declarations that must not compile, and what the refusal must say, on Linux and macOS where that differs
#   tests/interface/*.shm          programs: '// refused: words', or an .expected and '// with: sources'
#   examples/interface/*.shm       the guide's examples, all of them run
# Then everything is built once more as GRIDE builds it, for Windows and the C6747 where their tools are found: the compiler
# writes assembly with -S, and with -S -g, and the steps after it are taken here - the assembler on the program and on each
# bridge its first lines name, c90 or cpp11 on the sources, the linker. A refusal must leave no file.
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
TOOLS = Path(os.environ["TOOLCHAIN"]).resolve() if "TOOLCHAIN" in os.environ else PACKAGE
BY_HAND = {"x86_64-windows": (".asm", ".exe", ["masm", "-t", "x64"], ["-masm=masm"]), "tms6747": (".s", ".out", ["asm6x"], [])}
WINDOWS_LIBRARIES = ["shmrt", "grtstart", "grtcompat", "grtcxx", "grtc", "grtwin", "kernel32"]
SECTIONS = ".text .const .data .bss .far .fardata .neardata .rodata .cinit .init_array .switch .cio .stack .sysmem .vm6747.eh .c6xabi.exidx .c6xabi.extab"
COMMANDS = "--rom_model\n--stack_size=0x100000\n--heap_size=0x100000\nMEMORY\n{\n    RAM : origin = 0xC0000000, length = 0x04000000\n}\nSECTIONS\n{\n%s}\n"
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


def tool(name):
    return next((path for folder in (TOOLS, TOOLS / "bin") for path in (folder / name, folder / (name + ".exe")) if path.is_file()), None)


def must(*command):
    status, said = run(*command)
    if status:
        raise OSError("%s failed: %s" % (Path(command[0]).name, said))


def linked(target, objects, program, debug):
    library = TOOLS / "lib" / target
    if target == "tms6747":
        must(tool("lnk6x"), "-mv6740", "--abi=eabi", "-i", library, OUT / "by_hand.cmd", *objects, "-l", "shmrt6x.lib", "-l", "rts6x.lib",
             "-m", program.with_suffix(".map"), "-o", program)
        return run(SIMULATOR, "--run", program) if SIMULATOR else None
    must(tool("link"), "/nologo", "/subsystem:console", *(["/debug", "/incremental:no"] if debug else []), "/stack:8388608", "/out:%s" % program,
         *objects, *[library / (name + ".lib") for name in WINDOWS_LIBRARIES])
    return run(program.resolve()) if HOST == target else None


def by_hand(case, target, words, debug):
    """The compiler stops at the assembly; what GRIDE does with it is done here."""
    ending, product, assembler, syntax = BY_HAND[target]
    stem = OUT / ("%s_%s_%s_S%s" % (case.parent.name, case.stem, target, "g" if debug else ""))
    for old in OUT.glob(stem.name + ".*"):
        old.unlink()
    assembly = stem.with_suffix(ending)
    status, said = run(PACKAGE / "shalimar.exe", "-S", *debug, "--target=" + target, *TOOLCHAIN, case.as_posix(), "-o", assembly)
    left = sorted(path.name for path in OUT.glob(stem.name + ".*"))
    if status:
        if left or not words:
            return "-S failed, and left %s: %s" % (left, said[-400:])
        if re.search(r"foreign\d+\.cpp:\d+:\d+: error: ", said):
            return "refused in a file of the compiler's own, not at the declaration: " + said[:300]
        return None if any(each in said for each in words.split("|")) else "refused by -S, but not for that: " + said[:300]
    sources = [assembly] + [OUT / line.split()[-1] for line in assembly.read_text("latin1").splitlines()[:99] if line.startswith("; bridge ")]
    for number, name in enumerate(noted(case, "with").split()):
        sources.append(stem.with_suffix(".with%d%s" % (number, ending)))
        must(tool("cpp11" if name.endswith(".cpp") else "c90"), "-S", "-nologo", *(debug and ["-O0", "-g"] or ["-O2"]), "-arch", target, *syntax,
             "-I" + case.parent.as_posix(), case.parent / name, "-o", sources[-1])
    for source in sources:
        must(tool(assembler[0]), *assembler[1:], source, "-o", source.with_suffix(".obj"))
    try:
        ran = linked(target, [source.with_suffix(".obj") for source in sources], stem.with_suffix(product), debug)
    except OSError as refusal:
        return None if words and any(each in str(refusal) for each in words.split("|")) else str(refusal)[-400:]
    if words:
        return "compiled, and linked by hand"
    return None if ran is None or said + ran[1] == case.with_suffix(".expected").read_text() else "built by hand, it printed: " + said + ran[1]


def fault(case, target, words, way=None):
    if way is not None:
        return by_hand(case, target, words, way)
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
        return str(error)[-400:]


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
(OUT / "by_hand.cmd").write_text(COMMANDS % "".join("    %s > RAM\n" % name for name in SECTIONS.split()))
cases = {case: words for case, built_for, words in jobs if built_for == "tms6747"}
for target in sorted(BY_HAND):
    if all(tool(name) for name in ("cpp11", "c90", BY_HAND[target][2][0], "link" if target == "x86_64-windows" else "lnk6x")):
        jobs += [(case, target, words, way) for case, words in cases.items() for way in ([], ["-g"])[:1 if words else 2]]

with ThreadPoolExecutor(JOBS) as pool:
    faults = list(pool.map(attempt, jobs))
for job, reason in zip(jobs, faults):
    if reason:
        print("FAIL %s for %s%s (%s)" % (job[0].as_posix(), job[1], " by hand" if len(job) > 3 else "", reason))
for case in written:
    case.unlink()
failed = sum(1 for reason in faults if reason)
print("interface: %d passed, %d failed" % (len(jobs) - failed, failed))
sys.exit(failed != 0)
