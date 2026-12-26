# debug.py - 2026-12-26 - G. R. Akhtar
# What -g tells a debugger, and what --debug lets GRIDE's do: python tests/debug.py <compiler> [toolchain folder]
# tests/debug/main.shm is stopped at three lines under each debugger found here - lldb, gdb, cdb, GRIDE's
# gride-dbg beside the toolchain's programs, and sim6747 for the C6747 - and its variables are read there.
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

COMPILER = str(Path(sys.argv[1]).resolve())
TOOLCHAIN = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
SOURCES = Path(__file__).resolve().parent / "debug"
CDB = Path("C:/Program Files (x86)/Windows Kits/10/Debuggers/x64/cdb.exe")
WINDOWS = sys.platform == "win32"
faults = []
checks = 0

# The lines stopped at, and what is read at each.
STOPS = {"main.shm:9": ("n", "k", "t", "x", "v[0]"), "main.shm:23": ("m", "w[2]", "s[0]", "g", "grid[1][2]"), "far.shm:4": ("a", "c", "h")}
VALUES = {"n": 1, "k": 2, "t": 2, "x": 1.5, "v[0]": 1.5, "m": 2, "w[2]": 6, "s[0]": 97, "g": 4, "grid[1][2]": 7.5, "a": 2, "c": 65, "h": 9}


def expect(what, holds):
    global checks
    checks += 1
    if not holds:
        faults.append(what)


def tool(folder, name):
    for path in (folder / name, folder / "bin" / name, folder / (name + ".exe"), folder / "bin" / (name + ".exe")):
        if path.is_file():
            return str(path)
    return None


def build(folder, target, ending, *more):
    program = str(Path(folder, "program" + ending))
    options = ["--toolchain=" + str(TOOLCHAIN)] if TOOLCHAIN else []
    done = subprocess.run([COMPILER, "-g", *more, *options, *target, str(SOURCES / "main.shm"), "-o", program], stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=120)
    expect("a program with -g is built %s: %s" % (target, done.stderr.decode("latin1")), done.returncode == 0)
    return program


