# NewShalimar

A compiler for the Shalimar language, in ISO C++14, on the layered design
of cppparse. `docs/SHALIMAR_LANGUAGE.md` is the guide to the
language and its library; `docs/DESIGN.md` has the design and the stages. It compiles,
links and runs programs for x86-64 Linux and for macOS on arm64; for the TMS6747 through GRIDE's
asm6x and lnk6x, run in sim6747; and for Windows x64 through GRIDE's masm and
link.

```
make RTS6X=<GRIDE>/toolchain/TI/RTS6x     shalimar.exe, lib/shmrt-<target>.a and shmrt-<target>-debug.a
make test                                 every case, and the suites for the options, debugging, the stack and code size
./shalimar.exe program.shm                compiles and links ./program
sh tools/gride-toolchain.sh <GRIDE> gride-toolchain  GRIDE's toolchain, built from its sources
TOOLCHAIN=gride-toolchain sh tests/gride.sh             the cases through it: the C6747 run, Windows linked
python tests/windows.py <package folder>                on Windows: every case built and run
python tests/interface.py <package folder> <sim6747>    on Windows: calling C and C++, for both targets
TOOLCHAIN=gride-toolchain python3 tests/interface.py . gride-toolchain/bin/sim6747      the same on Linux and macOS
```

| Option | Does |
|---|---|
| `-o <path>` | Names the program, or what `-S` or `-c` writes |
| `-S`, `-c` | Stops at the assembly text, or the object file. For a program that calls C or C++, `-S` also writes each checked bridge as `<output>.bridge<N>` with the output's ending, and names them in the first lines of the assembly; `-c` is refused |
| `--version`, `--help` | Prints the version, or the options, and stops |
| `-O0`, `-O1`, `-O2` | Not optimized, the default; smaller and faster; fastest. With `-g` or `--debug` a program is not optimized, and `arm64-darwin` compiles one way |
| `-g` | Tells a debugger the lines, functions and variables |
| `--debug` | Links the runtime that GRIDE's debugger can stop at a line |
| `--check` | Checks the program and stops |
| `--ir` | Prints the intermediate representation and stops |
| `--target=<name>` | `x86_64-linux`, `x86_64-windows`, `arm64-darwin`, `tms6747`; this machine's by default |
| `--toolchain=<dir>` | GRIDE's masm, link, asm6x, lnk6x and `lib/<target>/`, when not beside the compiler |
| `--with=<path>` | Compiles and links a C or C++ source, or links an object file or library |
| `--bridge` | Prints the C++ written between the program and the C and C++ functions it declares, and stops |
| `--runtime=<path>` | The runtime library for Linux or macOS, when not `lib/shmrt-<target>.a` beside the compiler |

The exit status is 0 for success, 1 for a program that is refused, 2 for a
bad command line or a failed build. Diagnostics go to standard output.

| Folder | Holds |
|---|---|
| `shalimar` | The command line, and what the folders share: the tree, the intermediate representation, diagnostics |
| `shalimar/parser` | Token, Lexer, Include, Parser: from the text to the tree |
| `shalimar/sema` | Library, Sema: the checks, and the C library's functions |
| `shalimar/irgen` | From the checked tree to the intermediate representation |
| `shalimar/interface` | Calling C and C++: Declarations, Bridge, Views, Foreign |
| `shalimar/optimizer` | The passes of `-O1` and `-O2`, over the intermediate representation |
| `shalimar/backend` | BackEnd, Lower: what the emitters share; and one emitter for each target, with another that uses registers for the optimized program |
| `runtime` | Compiler-Six's runtime library, in C++14 as it is there |
| `tests/cases`, `tests/load` | Each case, the diagnostics it must draw (`.check`), and what it must print (`.expected`) |
| `speed` | Twelve kernels timed at each level, and against the same programs in C |
