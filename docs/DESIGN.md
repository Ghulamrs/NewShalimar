# NewShalimar - design

2026-12-23 - G. R. Akhtar

A Shalimar compiler on the design of cppparse (Compiler-Cpp98-Fable): the same
layers and the same kind of intermediate representation, in ISO C++14 as the
rest of GRIDE's toolchain is.

## 1. Decided

| Question | Decision (2026-12-23) |
|---|---|
| Project | New, beside Compiler-Six; home `Documents/Claude/NewShalimar` |
| Compiler's own source | ISO C++14, as GRIDE's other compilers and tools are; headers are `.h` with `#pragma once`, as theirs. Chosen 2026-12-24 in place of the C++98 it began in. No `new`, no `delete` |
| Language | Compiler-Six's, plus the extensions of section 3 |
| Targets | x86_64-windows, x86_64-linux, tms6747 |
| Back ends write | Assembly text on all three. Linux: the system's `c++` finishes. Windows: GRIDE's masm and link. The C6747: GRIDE's asm6x and lnk6x |
| Runtime | Compiler-Six's `shm_*` runtime, unchanged: a copy in `runtime/`, with the two additions the extensions need (`shm_text_from_char`, `shm_file_*`) |

## 2. Modules

Each field of the work has a folder in `shalimar`: `parser`, `sema`, `irgen`, `interface` and `backend`. What they
share, and the files that start the program, stand in `shalimar` itself. The last column is the rule each part keeps
to; one include path serves all, so the build does not enforce it.

| Part | Files | Uses |
|---|---|---|
| Common | Source, Diag, Text, Tools: diagnostics, numbers as text, the toolchain's programs | - |
| Tree | Types, Ast | - |
| `parser` | Token, Lexer, Include, Parser: from the text to the tree | common, tree |
| `interface` | Calling C and C++: Declarations, Bridge, Views, Foreign; `docs/INTEROP.md` | common, tree |
| `sema` | Library, Sema, SemaExpr, SemaStmt: the checks | common, tree, interface |
| IR | Ir: the intermediate representation | common |
| `irgen` | IrGen, IrGenExpr, IrGenStmt: from the checked tree to the IR | common, IR, tree, sema, interface |
| Optimizer | Stage 4: IR to IR | IR |
| `backend` | BackEnd, Lower: what the emitters share; and one emitter for each target | common, IR |
| Driver | main, Build, Prelude: the command line | all of them |

The IR is the one thing the front and the back share: nothing after `irgen`
sees the syntax tree, and no emitter sees another. A new target is a new
file in `backend`; the optimizer will read and write the IR alone.

The path of a program:

```
source -> tokenize -> Parser -> Sema -> IrGen -> Optimizer -> Lower -> emitter -> .asm / .s
          Token       Ast       Ast with      IrFunction                          then the platform's
                                types and                                         assembler and linker,
                                symbols                                           with the shm runtime
```

**Tree.** Two node types, `Expr` and `Stmt`, each with a kind and plain
fields, owned by an `Arena` - cppparse's way, in place of Six's class per node
and visitor. Sema writes types, symbols and conversions into the same tree.

**Types.** int, real, char and arrays of them; each exists once, so type
equality is pointer equality.

**IR.** cppparse's three-address form, cut to what Shalimar needs: functions
of basic blocks, each ending in a jump or a return; temporaries assigned once;
variables as frame slots. A value is an int, a 64-bit count, a real or an
address, the last as wide as the target makes it. Sixteen instructions: `const fconst bytes loadlocal
storelocal addrlocal loadglobal storeglobal loadmem storemem sext trunc call
br condbr ret`. Arithmetic, comparison, conversion, arrays, text and printing
are calls into the runtime, as in Six - that is where the language's checks
live - so the IR has no arithmetic of its own. `--ir` prints it.

**Back ends.** `Lower` lays out each function's frame: eight bytes for every
slot and every temporary. An emitter writes the text for its target's calling
convention: the GNU assembler's for x86_64-linux, MASM for x86_64-windows,
TI's for tms6747. Every instruction works from the frame and back to it; the
optimizer of stage 4 is what will keep values in registers.

