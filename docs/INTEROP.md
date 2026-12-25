# Calling C90 and C++11 from Shalimar - design

2026-12-25 - G. R. Akhtar. Status: in the compiler, in `shalimar/interface`.

Shalimar calls functions that C or C++ exports. Nothing here lets C or C++ call Shalimar.

## 1. The idea

```
uses <real> = mean(v[n]: real)
uses <real> = geo::median(v[]: real)
```

The declaration says how Shalimar sees the function. Its header, `mean.h` or `median.h`, says how C or C++ sees
it. The compiler writes a small **bridge** between the two, in C++11, and the target's own compiler (`cpp11`)
compiles it against the real header.

So the C or C++ needs no change and knows nothing of Shalimar, and the two sides are checked against
each other by the one program that understands the header.

**The paramount rule:** a call that could be unsafe for any value does not compile. No value is checked
at run time, because none needs to be. What is left to run time is only what C or C++ does inside its
own code, which no declaration can show.

```bash
shalimar.exe stats.shm --with=stats.c
```

`--with` now takes C and C++ sources as well as objects and libraries. C sources are compiled by `c90`.

## 2. What was there before

| Where | What it has | Kept or changed |
|---|---|---|
| Compiler-Six, Compiler-Si | `uses <real> = f(a[]: real)` with `--with`: a plain call to that symbol | Gone: nothing checked it, and a wrong declaration gave a wrong answer in silence |
| Their `ARRAY-ABI.md` | An array crosses as one opaque pointer; only the runtime knows its layout | Kept: a bridge borrows elements through the runtime |
| Their `FOREIGN.md` | A generated C file was considered for `sin` and dropped, so that a program needs no C compiler | Still so for every program that declares no C or C++ |
| Same | Two outputs cannot cross | Kept: a function gives several answers through `&` arguments |
| c90, cpp11 | Nothing for Shalimar; both honour `#line` | Used, so that their messages name the Shalimar line |

So every declaration is checked, and no spelling mistake can turn the check off. A program that used the plain
call needs a header, and C that takes ordinary arrays.

## 3. The declaration

```
uses <output> = name(parameters)              C
uses <output> = [space]::name(parameters)     C++
```

- One function, one header, and the header has the function's name: `mean.h`, looked for beside the file that
  holds the declaration. The line never names a header.
- For a function whose header has another name, a header of one line includes that one: `strcmp.h` holds
  `#include <string.h>`.
- `::` says that the function is C++; a header cannot say it, since a `.h` may be either. The last part of the
  name is what the program calls. When the language is said wrongly the program does not link.
- `v[n]: real` says that the function takes `v` and then its count. **The program does not pass it:** it calls
  `mean(v)`, and the bridge reads the count off the array.
- A table gives both, rows and then columns: `a[r][c]: real`.
- A count that stands elsewhere is written there: `weighted(v[n]: int, times: int, n: int)`. No two parameters
  may have one name.
- Each count belongs to one dimension; two arrays that share a count could differ, so that is refused.
- One name is one function: a second `uses`, a `fun` or a borrowed library function of the same name is
  refused. Of two overloads, or two functions whose last names agree, one needs a small function around it. So
  does a template whose arguments must be written, `largest<int>`.

## 4. What crosses, and as what

Three types cross, `int`, `real` and `char`, and arrays of them. C and C++ have all three of their own.
No `bool`, enum, struct or class crosses, either way.

| Shalimar | C function's parameter | C++ function's parameter |
|---|---|---|
| `n: int` | `int`, `long`, `long long`, `double`: what holds every int | the same |
| `n: int` that counts an array | the same, and `unsigned`, `size_t`: a count is never negative | the same |
| `x: real` | `double`, `long double` | the same |
| `c: char` | `char`, `unsigned char`, and any whole-number type that holds 0 to 255 | the same |
| `&n: int`, `&x: real`, `&c: char` | `int *`, `double *`, `char *` | `int &`, `double &`, `char &`: reference to reference |
| `v[]: int`, `v[]: real` | - | `std::vector`, by value or `const &` |
| `v[n]: int`, `v[n]: real` | `int *`, `double *`, or to const | the same, or `std::vector` |
| `s[]: char` | `const char *`, always ended by a zero | the same, or `std::string` by value or `const &` |
| `s[n]: char` | `char *` too: `n` is its room | the same |
| `m[r][c]: real` | `double *const *`, a pointer to each row, or to const | the same, or `std::vector<std::vector<double>>` |
| `t[r][]: char` | `const char *const *` | the same, or `std::vector<std::string>` |
| `t[r][c]: char` | `char *const *` too | the same |

