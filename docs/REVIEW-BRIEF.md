# Review brief: the Shalimar language implementation

2026-12-24 - G. R. Akhtar

For an independent review of NewShalimar as it stands on `master`: the compiler, its runtime, its
tests, and the guide that describes the language. Judge the whole implementation, not only the
latest changes. Nothing in this brief is a verdict; where it says a thing passes, run it.

## What to judge

1. **Correctness.** Does a program do what [the guide](SHALIMAR_LANGUAGE.md) says, on each target? A
   wrong answer without a message is the worst fault, then a crash, then a wrong or missing message.
2. **Design against implementation.** Does the code keep to [the design](DESIGN.md): its modules, the
   IR as the only thing front and back share, one emitter for each target?
3. **The language itself.** Rules that contradict each other, surprise, or are left unsaid.
4. **The tests.** What is not covered. What would still pass if the code were wrong.
5. **The guide.** Anything untrue, missing, or unclear to someone new to the language.

## What to read, in order

| | Read | For |
|---|---|---|
| 1 | `docs/SHALIMAR_LANGUAGE.md` | What the language promises. Its grammar is section 20 |
| 2 | `docs/DESIGN.md` | The modules, the IR, the decisions, what departs from Compiler-Six |
| 3 | `shalimar/parser`, `shalimar/sema` | `Lexer`, `Parser`, then `Sema.cpp`, `SemaStmt.cpp`, `SemaExpr.cpp`, `Library.inc` |
| 4 | `shalimar/irgen` | The tree to the IR: where evaluation order is decided |
| 5 | `shalimar/backend` | `Lower`, then the emitters for Linux, Windows and the C6747 |
| 6 | `main.cpp`, `Build.cpp`, `Prelude.cpp` | The command line, the toolchains, and `Prelude.cpp`, which is Shalimar source |
| 7 | `runtime` | Compiler-Six's, except `shm_text_from_char` and `shm_file_*` |
| 8 | `docs/REVIEW-stage1.md` to `REVIEW-stage3.md` | Earlier reviews: their weak points may still stand |

About 7,000 lines in `shalimar` and `runtime`. `git log -p 2e5e025..HEAD` is what came after the
stage 3 review: `::` constants, `"""` text and tables sized by their text, `read` and `write`,
`writeall` and `readall`, file calls left out on the C6747, omitted rows, and an index worked out once.

## Building and trying it

```
make shalimar.exe                                     the compiler alone; enough for the next three
./shalimar.exe --check program.shm                    diagnostics
./shalimar.exe --ir program.shm                       the IR
./shalimar.exe -S --target=tms6747 program.shm -o p.s any target's assembly, on any machine
```

Running a program needs its target: a Linux machine (`make test`), a Windows machine
(`python tests/windows.py <package folder>`), or GRIDE's `asm6x`, `lnk6x` and `sim6747`
(`tests/gride.sh`). On a Mac, programs can be checked and compiled to assembly but not linked.

## What has been run

| Check, on the compiler of `fe1d421` | Result |
|---|---|
| Every case on Windows, built and run | 153 of 153 |
| Every sound case on the C6747, in `sim6747` and `vm6747` | 91 of 91 in each |
| Every example in the guide | 73 of 73 on Windows; 70 on the C6747, where the other 3 use files |
| A function written in C, linked with `--with` | Windows and the C6747 |
| Diagnostics of every case, built by the Mac's clang | 152 of 152 |
| The C6747 programs in TI's own simulator, Code Composer Studio 5.5, as GRIDE links them | 91 of 91 |
| The same, assembled and linked by TI's tools 8.2.2 | 91 of 91 |

**Not run since the stage 3 review:** the Linux suite, `tests/gate.sh` as a whole, and
`tools/build-windows.sh`, whose link step fails in Git's shell on Windows. **Never run:** a real C6747
board.

## Decided, not to be reopened as faults

These are the owner's choices. Say so if one has a consequence they may not have seen.

- `=` only compares; `:` assigns; `::` makes a constant.
- `&` and `|` work out both sides. There is no `!`.
- `real` to `int` narrows without a word; `-2 ^ 2` is 4.
- Assigning one row of a table shares it.
- Text that does not fit is cut.
- On the C6747 file calls generate no code.
- Compiler-Six's runtime is kept as it is, but for the additions above.
- The compiler uses no `new` and no `delete`.

## Known to be open

- Stage 4, the optimizer, is not begun. Every temporary has a place in the frame, so frames are
  large: the C6747's stack is set to a megabyte for that reason.
  A program whose calls would pass the end of the stack is stopped with "Stack full" before they do:
  each function tells the runtime, as it is entered, the largest frame it calls for (`stack_full`,
  `stack_full_c6747`).
- The runtime gives back only the text `+` joins for one statement, and keeps one copy of a text literal
  that is only read (`text_literal_kept`). An array is never given back: one declared inside a loop is
  made anew on every pass, and a literal that becomes a variable or a row likewise.
- On Windows, text printed just before `_Exit`, `abort` or `raise` may be lost.
- The two x86-64 emitters share no code.

## How to report

For each finding: the file and line, the smallest program that shows it, what it does, what it should
do, and which target. Order them by harm. Keep what was seen to happen apart from what was only read
in the code. Change nothing: fixes follow the owner's decision, one commit each with its own test.
