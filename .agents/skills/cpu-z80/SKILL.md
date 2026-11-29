---
name: cpu-z80
description: >
  Z80 instructions the HI-TECH runtime actually depends on: IX frame, exx,
  djnz, relative jr, ldir, cpdr, and the flags those helpers read.
  Use when editing gen/*.AS, cpm/*.AS, or float/*.AS, or when deciding
  whether a helper can run on an 8085. /cpu-z80
---

# CPU — Z80 as this tree uses it

ZAS mnemonics are Zilog (`ld a,b`, `jp nz`, `ex de,hl`). Operand order is destination, source. This is not an 8080 source tree and not an 8085 source tree.

## Registers the ABI uses

IX is the frame pointer after `csv` (`compiler-hitech`). IY is saved and restored by `csv`, and `rcsv` borrows it as a temporary return address. The alternate register set (`exx`, `ex af,af'`) is used by long multiply, long divide, and the relational helpers. Those routines are not re-entrant with respect to the alternate set.

Flag register, bit 7 to bit 0: S Z Y H X P/V N C. P and V are one bit. There is no K flag.

## Flag facts these helpers rely on

| Instruction | What the runtime assumes |
|-------------|--------------------------|
| `cp` | Unsigned compare. Carry means the accumulator was smaller. `strcmp` uses this, so high bytes compare as unsigned |
| `sbc hl,hl` | HL becomes 0 or -1 from the incoming carry. `strcasecmp` turns that into -1 or +1 |
| `add hl,hl` | Shifts HL left one. Carry is the bit that left. Z is set when the result is 0. `ret z` after it is a real zero test |
| `djnz` | Decrements B, then jumps if B is not 0. If B is already 0, it runs 256 times |
| `sra` | Arithmetic right shift. Bit 7 is the sign. Z is updated |
| 16-bit `inc` / `dec` | Do not set Z. A loop that needs "count hit zero" must test the pair through A, or use `djnz` on B |

## Ops that make a helper Z80-only

An 8085 cannot execute these. `cpu-8085` lists the replacements. Do not "port" a file by assembling it unchanged.

| Op in this tree | Where it shows up |
|-----------------|-------------------|
| `jr`, `djnz` | almost every `gen/*.AS` loop |
| `exx`, `ex af,af'` | `LDIV.AS`, `LMUL.AS`, `LRELOP.AS`, `FRELOP.AS` |
| IX, IY | `CSV.AS`, `RCSV.AS`, `LONGJMP.AS`, `LDIV.AS` |
| `ldir` | `BMOVE.AS` |
| `cpdr` | `STRRCHR.AS` |
| `sll` | `BITFIELD.AS` only |

`sll` is not a documented Zilog mnemonic. Documented left shift is `sla` (0 enters bit 0). The undocumented op often spelled `sll` shifts left and inserts 1. `bfext` / `bfins` build a mask by starting at 1, repeating `sll` `width` times, then decrementing. That mask is correct only if `sll` inserts 0. Confirm the byte ZAS emits before changing bitfield code. Do not replace `sll` with `sla` on a guess, and do not replace it with a sequence that inserts 1.

## `bmove`

`gen/BMOVE.AS` is `ldir`. It copies low to high. Overlap is safe when the destination is above the source (`calloc` spreads a 0 that way). Overlap the other way corrupts. There is no `memmove` in the CP/M build.
