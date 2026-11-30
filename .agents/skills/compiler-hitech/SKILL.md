---
name: compiler-hitech
description: >
  HI-TECH Z80 C v3.09 pipeline and the ABI its code generator emits.
  csv/cret/ncsv/rcsv frames, which helper names have no underscore,
  argument order, and where the runtime lives (gen/*.AS). Use when
  changing generated-code behavior, reading a compiler listing, or
  adding a runtime helper. /compiler-hitech
---

# Compiler — HI-TECH Z80 C

The passes are binaries. The runtime they call is source.

| Order | File | Role |
|-------|------|------|
| driver | `dist/C309.COM` (also `C309-21.COM`) | Runs the passes. `C-ORIG.COM` is the unpatched driver |
| preprocess | `dist/CPP.COM` | |
| parse | `dist/P1.COM` | |
| code gen | `dist/CGEN.COM` | Emits ZAS assembly that calls the helpers below |
| peephole | `dist/OPTIM.COM` | Runs on that assembly, not on hand-written `gen/*.AS` |
| assemble | `dist/ZAS.COM` | `tool-zas` |
| link | `dist/LINQ.COM` | Renamed so it does not clash with the DRI linker. `LIBR.COM` builds `.LIB` |

`gen/*.AS` and `gen/*.C` are the routines CGEN expects to find in `LIBC`. A wrong `adiv` is a compiler bug even though no C statement lives in that file. Z280 speed/size peepholes are a separate optimiser, `z280dist/OPTIMH.C`, and they rewrite `call amul` / `call lmul` / `call csv`. Do not change helper names those patterns match unless you update that file too.

## Stack frame

Caller pushes arguments right to left, then `call`. The callee does not pop them. `cret` returns with the arguments still on the stack. The call site drops them.

`csv` (`gen/CSV.AS`):

```text
pop hl          ; return address
push iy
push ix
ld ix,0
add ix,sp       ; ix points at the saved ix
jp (hl)
```

After `csv`:

| ix offset | Contents |
|-----------|----------|
| 0 | saved IX |
| 2 | saved IY |
| 4 | return address |
| 6 | argument 0 |
| 8 | argument 1 |
| 10 | argument 2 |

`cret` is `ld sp,ix / pop ix / pop iy / ret`. Locals are below IX. The caller still removes the arguments.

`dist/HITECH.H` says the Z80 has one `register` variable. CGEN puts it in that frame. A `register` loop index is still `(ix+d)` after `OPTIM`. BC, DE, and HL are expression scratch. `longjmp` does not need another slot for it (`library-gen`).

`ncsv` is `csv` plus a word stored immediately after the `call ncsv` instruction. That word is added to SP (it is negative) to allocate locals. The return into the function is the address after that word.

`rcsv` (`gen/RCSV.AS`) builds the same frame, then loads argument 0 into HL, argument 1 into DE, argument 2 into BC, and jumps through IY. Helpers that `call rcsv` and finish with `jp cret` are using this preload. Do not reorder those registers.

`indir` is `jp (hl)`.

## What a C call may clobber

`csv` / `cret` preserve IX and IY for the caller. AF, BC, DE, HL, and the alternate set are scratch unless a particular helper documents otherwise. A leaf that never touches IX or IY does not need `csv`. A leaf that pops its own arguments must push them back, because the caller still drops them (`strcpy`, `atoi`).

Return values:

| Result | Where |
|--------|--------|
| `char`, `int`, pointer | HL |
| `long` | HLDE, high word in HL, low word in DE |
| `float` / `double` | same HLDE layout as `library-float` |
| relational helper | flags, not HL. The code generator branches on those flags |

## Helpers CGEN calls

No leading underscore. Signed and unsigned 16-bit multiply are the same entry (`amul` and `lmul`). Signed and unsigned 16-bit divide are not (`adiv` versus `ldiv`).

| Helper | Operation |
|--------|-----------|
| `csv`, `cret`, `ncsv`, `rcsv`, `indir` | frame |
| `amul`, `lmul` | 16-bit multiply. Left in HL, right in DE, product in HL. Both names are one routine |
| `adiv`, `ldiv`, `amod`, `lmod` | 16-bit divide and remainder. `ldiv` here is unsigned int divide, not C89 `ldiv` |
| `almul`, `llmul`, `aldiv`, `lldiv`, `almod`, `llmod` | 32-bit, HLDE |
| `asal*`, `asl*` | assign-op forms. Address in HL, other operand in the usual registers |
| `shll`, `shal`, `shar`, `shlr` | 16-bit shift. Value in HL, count in B |
| `allsh`, `lllsh`, `alrsh`, `llrsh` | 32-bit shift. Value in HLDE, count in B |
| `brelop`, `wrelop`, `lrelop`, `frelop` | compare, result in the flags |
| `bfext`, `bfins` | bitfield extract and insert. Width and offset are the byte after the `call` |
| `iregset` | long-divide argument shuffle. Preserves IY for the memory form |

Known bad helpers are listed in `library-gen`. Do not re-derive them by rereading every file.

## Bitfield byte

`bfext` / `bfins` read one byte after the call:

```text
bits 7..4  offset
bits 3..0  width
```

The memory operand is a 16-bit cell at HL. A width of 0 makes `djnz` run 256 times. A field that does not lie inside those 16 bits is not handled. `bfins` always writes both bytes.

## Optimiser boundary

`OPTIM.COM` rewrites CGEN output. It does not rewrite `gen/*.AS`. A hand edit of a helper is assembled as written. Z280 `OPTIMH` pattern-matches the text `call amul`, `call lmul`, `call csv`, and `jp cret`.
