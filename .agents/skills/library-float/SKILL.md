---
name: library-float
description: >
  HI-TECH float layout (HLDE, 24-bit mantissa) and the float.h constants
  that do not match it. Use when editing float/*.AS, reviewing a floating
  compare, or reading FLT_EPSILON. /library-float
---

# Library — `float/`

`float` and `double` are one format. `float.h` on the Z80 says so (`FLT_MANT_DIG` and `DBL_MANT_DIG` are both 24). The 8086 / m68k half of `dist/FLOAT.H` is IEEE and is not this target.

## Layout

From `float/FLOAT.AS`. A value is four bytes. The sign is the MSB of the most significant byte. The next 7 bits are the exponent. The mantissa is 24 bits, stored in the low bytes, normalized with its MSB set. In registers that is HLDE: sign and exponent in H, mantissa MSB in L, low mantissa in DE. There is no NaN. `FLT_RADIX` is 2.

`fpnorm` shifts until the mantissa MSB is 1. A zero mantissa becomes a clean zero. Underflow sets `fperr` and returns 0. Helpers: `fpnorm`, `fladd`, `flsub`, `flmul`, `fldiv`. `frelop` returns flags. The unequal path ends with `or 1`, which clears carry. Do not assume CGEN tests carry after `frelop` unless you have read the caller. Signed zero was not fully checked.

`am9511/AM9511.AS` is a different `flmul` for that chip. Do not mix the two.

## Header constants that are wrong

Under `#if z80` in `dist/FLOAT.H`:

```c
#define FLT_EPSILON  -1.192093
#define DBL_EPSILON  -1.192093
```

The comment says "smallest x such that x+1.0 != 1.0". The value is negative and about 1, not about `+1.19209290e-7`. `DBL_MANT_DIG` is defined twice, both as 24; the second comment says "long double" but the name is still `DBL_MANT_DIG`. `LDBL_*` aliases `DBL_*`. `FLT_MIN` `1.084202e-19` and the exponent range ±62/64 describe this format, not IEEE.

## Math

`float/SQRT.C`: `sqrt(x)` for `x <= 0` returns 0. It does not set `errno` or `EDOM`. Newton, at most 20 iterations.

`float/ATOF.C` skips with `isspace`. Values 128..255 are `_C` only, so `isspace` is false for them (`library-gen`). The exponent is a `short`; a huge exponent overflows it, and the scale loop can run for a long time. Repeated `* 10` in a 24-bit mantissa loses digits. No digit string returns 0.

`math.h` declares `sin`, `cos`, `tan`, `log`, `pow`, `exp`, and the rest. Those files were not audited. Do not claim they set `errno`.
