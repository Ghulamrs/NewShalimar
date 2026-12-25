# Stage 3 review: the Windows and TMS6747 back ends against the design

2026-12-23 - G. R. Akhtar

## What stage 3 had to be

`docs/DESIGN.md` section 4: the x86_64-windows and tms6747 emitters; every
accepted case must print its recorded output on Windows, and on the C6747.

## What was built

`X64Windows` (MASM, the Windows x64 convention) and `Tms6747` (TI's syntax,
the C6000 EABI), 547 lines; an address kind in the IR, because an address is
32 bits on the C6747 and 64 on the others; a driver that runs ml64 and link
on a Windows host; `tests/tms6747.sh`. The compiler is 4,646 lines in 32 files.

## How it was tested

With GRIDE's own tools, built from its repository (54ae740) for x86-64 Linux:
cpp11, masm, link, asm6x, lnk6x, sim6747, vm6747. The Shalimar runtime for the
C6747 is this project's `runtime/`, compiled by cpp11 as Six's Makefile does.

| Check | Result |
|---|---|
| g++ and clang, `-std=c++98 -pedantic -Wall -Wextra -Werror` | Clean |
| x86-64 Linux, with GRIDE's RTS6x number formatter | 113 of 113; the `nan` line of stage 2 is gone |
| tms6747: the 64 cases the C6747 accepts, run in vm6747 | 64 of 64 print their recorded output |
| tms6747: the same 64 through asm6x | All assemble |
| x86_64-windows: the 65 sound cases through masm | All assemble |

## Against the design

| Design says | Implementation | Verdict |
|---|---|---|
| An emitter a target, working from the frame | Three, each one file | Met |
| Assembly text on all three | Met | Met |
| Exit test on the C6747 | Met in vm6747 | Met, see 2 below |
| Exit test on Windows | Assembled only | **Not met** |

## Since this review was first written (same day)

The loop was closed through GRIDE's toolchain, built from its sources by
`tools/gride-toolchain.sh`, and `tests/gate.sh` now runs all of it:

| Check | Result |
|---|---|
| x86-64 Linux: 119 cases, 14 examples, a C function linked with `--with` | 135 of 135 |
| tms6747 through asm6x, lnk6x and sim6747 | 81 run and print their recorded output; 44 are refused by the compiler (43 with errors, and `filing`) |
| x86_64-windows through masm and link | 83 link |
| The compiler built for Windows by cpp11, masm and link | Builds: `build/windows/shalimar.exe` |

Weak points 2 and 3 below are mended: the C6747 programs go through lnk6x and
run in sim6747, and `shalimar --target=tms6747` builds the image itself. Also
built since: `include`, `--with`, the C6747's own names for round and trunc.

What remains open:

- **No Windows program has run.** They link, and so does the compiler's own
  Windows build; nothing here can execute them. wine was tried and does not
  start in this workspace.
- **The C6747's stack is set to a megabyte.** At lnk6x's sixteen kilobytes six
  cases overflowed it, because a frame holds every temporary. The optimizer
  is the real answer.
- **vm6747 passed those six cases**, so it does not catch a stack overflow
  that sim6747 does.

## Weak points

1. **Windows has not run.** No program has been linked or executed: that
   takes the runtime as a Windows library and a Windows machine, and I have
   neither here. The calling convention and the frame are untested beyond
   what masm can say, which is syntax.
2. **On the C6747 only vm6747 ran the programs.** Not lnk6x, not sim6747:
   linking an image needs rts6x.lib built, which GRIDE's solution does and I
   did not. vm6747 is what Six's own C6747 test uses.
3. **`shalimar --target=tms6747` stops at `-S`.** Six goes on to asm6x and
   lnk6x itself; here that is left to the caller.
4. **The three emitters repeat one another.** The two x86-64 ones differ in
   syntax and convention and share no code. It reads plainly; it is three
   places to change.
5. **Filing is refused on the C6747**, as decided, so `filing` is among the 43
   cases not run there; the other 42 are programs with errors.
6. **The C6747 code is long**: every address is built with MVKL, MVKH and ADD.

## Found on the way

- Six's own C6747 output is wrong for one program I tried: `v[1] : f(g, r)`,
  where `r` is passed by reference, stores 0 and prints `0 4.5 hi`; this
  compiler and Six on Linux print `6 4.5 hi`. I did not look into why.
- vm6747 does not look in sub-folders: the runtime's wrappers must lie beside
  its other files, or `strlen` and its like come out undefined.

## For your decision

- Windows: whether to wait for a Windows machine to run the cases, or first
  build the runtime as a Windows library with GRIDE's cpp11 and link here.
- The C6747: whether running in vm6747 is enough, or lnk6x and sim6747 are
  wanted as well.
- Then stage 4: the optimizer, `include`, the search of other files, `--with`.
