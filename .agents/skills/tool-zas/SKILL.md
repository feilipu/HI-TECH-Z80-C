---
name: tool-zas
description: >
  ZAS assembler syntax for this tree: psect, global, defb/defw/defm/defs,
  numeric local labels, and the object file the linker consumes.
  Use when writing or assembling a .AS file, running ZAS under RunCPM,
  or when an 8085 mnemonic is rejected. /tool-zas
---

# Tool — ZAS

`dist/ZAS.COM` is the assembler. Sources in this tree are `.AS` (the makefile suffix is `.as`). ZAS is Zilog. It does not accept 8085 extended mnemonics (`sub hl,bc`, `sra hl`, `rl de`, `ld de,hl+*`, `ld de,sp+*`, `rst v`, `ld (de),hl`, `jp k`, `jp nk`, `ld hl,(de)`). Those bytes are Z80 prefixes here. An 8085 mode does not exist yet (`cpu-8085`).

Several source files named on one command are assembled as one module. Invoke ZAS once per file.

## Running it

On this machine ZAS is already on the RunCPM disk. The disk, `LINQ`, and `$EXEC.COM` are in `target-cpm`. Run `runcpm` from `/opt/RunCPM`. Drive A user 0 is `A/0`, and host names are uppercase. Copy the `.AS` source there. The makefile flags are `-J -X`.

```
cd /opt/RunCPM
cp IMUL.AS A/0/IMUL.AS
(printf 'ZAS -J -X IMUL.AS\r'; sleep 1; printf 'EXIT\r') | runcpm
```

That writes `A/0/IMUL.OBJ`. `sleep 1` covers `IMUL.AS`. A larger source needs a longer sleep before `EXIT`. The log ends with `Terminating RunCPM.` ZAS reads the console, so an `EXIT` already waiting in the pipe is consumed, the CCP stays at `A0>` on stdin EOF, and `runcpm` spins. Kill that process.

The object is the format below. `LINQ` on that disk links it. Which host debugs the linked `.COM` is `methodology-review`.

z88dk-ticks loads a `.COM` at `0100h` and traps calls to addresses 0 and 5. It has no CCP. A `--` argument list is copied to `0080h` only when `--` follows the filename. The FCB at `005Ch` is left empty. The word at address 6 reads `0xC9FE`, the trap bytes, and the CRT treats address 6 as the BDOS base (`library-cpm`). The BDOS file hook lowercases host names. Assemble with RunCPM.

pasmo, the Ubuntu `z80asm`, um80, and z88dk `z80asm` do not accept this syntax. um80 speaks MACRO-80.

## Flags this tree passes

`gen/MAKEFILE` uses `zas -j -x`.

| Flag | Effect |
|------|--------|
| `-J` | Rewrite an in-range `jp` / conditional `jp` to `jr`. Slows assembly by an extra pass. A `defb 0C3h` / `defw` is how the CRT avoids that rewrite (`cpm/ZCRTCPM.AS`) |
| `-X` | The compiler driver documents this as "strip local symbols". The ZAS chapter of `doc/HTCZ80.TXT` does not list `-X`. Do not assume it changes encoding |
| `-N` | Ignore arithmetic overflow in expressions |
| `-U` | Silence undefined symbols. They are already externals |
| `-Ofile` | Object name. Default is the first source with `.obj` |
| `-Llist` | Listing. Empty `-L` goes to the console |
| `-C` | Cross-reference file for the CREF utility |

## Statements

Labels are case-sensitive. Letters, digits, `_`, `$`, `?`. A label cannot start with a digit. `$` alone is the location counter, not a label. Opcode names, register names, and condition names are reserved.

A comment starts at `;` and runs to end of line.

Numeric local labels are `1:` and are referenced as `1b` or `1f` (nearest backward / forward). The number may be 0..65535 and may be reused. `10:` inside a macro is normal. A trailing `b` on a constant is a backward label, so binary constants use `B`, not `b`.

Constants: decimal default; trailing `H`/`h` hex, `O`/`Q` octal, `B` binary; C-style `0x21`. A character constant is one character in single quotes. `'AB'` is only legal as a `defm` operand.

Operators include `+ - * / & ^` (or), `.and. .or. .xor. .not. .shl. .shr. .mod. .high. .low. .eq. .lt. .gt. .ult. .ugt.`, and `< = >`. Dot operators need spaces around them.

## Pseudo-ops the runtime uses

| Op | Use |
|----|-----|
| `psect text` | Code. Flags used here: `global`, `pure`. Example: `psect text,global,pure` |
| `psect data` | Initialized data |
| `psect bss` | Uninitialized. `defs n` reserves n bytes |
| `global a,b` | Defined here means exported. Not defined here means external |
| `defb` / `db` | Bytes, each -128..255 |
| `defw` | Words, little-endian |
| `defm 'text'` | ASCII bytes, no trailing NUL unless you `defb 0` |
| `defs n` | Reserve n bytes |
| `equ` / `defl` | `equ` once, `defl` may be repeated |
| `cond` / `if` / `else` / `endc` | Absolute expression. Zero skips to `else` or `endc` |
| `macro` / `endm` | Name before or after `macro`, then formal parameters |
| `end label` | Optional start address. One per program. CP/M startup uses `end start` |
| `org` | Switches to the absolute psect. Library files do not use it |

Psects are global by default. The linker concatenates a global psect across modules. `ovrld` overlaps them. `abs` loads at zero. The same psect may be reopened later in the file; the linker still joins the pieces. A `psect` name may match a label. They do not clash.

`deff` emits one HI-TECH 32-bit float (`library-float`).

## Object file

`doc/OBJCODE.TXT` is the format `LINQ` reads. Each record is a 16-bit length, an 8-bit type, then that many data bytes (512 max).

| Type | Value | Payload |
|------|-------|---------|
| TEXT | 1 | 32-bit offset, NUL-terminated psect name, bytes |
| PSECT | 2 | 16-bit flags, NUL-terminated name |
| RELOC | 3 | Applies to the previous TEXT record |
| SYM | 4 | Symbols. Debugger classes are dropped by `-X` on the link |
| START | 5 | One start address per module |

Psect flag bits named in that file: GLOBAL `020`, PURE `040`, OVRLD `0100`, ABS `0200`. The linker in `dist/` is `LINQ.COM`, not DRI `LINK`.
