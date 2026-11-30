---
name: cpu-8085
description: >
  8085 facts for a future HI-TECH code generator: flag bits K and V, the ten
  extended ops, and which gen/ and cpm/ helpers are illegal on an 8085.
  Use when adding an 8085 assembly option, reviewing a port of gen/*.AS,
  or when the startup CPU test is in question. /cpu-8085
---

# CPU — 8085, for this compiler

The current runtime is Z80 (`cpu-z80`). This card is the 8085 contract for a new code path. ZAS does not accept these extended mnemonics today (`tool-zas`). Do not emit them into `gen/` until an 8085 mode exists and the startup gate is changed (`library-cpm`).

An 8085 runs the documented 8080 instruction set, plus ten extra ops in the holes the 8080 left. It does not run Z80 prefixes. `CB`, `DD`, `ED`, and `FD` are one-byte extended ops here, not prefixes.

## Flags

Bit 7 to bit 0: S Z K A 0 P V C.

P and V are different bits. `jp pe` / `jp po` test P (parity), not V. K is set by a 16-bit `inc` or `dec` only when the pair rolls from 0 to FFFF. That is not a zero flag. There is no N flag. `cpl` changes no flags.

`sub a` (the startup test) produces 0. On a Z80 the P/V bit is overflow, which is clear, so `jp po` is taken. On an 8085 `jp po` tests parity. Zero has even parity, so `jp po` is not taken. The program prints the Z80-required message and jumps to BDOS. That is why a Z80-clean binary still will not start. See `library-cpm`.

## Extended ops

Zilog spelling to teach ZAS later. The offset on `ld de,hl+*` and `ld de,sp+*` is an unsigned 8-bit value. Times are 8085 clocks. Flag column is S Z K A P V C.

| Bytes | Zilog | Cycles | Flags | Effect |
|-------|--------|--------|-------|--------|
| `08` | `sub hl,bc` | 10 | SZKAPVC | HL = HL - BC. No borrow in |
| `10` | `sra hl` | 7 | -----0C | Arithmetic shift HL right. Z unchanged |
| `18` | `rl de` | 10 | -----VC | Rotate DE left through carry. Z unchanged |
| `28 *` | `ld de,hl+*` | 10 | unchanged | DE = HL + unsigned byte |
| `38 *` | `ld de,sp+*` | 10 | unchanged | DE = SP + unsigned byte |
| `CB` | `rst v` | 12/6 | unchanged | If V is set, call 0040h |
| `D9` | `ld (de),hl` | 10 | unchanged | Store HL at DE |
| `DD` `**` | `jp nk,**` | 10/7 | unchanged | Jump if K is clear |
| `ED` | `ld hl,(de)` | 10 | unchanged | Load HL from DE |
| `FD` `**` | `jp k,**` | 10/7 | unchanged | Jump if K is set |

`*` is one immediate byte. `**` is one immediate word, little-endian. Conditional times are taken/not-taken.

There is no `ld (de),r` except `ld (de),a` and `ld (de),hl`. There is no `srl`, no `bit`, no `djnz`, no relative `jr` (the byte `18` is `rl de`), no `exx`, no IX, no IY.

## What cannot be reused from this tree

| Current helper | Why it is Z80-only |
|----------------|--------------------|
| `csv`, `cret`, `ncsv`, `rcsv` | IX and IY frame |
| `longjmp` | saves IX and IY |
| `LMUL.AS`, `LDIV.AS`, `LRELOP.AS`, `FRELOP.AS` | `exx` |
| `BMOVE.AS` | `ldir` |
| `STRRCHR.AS` | `cpdr` |
| `BITFIELD.AS` | `sll` (CB prefix on a Z80) |
| every `djnz` / `jr` loop | those opcodes are extended 8085 ops |

An 8085 code generator needs its own frame. The IX frame in `compiler-hitech` does not carry over. Locals stay on the stack. Do not add BSS scratch cells to avoid a frame.

`sra hl` does not set Z. `rl de` does not set Z. A following `jp z` tests an older flag.

## Startup

Do not weaken `sub a` / `jp po` in the Z80 CRT to "make 8085 work" while the helpers above are still linked. A separate CRT and a separate `gen/` set are the port. The Z80 CRT stays.

## Last resort

If a later ZAS 8085 mode and this card disagree on bytes, the assembler's listing wins. Public flag tables for the 8085 (separate P and V, K on 16-bit decrement) win over a Z80 manual.
