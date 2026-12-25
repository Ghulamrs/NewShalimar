# NewShalimar

A compiler for the Shalimar language, in ISO C++14, on the layered design
of cppparse. `docs/SHALIMAR_LANGUAGE.md` is the guide to the
language and its library; `docs/DESIGN.md` has the design and the stages. It compiles,
links and runs programs for x86-64 Linux; for the TMS6747 through GRIDE's
asm6x and lnk6x, run in sim6747; and for Windows x64 through GRIDE's masm and
link.

```
make RTS6X=<GRIDE>/toolchain/TI/RTS6x     shalimar.exe and lib/shmrt-x86_64-linux.a
make test                                 every case: its diagnostics, then its output
./shalimar.exe program.shm                compiles and links ./program
sh tools/gride-toolchain.sh <GRIDE> gride-toolchain  GRIDE's toolchain, built from its sources
TOOLCHAIN=gride-toolchain sh tests/gride.sh             the cases through it: the C6747 run, Windows linked
python tests/windows.py <package folder>                on Windows: every case built and run
python tests/interface.py <package folder> <sim6747>    on Windows: calling C and C++, for both targets
TOOLCHAIN=gride-toolchain python3 tests/interface.py . gride-toolchain/bin/sim6747      the same on Linux
```

| Option | Does |
|---|---|
| `-o <path>` | Names the program, or with `-S` the assembly |
| `-S` | Stops at the assembly text |
| `--check` | Checks the program and stops |
| `--ir` | Prints the intermediate representation and stops |
| `--target=<name>` | `x86_64-linux`, `x86_64-windows`, `tms6747`; this machine's by default |
| `--toolchain=<dir>` | GRIDE's masm, link, asm6x, lnk6x and `lib/<target>/`, when not beside the compiler |
| `--with=<path>` | Compiles and links a C or C++ source, or links an object file or library |
| `--bridge` | Prints the C++ written between the program and the C and C++ functions it declares, and stops |
| `--runtime=<path>` | The Linux runtime library, when not `lib/shmrt-x86_64-linux.a` beside the compiler |

The exit status is 0 for success, 1 for a program that is refused, 2 for a
bad command line or a failed build. Diagnostics go to standard output.

| Folder | Holds |
|---|---|
| `shalimar/common` | Source, diagnostics, numbers as text, the toolchain's programs |
| `shalimar` | Ir: the intermediate representation |
| `shalimar/frontend` | Parser |
| `shalimar/frontend/lexer` | Token, Lexer, Include |
| `shalimar/frontend/ast` | Types, Ast |
| `shalimar/frontend/sema` | Library, Sema |
| `shalimar/interface` | Calling C and C++: Declarations, Bridge, Views, Foreign |
| `shalimar/irgen` | From the checked tree to the IR |
| `shalimar/backend` | BackEnd, Lower: what the emitters share; and one emitter for each target |
| `shalimar/driver` | The command line |
| `runtime` | Compiler-Six's runtime library, in C++14 as it is there |
| `tests/cases`, `tests/load` | Each case, the diagnostics it must draw (`.check`), and what it must print (`.expected`) |