def session(command, lines):
    done = subprocess.run(command, input="\n".join(lines).encode() + b"\n", stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
    return done.stdout.decode("latin1").replace("\r", "")


# An array is a structure to the debuggers that read C.
def in_c(name):
    return re.sub(r"\[", "->data[", name)


def number(text):
    text = text.replace("0n", "")   # how cdb marks a decimal
    found = re.search(r"\b0x([0-9a-f]+)", text)
    if found:
        return int(found.group(1), 16)
    found = re.search(r"'(.)'\s*$", text)
    if found and not re.search(r"\d+ '", text):
        return ord(found.group(1))
    found = re.search(r"-?\d+(\.\d+)?", text)
    return float(found.group()) if found else None


# 'answers' is a pattern for what is written for each value asked, in the order of STOPS.
def verify(name, said, answers):
    asked = [variable for variables in STOPS.values() for variable in variables]
    given = [number(answer) for answer in re.findall(answers, said, re.M)]
    expect("%s reads %s: %s\n%s" % (name, asked, given, said), given == [VALUES[variable] for variable in asked])
    expect("%s names the callers: %s" % (name, said), re.search(r"twice.*\n.*(main).*main\.shm:20|twice.*\n.*main\.shm @ 20", said) is not None)


def gdb_like(program, name, command, spelling):
    lines = ["break " + stop for stop in STOPS] + ["run"]
    for i, variables in enumerate(STOPS.values()):
        lines += (["bt"] if i == 0 else []) + ["print " + spelling(variable) for variable in variables] + ["continue"]
    verify(name, session(command + [program], lines + ["quit"]), r"^(?:\(gdb\) )*\$\d+ = (.*)$")


def lldb(program):
    lines = ["breakpoint set -f %s -l %s" % tuple(stop.split(":")) for stop in STOPS] + ["run"]
    for i, variables in enumerate(STOPS.values()):
        lines += (["bt"] if i == 0 else []) + ["p " + in_c(variable) for variable in variables] + ["continue"]
    asked = [word for line in lines for word in ("-o", line)]   # on its input the program would take them
    verify("lldb", session(["lldb", "--no-use-colors", "-b", *asked, program], []), r"^\((?:int|double|char|unsigned char)\) (.*)$")


def windows(program, name, command, reference):
    lines = [".lines -e"] + ["bp `%s`" % stop for stop in STOPS] + ["g"]
    for i, variables in enumerate(STOPS.values()):
        lines += (["k"] if i == 0 else []) + ["?? " + (reference if variable == "k" else in_c(variable)) for variable in variables] + ["g"]
    verify(name, session(command + [program], lines + ["q"]), r"^(?:\d:\d+> )*((?:int|double|unsigned char|real|char) .*)$")


# The conversation GRIDE has with a program on its standard input and error: stop in twice(), leave it, take one line.
def stepped(name, command):
    lines, told = b"b 0 9\nc\nw\no\nn\nc\n", ["ready", "stop 0 9 2", "at 0 9 2", "stop 0 22 1", "stop 0 23 1", "exit 0"]
    for asked, input, expected in (("1", lines, ["file 0 main.shm", "file 1 far.shm"] + told), ("0", b"", [])):
        done = subprocess.run(command, input=input, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=120, env=dict(os.environ, SHM_DEBUG=asked))
        said = re.findall(r"^#(.*?)\r?$", done.stderr.decode("latin1"), re.M)
        expect("%s with SHM_DEBUG=%s says %s" % (name, asked, said), said == expected and done.stdout.split()[-3:] == [b"2", b"A", b"9"])


def assembly():
    for target, line, variable in (("x86_64-linux", ".loc\t2 5 0", "shmd_type_real1"), ("arm64-darwin", ".loc\t2 5 0", "shmd_type_real1"),
                                   ("x86_64-windows", ".LINE\t5, 2", "SECTIONREL shm_globals+16"),
                                   ("tms6747", 'file "main.shm",line 5,', 'DW_AT_name("grid"), DW_AT_type("real[][]")')):
        with tempfile.TemporaryDirectory() as folder:
            texts = []
            for options in ([], ["-g"]):
                path = Path(folder, "program.s")
                subprocess.run([COMPILER, *options, "-S", "--target=" + target, str(SOURCES / "main.shm"), "-o", str(path)], timeout=60)
                texts.append(path.read_text("latin1"))
            expect("-g and only -g tells of lines for " + target, line in texts[1] and line not in texts[0])
            expect("-g and only -g tells of variables for " + target, variable in texts[1] and variable not in texts[0])


assembly()
with tempfile.TemporaryDirectory() as folder:
    if not WINDOWS or TOOLCHAIN:
        program = build(folder, [], ".exe")
        if WINDOWS:
            if CDB.is_file():
                windows(program, "cdb", [str(CDB)], "*k")
            if tool(TOOLCHAIN, "gride-dbg"):
                windows(program, "gride-dbg", [tool(TOOLCHAIN, "gride-dbg")], "k")
        elif shutil.which("lldb"):
            lldb(program)
        elif shutil.which("gdb"):
            gdb_like(program, "gdb", ["gdb", "-q", "-nx", "-ex", "set width 0"], in_c)
        stepped("the program", [build(folder, [], ".exe", "--debug")])
    if TOOLCHAIN and tool(TOOLCHAIN, "sim6747"):
        program = build(folder, ["--target=tms6747"], ".out")
        gdb_like(program, "sim6747", [tool(TOOLCHAIN, "sim6747"), "--run", "--debug"], str)
        program = build(folder, ["--target=tms6747"], ".out", "--debug")
        stepped("the C6747's program", [tool(TOOLCHAIN, "sim6747"), "--run", program])
for fault in faults:
    print("FAIL " + fault)
print("debug: %d checks, %d faults" % (checks, len(faults)))
sys.exit(len(faults) != 0)
