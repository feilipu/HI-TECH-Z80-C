# HI-TECH Z80 C — agent instructions

Project rules for work in this tree. The compiler is HI-TECH C v3.09 for CP/M. The language is K&R C plus the small ANSI surface this release actually implements. The code generator's runtime is `gen/*.AS`. The compiler passes themselves are binaries in `dist/`.

## Canonical skill root

| Path | Role |
|------|------|
| `.agents/` | Only real tree of agent skills |
| `.grok` | Symlink to `.agents` |
| `.claude` | Symlink to `.agents` |

Resolve realpath before reading a skill. If that path was already loaded through another symlink, do not read it again. Do not add a second always-on file that repeats this one.

Skills load when the task matches their `description`. Do not bulk-read `.agents/skills/` or `doc/HTCZ80.TXT`.

## Hard rules

1. K&R shape is not a defect. Implicit `int`, old-style definitions, and missing prototypes in a `.C` body are normal. Do not modernize them unless the task is a real bugfix.
2. Judge a bug against three contracts, in order: the K&R meaning, the header this tree ships, and the Z80 ABI the code generator emits. A C89 mismatch is a finding only when a shipped header claims that C89 function.
3. `gen/*.AS` is the compiler runtime. Edit it when the generated code calls the wrong helper. Do not treat `dist/*.COM` as source.
4. C names are exported with one leading underscore (`_atoi`). Code-generator helpers have none (`csv`, `adiv`, `lmul`, `bfext`). A few runtime symbols use two (`__Hbss`, `__getsp`).
5. `char` is signed. `int` is 16 bits. `long` is 32 bits. `float` and `double` are the same 32-bit format (`library-float`).
6. The CP/M startup rejects an 8080 and an 8085 (`library-cpm`). Do not emit 8085 extended ops into `gen/` until `tool-zas` grows a real 8085 mode.
7. One fact, one skill. The index below is the map. If a skill and a source line disagree, the source line wins: open that one file.

## Skill index

Flat layout. Directory name equals the YAML `name:`. No category folders.

### Language and compiler

| Skill | When |
|-------|------|
| `dialect-kr` | Is this K&R, a C89 gap, or a real bug? Types, headers, varargs |
| `compiler-hitech` | Passes, ABI, frame, helper names the code generator calls |

### CPU

| Skill | When |
|-------|------|
| `cpu-z80` | Z80 flag table and opcode map; ops this runtime actually uses |
| `cpu-8085` | 8085 port, extended ops, which current helpers are illegal there |

### Assembler

| Skill | When |
|-------|------|
| `tool-zas` | ZAS syntax, and assembling a `.AS` file under RunCPM |
| `style-zas` | Writing or editing a `.AS` file in this tree |

### Libraries and target

| Skill | When |
|-------|------|
| `library-gen` | `gen/` runtime: multiply, divide, strings, memory, ctype |
| `library-stdio` | `stdio/` : `FILE`, `gets`, `setvbuf`, printf/scanf |
| `library-float` | `float/` format, compare, math, `float.h` constants |
| `library-cpm` | `cpm/` startup, BDOS, BIOS, signals, exit |
| `target-cpm` | TPA, stack, rebuild, and the RunCPM disk that holds C, LINQ, and LIBC |

### Method

| Skill | When |
|-------|------|
| `methodology-review` | Classify a finding, and prove a repair with RunCPM or z88dk-ticks |

## Provenance

The flat `.agents/skills/<name>/SKILL.md` layout matches other agent packs used for Z80 and 8085 work. Those packs are not inputs. Do not open them to answer a question about this tree. `cpu-z80` holds the Z80 opcode and flag map. Do not open another pack to re-derive a flag. This file is the last place that mentions them.