| Declared output | The function may answer |
|---|---|
| `<int>` | a whole-number type that int holds: `int`, `short`; not `unsigned` or `size_t` |
| `<real>` | `double`, `float`, and whole-number types up to 53 bits |
| `<char>` | `char`, `unsigned char` |
| `<>` | nothing at all: any answer, which may be an error code, must be declared |

Rules that follow:

1. **`&` means one value the function changes.** Where the function takes it by value or `const &`,
   the `&` is refused. In C++ a pointer is refused too: it may mean an array, or nothing at all.
2. **Numbers and text are not copied for a pointer.** C works on the array itself, so what it writes is
   seen, and an array passed twice is one array.
3. **A `std::vector` or `std::string` is a copy.** A function that takes one by non-const reference is
   refused, since its changes would be lost.
4. **A pointer or reference is good until the call returns.** C or C++ must not keep it.
5. **A table's rows may be changed, not exchanged:** `double **` is refused, `double *const *` is not.
   A column count is true only when all rows are equally long. Rows of numbers always are: the language
   refuses anything else. Rows of text may differ, where a braced list makes the table or `readall` fills
   it. Such a program is refused where it lends a table of text with a column count, and the message names
   the line. The C6747 has no `readall`, so there the same program may be accepted.
6. **An exception stops the program** with its `what()`, from C++ or from behind a C header.
7. **Overloads.** A number goes to the overload that takes exactly its type. Where that leaves a doubt
   the call is refused.
8. **A function that takes anything** - `printf` with its `...`, a template on any type - can be checked
   against nothing, and is refused.
9. **A real given for an int** is cut in Shalimar without a word. In a call to C or C++ it must be said:
   `int(x)`.
10. **A text in quotes, or one just joined, may be given only where the function cannot write.** Anywhere
    else it needs a variable.
11. **An answer by reference,** `const double &`, is answered by its value.
12. **Two arrays with one count,** `dot(const double *a, const double *b, int n)`, need a small function
    around them that takes a count for each.

## 5. The bridge

For `mean`, the compiler writes, with its checks (`--bridge` shows the whole):

```cpp
extern "C" {
#include <mean.h>
}
#line 1 "stats.shm"
extern "C" double shmx_mean(const ShmArray *shm_a0) {
    try {
        double *shm_p0 = reinterpret_cast<double *>(shm_lend(shm_a0));
        const auto shm_r = mean(List<double, true>{shm_p0, shm_a0}, Count<int>{shm_array_dim(shm_a0, 0)});
        shm_lend_end(shm_a0, "mean");
        return answerReal(shm_r);
    } catch (...) { ... }
}
```

- The program calls `shmx_mean`, whose convention the compiler already emits. No back end changes.
- `Int`, `Count`, `Real`, `Char`, `List` and the rest are objects that turn into the type the function
  takes. Only the conversions that lose nothing exist; each of the others holds a refusal and its reason.
- C goes through C++11 as well, because C90 converts numbers at a call in silence and has no way to be
  asked. A header that is not also C++ (a parameter called `new`, say) needs a small one that is.
- The header is named between angles and its folder is the only one given, so that no other header of
  that name is taken for it.
- After the header the bridge checks that no macro has changed a word it is written in: `#define double float`
  is refused.
- C90's `int f();` does not say what `f` takes, and C++ reads it as nothing. For a C function declared with
  no inputs, `c90` is asked to compile `f(0)`: when it does, the declaration is refused.
- `&x` arrives in the bridge as a C++ reference, never null and of one type. A `char` is its own byte, in a
  variable as in a text; nothing is copied. For C++ it goes on as a
  reference. For C the bridge takes its address at the last step.
- Every array has eight hidden bytes after its end. A text's begin with a zero, so C always finds the
  end; and `shm_lend_end` stops the program when they have been written over.
