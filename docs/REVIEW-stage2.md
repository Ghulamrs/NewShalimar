# Stage 2 review: the middle and the Linux back end against the design

2026-12-23 - G. R. Akhtar

## What stage 2 had to be

`docs/DESIGN.md` section 4: Ir, IrGen, Lower and the x86_64-linux emitter;
every accepted case must print its recorded output on Linux.

## What was built

1,433 new lines of strict C++98: `Ir` (16 instructions and a listing),
`IrGen` in three files (functions and builders, expressions, statements),
`Lower` (the frame), `BackEnd`, `X64Linux`, and a driver that assembles and
links. The whole compiler is now 4,030 lines in 30 files. `runtime/` is a copy
of Six's runtime with the two additions the extensions need.

## Measured

On x86-64 Linux, against Compiler-Six with the extensions.

| Check | Result |
|---|---|
| g++ and clang, `-std=c++98 -pedantic -Wall -Wextra -Werror` | Clean |
| 113 cases: diagnostics, then for the 65 sound ones the printed output | 112 pass; `scalars` fails on one line |
| 950 mutated programs that both compilers accept, built and run by both | Same output and exit status on all 950 |
| The compiler built by g++ and by clang, assembly for the 65 sound cases | Identical |
| Every case through the compiler under AddressSanitizer and UBSan | No report |

`scalars` prints `-nan` where the record has `nan`. Six built here prints the
same `-nan`: it is this machine's C library and the stand-in I used for
RTS6x's number formatter, not the compiler.

## Against the design

| Design says | Implementation | Verdict |
|---|---|---|
| IR of blocks, temporaries assigned once, variables as slots | As designed; `--ir` lists it | Met |
| Runtime calls for arithmetic, arrays, text, printing | As designed, in Six's order of evaluation | Met |
| `Lower` lays out the frame; an emitter writes the text | As designed | Met |
| Back end writes assembly text; the platform assembles and links | Through `c++`, as Six does | Met |
| Runtime unchanged | Copied; needs RTS6x's formatter from outside, as Six does | Met, see 3 below |

## Weak points

1. **The code is naive.** Every temporary lives in the frame and every
   instruction loads and stores. The assembly for the 65 cases is 166,676
   lines against Six's 139,237, about 20% more, and frames are larger: every
   call site and literal takes slots of its own. Stage 4's optimizer is the
   answer; nothing here was timed.
2. **No source lines in the assembly, no debug information.** A failing
   program still reports its line, through the runtime's `shm_line`.
3. **The runtime cannot be built from this folder alone.** It needs
   `_gride_shortest_double.cpp` from RTS6x (`make RTS6X=<path>`). I built it
   with a stand-in; with your RTS6x the `nan` line may come out as recorded.
4. **Still one file, and no `--with`.** A program declaring a function with
   `uses <...> = name(...)` compiles but will not link. Stage 4.
5. **Only Linux was run.** The default target is x86_64-linux on every host.
6. **Real constants are written as decimal text** (`.double` with 17
   digits), not as bit patterns as Six writes them. It reads back exactly
   with the GNU assembler; MASM and TI's assembler must be checked in stage 3.

## Found on the way

- `int x : {1, 2}` (behaviour 3 of stage 1's review, which you chose to keep)
  cannot be kept: Six accepts it and then stops without a message while
  generating code, leaving no program. It is refused here, with a case.
- Mending `=` changed one recorded line: `? t = s` in `text_building` now
  prints `1`, where Six and the app's interpreter print an empty line.

## For your decision

- Whether stage 3 goes ahead: the x86_64-windows and tms6747 emitters. I can
  write both, but can assemble and run neither here; that would have to
  happen on your Windows box and with the C6747 tools.
