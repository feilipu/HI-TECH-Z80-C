---
name: methodology-review
description: >
  How to review HI-TECH Z80 C without filing K&R as a bug. Classification,
  which file wins when the README and the source disagree, and which areas
  are still unread. Use when auditing this tree or triaging a reported fault.
  /methodology-review
---

# Method — review

Read `AGENTS.md`, then the one skill that owns the area. Do not re-derive a defect that `library-gen`, `library-stdio`, `library-float`, or `library-cpm` already states. If a skill and a source line disagree, the source line wins and the skill is corrected.

## What is being reviewed

The compiler passes (`CPP`, `P1`, `CGEN`, `OPTIM`, `ZAS`, `LINQ`) are binaries in `dist/`. Their runtime is `gen/*.AS` and `gen/*.C`. A wrong `lmul` is a compiler bug. `dist/*.COM` is not the source of that bug.

`msx2dist/` is a different product. Use it only as evidence that a routine was written for MSX and never copied here.

## Classification

| Class | Meaning | Example |
|-------|---------|---------|
| (a) | Wrong under K&R, or under the contract this code generator actually emits | `lmul` drops a byte; `gets` deletes a non-newline; `realloc` frees before the new block exists |
| (b) | The shipped header promises C89, and the body does not | `memcpy` return value, `memcmp` signed bytes, `free(NULL)`, `strtok` arity, `FLT_EPSILON` |
| (c) | The header or README names a function and no body is linked | `memmove`, `labs`, `system`, `fdopen` |
| (d) | Not a defect | Implicit `int`, old-style definitions, signed `char`, 16-bit `int`, `float` the same as `double`, `gets` existing, `_IOMYBUF` polarity |

State the class in the finding. A (b) is still a finding when the header in `dist/` declares the function. It is not a reason to rewrite a correct K&R body.

When the README, a header comment, and a `.AS` file disagree: the `.AS` is what the machine does, the header is what a caller was entitled to call, the README is history. Quote all three only when they differ.

## Do not file

- Undefined cases that wrap: `abs(INT_MIN)`, divide by zero (these helpers return 0), `LONG_MIN / -1`.
- A shift count that this runtime clamps (`shll` to 16, `allsh` to 32).
- Modernizing a prototype, adding `const`, or replacing a helper name.
- An 8085 port folded into the Z80 CRT. The gate and the illegal ops have their own skills.

## Still unread

Do not invent findings here. Read the file first.

- `stdio/DOPRNT.C`, `stdio/DOSCAN.C`
- `float/` other than `FLOAT.AS` (format and `frelop` flags), `SQRT.C`, and `ATOF.C`
- `cpm/` file I/O past the `_sigchk` call sites (`READ.C`, `WRITE.C`, seek, FCB)
- The errno path inside `cpm/BDOS.AS` past its header comment
- `overlays/`, `pipemgr/`, `am9511/`
- `cpm/C-ORIG.C` and the body of `z280dist/OPTIMH.C` beyond the `call amul` patterns
- 32-bit `gen/LMUL.AS` as an algorithm
- The V7 overlap repair in `realloc`
- Which register is the single `register` variable (`longjmp`)
- The byte ZAS emits for `sll` (`cpu-z80`)
- Whether `LONG_MIN` in `dist/LIMITS.H` fails to compile
