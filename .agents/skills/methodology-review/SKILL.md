---
name: methodology-review
description: >
  How to review HI-TECH Z80 C without filing K&R as a bug. Classification,
  which file wins when the README and the source disagree, which areas
  are still unread, and whether RunCPM or z88dk-ticks proves a change.
  Use when auditing this tree, triaging a fault, or checking a repair.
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
| (a) | Wrong under K&R, or under the contract this code generator actually emits | `gets` deletes a non-newline; `realloc` frees before the new block exists |
| (b) | The shipped header promises C89, and the body does not | `free(NULL)`, `strtok` arity, `FLT_EPSILON` |
| (c) | The header or README names a function and no body is linked | `memmove`, `labs`, `system`, `fdopen` |
| (d) | Not a defect | Implicit `int`, old-style definitions, signed `char`, 16-bit `int`, `float` the same as `double`, `gets` existing, `_IOMYBUF` polarity |

State the class in the finding. A (b) is still a finding when the header in `dist/` declares the function. It is not a reason to rewrite a correct K&R body.

When the README, a header comment, and a `.AS` file disagree: the `.AS` is what the machine does, the header is what a caller was entitled to call, the README is history. Quote all three only when they differ.

## Do not file

- Undefined cases that wrap: `abs(INT_MIN)`, divide by zero (these helpers return 0), `LONG_MIN / -1`.
- A shift count that this runtime clamps (`shll` to 16, `allsh` to 32).
- Modernizing a prototype, adding `const`, or replacing a helper name.
- An 8085 port folded into the Z80 CRT. The gate and the illegal ops have their own skills.

## Proving a change

RunCPM assembles and runs CP/M programs. z88dk-ticks debugs a finished `.COM`, and that is the stronger correctness check for a repair.

| Job | Tool |
|-----|------|
| Assemble a `.AS` file. Run a `.COM` that needs a CCP, a command tail, or files | RunCPM, `/usr/local/bin/runcpm`. The drive and the ZAS command are in `tool-zas`. A program that does not read the console is `printf 'NAME\rEXIT\r' \| runcpm` from that drive root |
| Debug a finished `.COM`: exit byte, instruction trace, breakpoints, cycles | `z88dk-ticks -mz80 file.com` (`/data/z88dk/bin/z88dk-ticks`). The file loads at `0100h`. Calls to 0 and 5 are BDOS. After `_exit` the low byte of the status word is at `0080h` (`cpm/_EXIT.AS`), and ticks returns that byte. At startup that address is the command tail (`library-cpm`). `-trace` disassembles. `-d` is the debugger. `-start`, `-end`, and `-pc` bound a count. Usage is bare `z88dk-ticks`. `-h` is read as a filename |

ZAS writes an `.OBJ`. An `.OBJ` does not run. `LINQ` on the RunCPM disk links it (`target-cpm`).

`zcc +cpm` is sccz80. It can logic-check C that does not depend on the registers this code generator returns. A change in `gen/*.AS` is proven by running the bytes ZAS produced.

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
