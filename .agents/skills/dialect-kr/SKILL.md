---
name: dialect-kr
description: >
  K&R dialect rules for HI-TECH Z80 C v3.09. What is not a bug: implicit int,
  old-style definitions, signed char, 16-bit int, float the same as double.
  Use when reviewing, porting, or editing .C or headers in this tree, or when
  deciding whether a finding is K&R, a C89 gap, or a real fault. /dialect-kr
---

# Dialect — K&R as this compiler speaks it

Audit standard: K&R (1st edition, 1978) plus the ANSI surface this tree actually ships. C89 is the checklist for headers that claim an ANSI function. It is not a license to rewrite bodies.

## Types (do not "fix")

| Type | This compiler |
|------|----------------|
| `char` | signed. `CHAR_MAX` 127, `CHAR_MIN` -128 (`dist/LIMITS.H`) |
| `short`, `int` | 16-bit. `INT_MIN` -32768 |
| `long` | 32-bit |
| `float`, `double`, `long double` | one 32-bit format. See `library-float` |
| pointer | 16-bit. Far pointers do not exist |
| `size_t` | `unsigned` (16-bit) |
| `ptrdiff_t` | `int`. A difference outside -32768..32767 does not fit |
| `NULL` | `((void *)0)` in the shipped headers |

`sizeof(char) == 1`. Struct layout is not padded to make `struct store` in `malloc` 3 bytes (`85 * sizeof` is documented as 255). Do not insert padding.

`offsetof` casts to `unsigned`. The old cast to `int` turned a member at 32768 into the long value -32768. `ptrdiff_t` stays `int`.

## Not defects

- A `.C` file with `f(a, b) int a; char *b; { }` and no prototype.
- Implicit `int` return.
- `register` on one variable. The compiler has a single register variable (`dist/HITECH.H`).
- Assignment used as a condition.
- `gets`. It is in K&R and in C89. The bug is the implementation, not the name (`library-stdio`).
- A `const` qualifier. This compiler does not treat `const` as a keyword. `extern int f(const char *)` is a syntax error (`const` is parsed as a parameter name), and `const char *s` is an undefined identifier. Do not add `const` to the `dist/` prototypes. The float sources leave the word inside a comment for that reason. `test/TESTAES.C` uses it only under `BACK_TO_TABLES`, which is not defined.
- A shift count greater than or equal to the width. C leaves it undefined. These helpers clamp (`shll` to 16, `allsh` to 32) and return a defined value. Leave that.

## Integer promotions and the stack

Every stack argument is at least one `int` (2 bytes). A `char` or `short` parameter is widened. The code generator pushes the rightmost argument first, so argument 0 sits nearest the return address.

`dist/STDARG.H`:

```c
typedef void * va_list[1];
#define va_start(ap, parmn) *ap = (char *)&parmn + sizeof parmn
#define va_arg(ap, type)    (*(*(type **)ap)++)
```

`va_arg` steps by `sizeof(type)`, not by the slot size. Callers must pass the promoted type (`int`, not `char`). `va_start` steps by `sizeof` of the last named parameter, and rounds a smaller size up to `sizeof(int)`. A `char` parameter has `sizeof` 1 and used to read the next argument one byte early (a program returned 34). A `long` and a pointer were already the right width. The rounded step returned 42 for a `char`, a `short`, an `int`, a `long`, and a pointer, in both a K&R definition and a prototype with `...`.

## Headers that over-claim

These are C89 or later names the headers declare and the CP/M build does not provide. Do not invent bodies unless the task is to add them. Owners: `library-gen`, `library-stdio`, `target-cpm`.

| Header | Declared, not in the CP/M link |
|--------|--------------------------------|
| `string.h` | `memmove`, `memchr`, `strerror`, `strcoll`, `strcspn`, `strpbrk`, `strspn`, and `strxfrm` are in the CP/M library (`library-gen`) |
| `stdlib.h` | `system`. C89 `div`, `ldiv`, `bsearch`, `atexit`, `strtol`, `strtoul`, and `strtod` are in the library. `strtod` is in `LIBF`. The helper `ldiv` in `gen/IDIV.AS` is still unsigned 16-bit divide and has no underscore |
| `stdio.h` | `fdopen` adopts an `open` descriptor. `clearerr`, `vfprintf`, `vsprintf`, `fgetpos`, `fsetpos`, `tmpfile`, and `tmpnam` are in the library. `rename` is declared here; the body is `cpm/RENAME.C` |
| `stdint.h` | `intptr_t` is `int`. The old typedef was `unsigned short`, so a pointer at `0x8000` compared greater than 0. The header is a later graft. Do not treat it as K&R |
| `limits.h` | `LONG_MIN` is `(-2147483647L - 1)`. The old spelling `-2147483648` compiled as 0 |
| `locale.h` | `setlocale` and `localeconv` are the C locale only (`library-gen`). No other locale |

`string.h` says `index` and `strchr` are the same, and `rindex` and `strrchr` are the same. They are (`library-gen`). A failed search returns NULL. A search for 0 finds the terminator.

## ctype

`(_ctype_+1)[c]` so `EOF` (-1) reads the leading 0 and every `is*` is false. The table covers EOF and 0..255. Bytes 128..255 are `_C` only. A signed `char` of -1 is EOF. Any other negative value still indexes before the table. `isprint` tests `_B`, which is set on space only (`library-gen`).
