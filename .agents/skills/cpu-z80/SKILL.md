---
name: cpu-z80
description: >
  Z80 opcode map (flags and T-states) and the instructions the HI-TECH
  runtime actually depends on: IX frame, exx, djnz, ldir, cpdr.
  Use when editing gen/*.AS, cpm/*.AS, or float/*.AS, when a flag after
  add, shift, load, or djnz is in doubt, or when deciding whether a
  helper can run on an 8085. /cpu-z80
---

# CPU — Z80 as this tree uses it

ZAS mnemonics are Zilog (`ld a,b`, `jp nz`, `ex de,hl`). Operand order is destination, source. This is not an 8080 source tree and not an 8085 source tree.

The grids, bytes, and flag columns are in `references/opcodes.md` in this skill. Read that file before changing a test of Z, C, or P/V. A z88dk-ticks trace of the bytes in a linked `.COM` wins if it disagrees with this file or that map.

## Registers the ABI uses

IX is the frame pointer after `csv` (`compiler-hitech`). IY is saved and restored by `csv`, and `rcsv` borrows it as a temporary return address. The alternate register set (`exx`, `ex af,af'`) is used by long multiply, long divide, and the relational helpers. Those routines are not re-entrant with respect to the alternate set.

Flag register, bit 7 to bit 0: S Z Y H X P/V N C. P and V are one bit. There is no K flag.

## Flag facts these helpers rely on

| Instruction | What the runtime assumes |
|-------------|--------------------------|
| `cp` | Unsigned compare. Carry means the accumulator was smaller. `strcmp` uses this, so high bytes compare as unsigned |
| `sbc hl,hl` | HL becomes 0 or -1 from the incoming carry. `strcasecmp` turns that into -1 or +1. Flags are `SZHV1C` |
| `add hl,rp`, including `add hl,hl` | `--H-0C`. Z, S, and P/V stay as they were. Carry is the bit that left. `ret z` after it tests an older Z |
| `ld r,r`, `ld r,(hl)`, `ld r,n`, `ld rr,**` | Flags unchanged. `ld a,h` does not clear a sign left by `xor`. Exceptions: `ld a,i` and `ld a,r` copy IFF2 into P/V |
| `srl`, `sla`, `sra`, `rl`, `rr` | `SZ0P0C`. Z is the result |
| `rlca`, `rla`, `rrca`, `rra` | `--0-0C`. Z is unchanged. Do not follow one with `jp z` |
| `djnz` | Decrements B, then jumps if B is not 0. Sets no flags. If B is already 0, it runs 256 times. A following `jp z` tests an older Z |
| 16-bit `inc` / `dec` | No flags, including Z. A loop that needs "count hit zero" tests the pair through A (`ld a,b` / `or c`), or uses `djnz` on B |
| 8-bit `inc` / `dec` | Z is updated. Carry is unchanged |
| `bit n,r` | Z is set when the bit is 0. Carry is unchanged |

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

`sll` is not a documented Zilog mnemonic. Documented left shift is `sla` (0 enters bit 0). The undocumented op often spelled `sll` is CB 30–37 and inserts 1. ZAS does not emit that byte. `sll e` and `sla e` are both CB 23, `sll l` and `sla l` are both CB 25, and the same row holds for `d` and `h`. The shipped `bitfield` module uses CB 23. `bfext` / `bfins` start at 1, shift `width` times, then decrement, so the mask is right. A width of 0 makes `djnz` run 256 times. No source in this tree emits that width. Leave the mnemonic.

## `bmove`

`gen/BMOVE.AS` is `ldir`. It copies low to high. Overlap is safe when the destination is above the source (`calloc` spreads a 0 that way). Overlap the other way corrupts. There is no `memmove` in the CP/M build.