- One bridge for each function, so two headers never meet in one source.

| Part | Work |
|---|---|
| `interface/Declarations` | counts, even rows of text, at most two dimensions, one function to a name |
| `interface/Bridge` | writes the bridge |
| `interface/Views` | the C++11 it begins with: the objects that turn into what a function takes |
| `interface/Foreign` | compiles the bridges and the sources that `--with` names |
| Parser, Ast | `::`, `v[n]` |
| Sema, IrGen, driver | ask the above; `--bridge` |
| Runtime | `Bridge.cpp`: lending, and the messages; `Array.cpp`: the hidden bytes |
| Package | `c90` and `cpp11` go beside the compiler |

## 6. What is refused, and what is left

**None of these compiles.** Each was tried on Windows and on the C6747.

| Mistake | |
|---|---|
| Wrong number of arguments; function not in the header; header not found | |
| An `int` for a `short`, `unsigned`, `size_t`, `bool` or `float`; a `real` for a `float` or a whole number | the type cannot hold every value |
| An `unsigned` or `size_t` answer declared `<int>`; an `int` answer declared `<char>`; an answer left out | the same |
| An array of the wrong kind; an array for a `bool` or a `void *` | |
| A pointer to numbers, or a `char *` that may be written, with no count | the function cannot know where to stop |
| One count for two arrays; a column count where rows may differ | the count may be wrong |
| A count passed by the program | only the array knows it |
| `int f();` in C | it does not say what it takes |
| A macro over a word of C++ | the checks themselves could change |
| `&` where the function cannot change the value; a C++ pointer for `&` | |
| `double **` | the function could exchange the rows |
| A vector or string taken by non-const reference | its changes would be lost |
| `...`, a template on any type, overloads that leave a doubt | nothing to check against |
| A `bool`, enum, struct or class, given or answered | none is a type of Shalimar's |

**What stops the program when it runs,** since only C or C++ does it, inside its own code:

| Fault | |
|---|---|
| It writes up to eight bytes past an array's or a row's end | found after the call |
| It throws an exception, through a `noexcept` function included | |

**What nothing catches:** reading past an end; writing before an array or far beyond it; keeping a
pointer after the call; `&n: int` given to a C function whose `int *` means a whole array; a declaration
that names the wrong parameter as the count, that forgets an `int` standing just after `v[n]`, which then gets the
count, or that leaves uncounted a `const char *` whose length the function takes; a C function that needs more stack than is left; and a C source that does not match its own header.

**Gaps that were in cpp11,** mended in it after 2.13: an unnamed `typedef enum { ... } Status` was `int` itself, so an
int passed for one; a function that takes a `std::vector` and three parameters or more was refused, and so was one
with the name of a template in the standard library, such as `hash`. An older cpp11 beside the compiler still has them.

## 7. Left out

- C or C++ calling Shalimar: function pointers and callbacks.
- Structs, classes and raw pointers as values. An exported function that wraps them is the way in.
- `float *`, `short *`, `unsigned char *` and other element types: refused.
- `strlen` and the like, for their `size_t`: wrap one in a function that answers `int`, or use Shalimar's own.
- `void *`: it hides what it points to. Wrap the function in one that says.
- Arrays of three dimensions or more, and C's flat `double a[][3]`: use a one-dimensional array.
- Macros: they are not functions. Wrap one in a function.
- Overloads that differ only in how they take an array, `const double *` beside `std::vector`.

## 8. The tests

`tests/interface.py` builds everything for the machine it is on, Windows or Linux, and for the C6747, and runs what
builds. On Linux g++ compiles the C++, so a refusal is in its words, which `refused.txt` gives beside the others; and
`wchar_t` holds every int there, so the one declaration that turns on it is left out.

- `tests/interface/refused.txt`: declarations that must not compile, each with words the refusal must hold.
- `tests/interface/*.shm`: programs that must be refused, or must print what is recorded.
- `examples/interface`: the four examples of the guide.

The functions of the tests stand together in `c.h`, `p.h`, `stats.h` and `shapes.h`; the runner writes the header
of each one's own name, which includes those, and removes it afterwards.