## 3. Language

Compiler-Six's language as its tests record it, with these extensions:

- char literals `'a'` and the escapes `\n \t \" \' \\`
- a char joined to text with `+` and `+:`
- the same name in separate blocks
- an entry left out of a literal is a zero; a row left out is a row of zeros in the shape
  of the first row written (`literal_blank_row_whole`), and the literal's type comes from
  the first entry written in any row (`literal_blank_rows`)
- an element's index is worked out once in `+:` and `-:` (`compound_once`) and when the
  element is passed by reference (`ref_element_once`)
- `&n` is the address of the caller's variable, global or element, not a copy written back
  (`ref_alias`); only a `char` element, a byte in its array, travels in a scratch slot
- `int N :: 5`: a constant, a single value that nothing can change
- tables of text: `char day[7][10]`, a row being text. A row keeps its declared room: what is
  assigned to it is copied in and cut, where a row of numbers is replaced and shared
  (`text_table_room`)
- text of several lines between `"""` and `"""`, a row for each line; what stands
  left of the closing quotes is margin, not text. `char page[][] : """` takes the
  table's size from its text, as it does from `{"one", "two"}`
- filing: `open`, `create`, `read`, `write`, `close`; and for a table of text
  `writeall(f, page)`, a line for each row, and `page : readall(f)`, which gives
  each row a whole line until the rows are full. These two are written in Shalimar, in
  `Prelude.cpp`. The C6747 has no files: there a
  call to one of these, `remove` or `rename` generates no code and answers -1, and
  the compiler warns once
- `include "file"`: another Shalimar source taken into this one, as if its
  lines stood there. On a line of its own, outside every function; the path
  is relative to the including file; an included file may include; a file is
  taken once however often it is asked for. A message names the file and the
  line in it, at compile time and while the program runs. A function of an
  included file that nothing calls draws no warning.

Not taken: `!` as "not", and `&` / `|` that stop early.

Where this compiler departs from Six, each with its case in `tests/cases`:

- `=` only compares. `y = 5` as a statement is refused with "Unexpected '=' use ':'"
  (`err_equals_assigns`), and `? t = s` prints the comparison, where Six prints
  an empty line and then assigns (`text_building`, whose third line is now `1`)
- `pi +: 1` is refused as `pi : 1` is (`err_constant_compound`)
- a literal whose first element is in error draws that error alone, not
  "An all-blank literal cannot create" as well (`err_literal_element`)
- an error in an `else if` condition is reported on its own line (`err_else_if_line`)
- a call that returns nothing is refused wherever a value is needed:
  "'f' returns no value" (`err_no_value`)
- `int x : {1, 2}` is refused; Six accepts it and then stops without a word
  while generating code (`err_literal_to_scalar`)

## 4. Stages

Each stage ends with its exit test and a review before the next begins.

| Stage | Builds | Exit test |
|---|---|---|
| 1 | Common, parser, sema, driver (check only) | Every case draws Six's diagnostics and verdict |
| 2 | Ir, IrGen, Lower, the x86_64-linux emitter, the runtime | Every accepted case prints its recorded output on Linux |
| 3 | The x86_64-windows and tms6747 emitters; the build through GRIDE's toolchain; `include`; `--with` | The cases run on the C6747 in sim6747; on Windows they link and run. Met: see `REVIEW-BRIEF.md` for the last run |
| 4 | Optimizer. Not begun | Every suite again at every level |

## 5. The gate

`sh tests/gate.sh <RTS6x> <toolchain>` runs, in order: the ISO C++14 build;
the same sources through clang;
the Linux suite (diagnostics, then every sound program built and run); the
cases and examples through GRIDE's toolchain (run in sim6747, linked for
Windows); and the compiler itself built for Windows by GRIDE's cpp11, masm and
link. `tools/gride-toolchain.sh` builds that toolchain from GRIDE's sources.
On a Windows machine, `python tests/windows.py <package folder>` builds and runs
every case there.

## 6. Left out

- The search of a folder's other files for a function: `include` says where
  a function comes from, which the search made the compiler guess.
- arm64-darwin, and debug information.
