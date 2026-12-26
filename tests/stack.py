# stack.py - 2026-12-26 - G. R. Akhtar
# A program knows the stack it has, not the one it was meant to have: python tests/stack.py <compiler> [toolchain folder]
# One deep program is run with room enough and with too little, as the system's limit sets it on Linux and macOS
# and as the linker is told on Windows and for the C6747. It must stop with a message and never crash.
import subprocess
import sys
import tempfile
from pathlib import Path

COMPILER = str(Path(sys.argv[1]).resolve())
TOOLCHAIN = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
WINDOWS = sys.platform == "win32"
DEEP = ("fun <int> = down(n: int) {\n" + "".join("  real a%d : %d\n" % (i, i) for i in range(300)) +
        "  if n > 0 { return down(n - 1) + 1 }\n  return 0\n}\nfun <> = main() {\n  ? down(100)\n}\n")
FULL = "Error: line 302: Stack full in 'down' - too many calls deep for what each holds"
COMMANDS = "--rom_model\n--stack_size=%d\n--heap_size=0x100000\nMEMORY { RAM : origin = 0xC0000000, length = 0x04000000 }\nSECTIONS {\n%s}\n"
SECTIONS = ".text .const .data .bss .far .fardata .neardata .rodata .cinit .init_array .switch .cio .stack .sysmem"
faults = []
checks = 0


def ran(command, **more):
    return subprocess.run(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120, **more)


def must(command):
    done = ran(command)
    if done.returncode:
        sys.exit("stack: %s\n%s" % (command, done.stdout.decode("latin1")))


def expect(room, done):
    global checks
    checks += 1
    said = done.stdout.decode("latin1").strip()
    if said != ("100" if room >= 0x80000 else FULL):
        faults.append("with %d bytes: status %d, %s" % (room, done.returncode, said))


def tool(name):
    return next(str(path) for folder in (TOOLCHAIN, TOOLCHAIN / "bin") for path in (folder / name, folder / (name + ".exe")) if path.is_file())


def system(folder):
    import resource
    must([COMPILER, str(folder / "a.shm"), "-o", str(folder / "a")])
    hard = resource.getrlimit(resource.RLIMIT_STACK)[1]
    for room in (0x80000, 0x32000, 0x19000):
        expect(room, ran([str(folder / "a")], preexec_fn=lambda: resource.setrlimit(resource.RLIMIT_STACK, (room, hard))))


def windows(folder):
    library = TOOLCHAIN / "lib" / "x86_64-windows"
    must([COMPILER, "-c", "--target=x86_64-windows", "--toolchain=" + str(TOOLCHAIN), str(folder / "a.shm"), "-o", str(folder / "a.obj")])
    for room in (0x80000, 0x30000):
        must([tool("link"), "/nologo", "/subsystem:console", "/stack:%d" % room, "/out:" + str(folder / "a.exe"), str(folder / "a.obj")] +
             [str(library / (name + ".lib")) for name in ("shmrt", "grtstart", "grtcompat", "grtcxx", "grtc", "grtwin", "kernel32")])
        if WINDOWS:
            expect(room, ran([str(folder / "a.exe")]))


def tms6747(folder):
    must([COMPILER, "-c", "--target=tms6747", "--toolchain=" + str(TOOLCHAIN), str(folder / "a.shm"), "-o", str(folder / "a6.obj")])
    for room in (0x80000, 0x8000):
        (folder / "a.cmd").write_text(COMMANDS % (room, "".join("    %s > RAM\n" % name for name in SECTIONS.split())))
        must([tool("lnk6x"), "-mv6740", "--abi=eabi", "-i", str(TOOLCHAIN / "lib" / "tms6747"), str(folder / "a.cmd"), str(folder / "a6.obj"),
              "-l", "shmrt6x.lib", "-l", "rts6x.lib", "-o", str(folder / "a.out")])
        expect(room, ran([tool("sim6747"), "--run", str(folder / "a.out")]))


with tempfile.TemporaryDirectory() as name:
    place = Path(name)
    (place / "a.shm").write_text(DEEP)
    if not WINDOWS:
        system(place)
    if TOOLCHAIN:
        windows(place)
        if any((folder / ("sim6747" + ending)).is_file() for folder in (TOOLCHAIN, TOOLCHAIN / "bin") for ending in ("", ".exe")):
            tms6747(place)
for fault in faults:
    print("FAIL " + fault)
print("stack: %d checks, %d faults" % (checks, len(faults)))
sys.exit(len(faults) != 0)
