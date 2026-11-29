---
name: library-gen
description: >
  Confirmed faults in the HI-TECH gen/ runtime: 16-bit multiply, signed
  divide, strtok, index versus strchr, memcpy, memcmp, malloc, qsort.
  Use when reviewing or editing gen/*.AS or gen/*.C, or when a program
  miscomputes *, /, strings, or malloc. /library-gen
---

# Library — `gen/`

This is the code generator's runtime. Names and register contracts are in `compiler-hitech`. The defects below were read from these sources. The 16-bit multiply bytes were also matched in `dist/LIBC.LIB`. The other entries were not re-disassembled out of the library; the library does export the symbol.

## 16-bit multiply — wrong, and shipped

`gen/IMUL.AS`. `amul` and `lmul` are one routine. Left in HL, right in DE, product in HL. `gen/ASMUL.AS` (`asamul` / `aslmul`) loads the memory operand into HL and calls `amul`, so `*=` has the same fault.

After the low byte of the right operand is handled, `mult8b` returns with B already 0 whenever eight left shifts of the left operand did not yield zero. That happens when the left operand's low byte is not zero. The caller's `djnz` then runs 256 times and clears the shifted multiplicand. The high byte of the right operand is multiplied by zero.

The result is the low 16 bits of `left * (right & 0xFF)`.

| Expression | This routine | Low 16 bits of the true product |
|------------|--------------|----------------------------------|
| `2 * 256` | 0 | 512 |
| `300 * 256` | 0 | 11264 |
| `1000 * 1000` | 35392 | 16960 |
| `255 * 255` | 65025 | 65025 (right high byte is 0) |
| `256 * 2` | 512 | 512 (left low byte is 0, so the early `ret z` fires) |
| `256 * 256` | 0 | 0 (65536 does not fit in 16 bits) |

`dist/LIBC.LIB` (85120 bytes) contains those instructions at offset 76862:

```text
7b 4a eb 21 00 00 06 08 cd 13 00 eb 18 01 29 10 fd
eb 79 cb 3f 30 01 19 eb 29 eb c8 10 f5 c9
```

Confirmed by tracing those bytes, not by running a Z80. Constant folding can hide `x * 256` when the compiler never calls `lmul`. A variable times a variable still calls it.

32-bit `almul` / `llmul` (`gen/LMUL.AS`) is a different routine. Its algorithm was not proved.

## 16-bit signed divide — quotient sign

`gen/IDIV.AS`, `adiv`. The `xor` of the two signs is overwritten by `ld a,h` before the `push af`. The quotient is negated only when the dividend is negative.

| Call | Result | Want |
|------|--------|------|
| `10 / 3` | 3 | 3 |
| `10 / -3` | 3 | -3 |
| `-10 / 3` | -3 | -3 |
| `-10 / -3` | -3 | 3 |

`amod` returns that remainder. The remainder is negated from the dividend's sign alone, which matches a toward-zero remainder. Unsigned `ldiv` pushes a cleared sign flag and is not this bug. `ldiv` here is unsigned 16-bit divide, not C89 `ldiv`.

32-bit `gen/LDIV.AS` saves the xor of the signs with `ex af,af'` and uses it. It does not have this bug. It uses `exx`.

Divide by zero returns 0. `LONG_MIN / -1` and `INT_MIN / -1` wrap. Those are undefined; do not file them as the same class of bug.

## Strings

`dist/STRING.H` is the contract callers were given. Behavior below is the `.AS` / `.C`.

| Function | What it actually does |
|----------|------------------------|
| `strchr` | Compares before the NUL test. `strchr(s, 0)` returns the terminator. No match returns 0 |
| `index` | Tests NUL first. `index(s, 0)` returns 0. It cannot see the terminator |
| `strrchr` | `cpdr` from the NUL with BC starting at 1, so the terminator is included. No match returns 0 |
| `rindex` | Never inspects the NUL. `rindex(s, 0)` returns 0 |

The header comment says `index` is `strchr` and `rindex` is `strrchr`. The v3.09-4 README says a failed search returns the ending NUL. Neither is what the code does. `strchr` does not export `_index`; they are separate modules.

`gen/STRTOK.C` is not C89 `strtok`. The body is `strtok(s, tok, toklen, brk)`: copy from `s` into `tok` until a break character, always write a NUL, return a pointer into `s` past the copied text. No static resume pointer. `s == NULL` dereferences NULL. `toklen == 0` still writes a NUL at `tok`. It does not skip leading delimiters. The header declares two arguments. The symbol `_strtok` is in `dist/LIBC.LIB`.

These were read and match their comments: `strcpy`, `strcat`, `strlen` (pop arguments, push them back, do not touch IX); `strncpy` pads by re-reading the NUL; `strncat` copies at most `n` and always writes a NUL; `strcmp` compares with `cp`, so bytes are unsigned; `STRICMP.AS` exports `_strcasecmp` only (the header macro `stricmp` matches) and folds A–Z only.

`memmove`, `memchr`, `strerror`, `labs` are declared and are not in `dist/LIBC.LIB`. The commented-out names (`strcoll`, `strcspn`, `strpbrk`, `strspn`) stay commented out. Do not invent bodies unless that is the task.

## Memory

`gen/MEMCPY.C` is `while(n--) *d++ = *s++` with no `return`. `d` is a register variable, so the value left in HL is the end pointer, not the destination. `n` is a signed `int`. A `size_t` above 32767 becomes negative and the loop count is wrong. The header says `memcpy` returns the destination.

`gen/MEMCMP.C` subtracts signed `char` values. A byte 0x80 compares less than 0x01. `strcmp` does not have this bug. The count is a signed `int`, same truncation as `memcpy`.

`gen/CALLOC.C` multiplies in `register int` (`n *= s`) and passes that to `malloc`. Arguments wider than a signed 16-bit product wrap. A zero product skips the clear. `cfree` calls `free`.

`gen/MALLOC.C` is V7 circular first-fit. `struct store` is 3 bytes. `malloc(0)` wraps the rounding formula to 3 and can return a block; C89 allows that. A request with `nw >= 65531` wraps the same unsigned expression and can return a tiny block. `free(NULL)` computes a header at `NULL - 1` and clears a flag there (C89 `free(NULL)` is a no-op). `realloc(NULL, n)` reads `xp[-1]` (C89 says this is `malloc`). `realloc` calls `free` on the old block before `malloc`; if `malloc` fails the old block is gone. `static temp` is documented as "coroutines assume no auto": `malloc` is not re-entrant. The overlap repair `q[q+ns-xp] = allocx` was not proved.

`gen/BMOVE.AS` is `ldir` (`cpu-z80`). `calloc` uses it in the safe direction.

`gen/MEMSET.C` matches `void *memset(void *, int, size_t)` and returns the pointer. Do not restore the old `(p, n, c)` order.

## qsort, atoi, ctype, setjmp

`gen/QSORT.C`: `i`, `j`, `l`, `r` are signed `int` and `nel` is unsigned. `(i+j)/2` overflows when both ends exceed about 16383, so the pivot is wrong for a large array of narrow elements. `nel > 32767` makes `r` negative. `malloc` failure returns without sorting. The frame holds `char xbuf[800]` plus `stack[20]`.

`gen/ATOI.AS` skips only space and tab, not the rest of `isspace`. No overflow check.

`gen/CTYPE_.C` is 129 bytes: a leading 0 for `EOF`, then 0..127. Values 128..255 read off the end. `_S` is set on tab, LF, VT, FF, CR, and space, and `isprint` includes `_S`, so `isprint('\n')` and `isprint('\t')` are true. `isgraph` does not include `_S`.

`gen/LONGJMP.AS` with `jmp_buf` of `int[4]` saves SP, IX, the return address, and IY. A zero value returns 1. It does not save the alternate set. Which CPU register holds the single `register` variable was not confirmed; if it is not IX or IY, `longjmp` drops it.

`gen/ABS.AS` leaves `abs(INT_MIN)` negative. Undefined; do not "fix" it into a wider type.

## Rebuild

`gen/MAKEFILE` and `gen/BUILDGEN.SUB` stop at `xtoi.as`. They omit `stricmp.as`, `strnicmp.as`, `strftime.c`, `strdup.c`, `strtok.c`, `strstr.c`, `strnstr.c`, `stristr.c`, `strnistr.c`. A library built only from those two files drops the functions the headers declare.

`stdio/COMPLIBC.SUB` and `stdio/C280LIBC.SUB` compile those modules. `stdio/MAKELIBC.SUB` and `stdio/M280LIBC.SUB` link the objects. `dist/LIBC.LIB` contains `_strtok`, `_strcasecmp`, `strftime`, and `strdup`, so the shipped library was not built from `BUILDGEN.SUB` alone.

`STRSTR.C`, `STRDUP.C`, `STRFTIME.C`, and the `strn*` variants were not line-audited.
