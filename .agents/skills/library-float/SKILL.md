---
name: library-float
description: >
  HI-TECH float layout (HLDE, 24-bit mantissa). FLT_EPSILON matches
  the 24-bit format. Use when editing float/*.AS, reviewing a floating
  compare, or reading FLT_EPSILON. /library-float
---

# Library — `float/`

`float` and `double` are one format. `float.h` on the Z80 says so (`FLT_MANT_DIG` and `DBL_MANT_DIG` are both 24). The 8086 / m68k half of `dist/FLOAT.H` is IEEE and is not this target.

## Layout

From `float/FLOAT.AS`. A value is four bytes. The sign is the MSB of the most significant byte. The next 7 bits are the exponent. The mantissa is 24 bits, stored in the low bytes, normalized with its MSB set. In registers that is HLDE: sign and exponent in H, mantissa MSB in L, low mantissa in DE. There is no NaN. `FLT_RADIX` is 2.

`fpnorm` shifts until the mantissa MSB is 1. A zero mantissa becomes a clean zero. Underflow sets `fperr` and returns 0. Helpers: `fpnorm`, `fladd`, `flsub`, `flmul`, `fldiv`. `frelop` returns flags. The unequal path ends with `or 1`, which clears carry. Do not assume CGEN tests carry after `frelop` unless you have read the caller. Signed zero was not fully checked.

`am9511/AM9511.AS` is a different `flmul` for that chip. Do not mix the two.

## Header constants

Under `#if z80` in `dist/FLOAT.H`, `FLT_EPSILON` and `DBL_EPSILON` are `1.19209290e-07`. They are the same because `float` and `double` are the same format. The old macros were `-1.192093`. A program that tested the sign returned ticks status 4. The same program compiled against the repaired header returned 42, and the value sat between `1e-7` and `2e-7`. The duplicate `DBL_MANT_DIG` line is gone. `LDBL_*` aliases `DBL_*`. `FLT_MIN` `1.084202e-19` and the exponent range ±62/64 describe this format, not IEEE. The 8086 and m68k half of the header is unchanged.

## Math

`float/SQRT.C`: `sqrt(x)` for `x <= 0` returns 0. `x < 0` sets `errno` to `EDOM`. `x == 0` does not. Newton, at most 20 iterations.

`float/LOG.C`: `x < 0` sets `EDOM` and returns 0. `x == 0` sets `ERANGE` and returns 0. `log10` calls `log`. `float/ASIN.C`: `fabs(x) > 1` sets `EDOM` and returns 0. `acos` calls `asin`. `float/EXP.C` `pow` sets `EDOM` and returns 0 when `x < 0` and `y` is not an integer. It also sets `EDOM` and returns 0 when `x` is 0 and `y <= 0`. `pow(0, 2)` stays 0 with `errno` unchanged, and `pow(2, 3)` stays the 24-bit value near 8. C89 calls `pow(0, 0)` a domain error. It does not require the result 1. `exp` still has no overflow check. The polynomials were not rewritten. `EDOM` is 33 and `ERANGE` is 34 (`dist/ERRNO.H`), above the CP/M codes 0..26. `errno` is an `int` in `cpm/SYS_ERR.C`.

`float/ATOF.C` `atof` skips with `isspace` and accepts a leading `+`, the same branch `strtod` already had. The old `atof` returned 0 for `atof("+12")`. After `libr r`, that call was 12, `atof("-3")` was -3, and `atof("12.5")` was 12.5. `isspace` and `isdigit` in `atof` and `strtod` take `(unsigned char)*s`, and the digit value is that byte minus `'0'`. Values 128..255 are `_C` only, so a correct `isspace` is false for them (`library-gen`). The exponent is a `short`; a huge exponent overflows it, and the scale loop can run for a long time. Repeated `* 10` in a 24-bit mantissa loses digits. No digit string returns 0. `strtod` is in the same file. It accepts `+`, and it does not consume an exponent marker that has no digits. No digits returns 0 and leaves `endptr` on the original pointer. It does not set `errno`. There is no `HUGE_VAL`. The `atof` body was not rewritten.

`float/DIFFTIME.C` is `difftime`. It returns `(double)(t1 - t0)`, which calls `altof` in `float/LTOF.AS`. `-LF` is scanned before `LIBC`, so this module is in `LIBF` and ahead of `ltof`. `clock` stays in `LIBC` and does not need `-LF`.

`float/DOPRNT.C` is the `_doprnt` that `-LF` selects, because `LIBF` is scanned first. It adds `e`, `f`, and `g` to the integer conversions. `%i` is the same path as `%d`. The width and precision are `int`, a negative `*` width is left justification, and `_doprnt` returns the character count. `float/FNUM.C` takes that width as an `int`. `float/DOSCAN.C` adds `%f` and `%u`. Its field width is an `int`, so an unlimited `%s` is not cut at 256. The `e`/`f`/`g` conversion itself was not rewritten (`library-stdio`).

`math.h` declares `sin`, `cos`, `tan`, `log`, `pow`, `exp`, and the rest. Those files were not audited. Do not claim they set `errno`.
