---
name: style-zas
description: >
  House style for gen/, cpm/, and float/ assembly in this tree: psect text,
  global exports, numeric local labels, and one operation per file.
  Use when adding or editing a .AS runtime helper. /style-zas
---

# Style — `.AS` in this tree

Match the file next to the one you are editing. `tool-zas` is the syntax. `compiler-hitech` is the ABI.

## Shape of a helper

```text
;	what the routine does, and the registers on entry
	psect	text
	global	amul,lmul
amul:
lmul:
	ld	a,e
```

- Tab between opcode and operands. The existing files do this.
- A leading `;` comment states entry registers and which name is signed.
- `psect text` before the first instruction. Data and BSS are separate `psect` switches, not `org`.
- `global` lists every name another module calls. A C function is `_name`. A code-generator helper has no underscore (`csv`, `adiv`, `lmul`). `__Hbss` and `__getsp` keep two.
- Two entry labels on one body are normal when the signed and unsigned operations are the same (`amul` / `lmul`, `shll` / `shal`). Do not merge names that differ (`adiv` versus `ldiv`).
- One operation per file. `CSV.AS` holding `csv`, `cret`, `ncsv`, and `indir` is the exception already in the tree.
- Numeric locals (`1:`, `1b`, `1f`) instead of invented names. Reuse the number once the previous use is out of range.
- A leaf that pops its arguments pushes them back, in the same order. The caller still drops them.

## What not to add

Do not give a helper a C-style underscore to "match the header". CGEN calls the names in `compiler-hitech`. Z280 `OPTIMH` matches the text `call amul`, `call lmul`, `call csv`, and `jp cret`.

Leave `sll` in `BITFIELD.AS`. ZAS encodes it as `sla` (`cpu-z80`). Do not add 8085 extended mnemonics. Do not port a Z80 helper by assembling it for an 8085: the illegal ops are listed in `cpu-z80`. An 8085 body is a new file, with its own frame, and it is not linked into the Z80 CRT (`library-cpm`).

Preserve IX and IY across a C-callable routine, or use `csv` / `cret`. AF, BC, DE, HL, and the alternate set are scratch. `exx` is acceptable in the existing long helpers and nowhere new if the routine must remain re-entrant with respect to the alternate set.
