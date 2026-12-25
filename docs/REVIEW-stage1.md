# Stage 1 review: the front end against the design

2026-12-23 - G. R. Akhtar

## What stage 1 had to be

`docs/DESIGN.md` section 4: common, frontend and a driver that checks; every
case must draw Compiler-Six's diagnostics and verdict.

## What was built

2,646 lines of strict C++98 in 19 files: `Diag`, `Text`; `Token`, `Lexer`,
`Ast`, `Types`, `Library`, `Parser`, `Sema` (in three files: program and
names, expressions, statements); `main`.

## Measured

Compiler-Six here is the `extensions` branch as it stands in the working copy
(3defdce plus the seven extension commits), built for x86-64 Linux.

| Check | Result |
|---|---|
| `g++ -std=c++98 -pedantic -Wall -Wextra -Werror` | Clean |
| `clang++ -std=c++98 -pedantic -Wall -Wextra -Werror` (syntax only) | Clean |
| 107 cases (88 of `tests/cases`, 19 of `tests/load`), each alone in a folder | Same output and verdict as Six on all 107 |
| The 88 again with `--target=tms6747` | Same on all 88 |
| 12,000 mutated programs (lines and tokens deleted, swapped, replaced), about 81% refused | 0 differences from Six |
| 2,500 of those under AddressSanitizer and UBSan | No report |

## Against the design

| Design says | Implementation | Verdict |
|---|---|---|
| Layers as folders | As designed; `middle` and `backend` are empty | Met |
| Tree of `Expr` and `Stmt` with plain fields, in an Arena | As designed | Met, with a cost: every node carries every kind's fields |
| Sema annotates the same tree | Types, symbols, conversions, the callee | Met |
| Language of section 3 | All but `include` | As planned (stage 4) |
| Strict C++98 | No `long long`; ints are read into `long` | Met |

## Weak points

1. **Accepted programs are compared by verdict and warnings only.** Nothing
   yet proves the tree of an accepted program is right. Stage 2's exit test
   (the printed output) is the first real check of it.
2. **One file only.** Six looks in the folder's other files for a function a
   program calls and does not define; this compiler says "Unknown function".
   The comparison ran each case alone so that both behave alike. Stage 4.
3. **`Library.inc` is a converted copy** of Six's generated file (`make
   library`). If Six's catalogue changes, the copy must be renewed by hand.
4. **Only x86-64 Linux was used.** Nothing here was built on Windows or with
   cppparse itself; that it is strict C++98 rests on g++ and clang's checks.
5. **Fat nodes.** `Expr` is 136 bytes and `Stmt` 232, whatever they hold. Fine at this
   language's program sizes; noted because cppparse's tree is leaner.

## Inherited from Six, kept so the diagnostics stay identical

These are Six's behaviours, reproduced on purpose. Each is a candidate to
mend, in both compilers or in this one alone.

1. `y = 5` as a statement is taken as the assignment `y : 5`, though
   "Unexpected '=' use ':'" exists for it.
2. `pi +: 1` is accepted; `pi : 1` is refused.
3. `int x : {1, 2}` is accepted: a literal given to a scalar is not checked.
4. An undefined name inside a literal that would create an array draws a
   second, wrong message: "An all-blank literal cannot create 'v'".
5. An error in an `else if` condition is reported on the last line of the
   branch before it.
6. A call's result with no value (`<>`) may be printed or used in arithmetic
   without a message.

Decided 2026-12-23: 3 stays; 1, 2, 4, 5 and 6 are mended, one commit each
with its case, and listed in `docs/DESIGN.md` section 3. Mending 1 also lets
`? t = s` print a comparison, which changes one recorded line of
`text_building`.

## For your decision

- Whether the six inherited behaviours stay or are mended, and where.
- Whether stage 2 goes ahead as the design has it: IR and the Linux back end
  together, since Linux is the only target that can be run here.
