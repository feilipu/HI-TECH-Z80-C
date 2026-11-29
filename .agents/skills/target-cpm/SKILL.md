---
name: target-cpm
description: >
  CP/M target facts for HI-TECH Z80 C: TPA at 0100h, stack under the BDOS,
  how LIBC is rebuilt, and which headers the shipped library does not satisfy.
  Use when linking a CP/M program, rebuilding LIBC, or judging a missing symbol.
  /target-cpm
---

# Target — CP/M

Programs load at `0100h`. `cpm/ZCRTCPM.AS` pads with `defs 100h` at the start of `text`. The stack is the gap from the BDOS base (address 6) down toward BSS and `sbrk`. The CRT refuses to start unless that gap is at least 256 bytes above `__Hbss`. `sbrk` keeps a further 1024 bytes clear of SP. A large auto array (`qsort`'s 800-byte buffer is the example in `library-gen`) comes out of that same gap.

File size: CP/M 2 records are 128 bytes and the last record's unused count is the low byte of the random-record field. Exact-size mode is selected at startup (`library-cpm`): `__exact` is `'C'` on CP/M 2 and `'D'` on CP/M Plus. Do not recompute a file length as `records * 128` and ignore that byte.

`msx2dist/` is an MSX-DOS port. It has routines this tree's headers declare and this CP/M library does not (`memmove`, `memchr`). Do not cite it as the CP/M implementation. `z280dist/` is the Z280 compiler and its `OPTIMH.C`. `huff/*.HUF` are archives, not the sources; the sources are `cpm/`, `gen/`, `float/`, and `stdio/`.

## What a link of `dist/LIBC.LIB` provides

Present, and wrong: see `library-gen` and `library-stdio`. In particular `_strtok` is the 4-argument copy. `lmul` and `adiv` were executed and match their contracts.

Absent from `dist/LIBC.LIB`: `memmove`, `memchr`, `strerror`, `labs`, `system`, `fdopen`. The declaration list and the `LONG_MIN` spelling live in `dialect-kr`. Commented-out string functions stay out.

## Rebuild

| Script | What it builds |
|--------|----------------|
| `gen/BUILDGEN.SUB`, `gen/MAKEFILE` | Original `gen/` modules through `xtoi.as` only. Drops the v3.09-4 string modules (`library-gen`) |
| `stdio/COMPLIBC.SUB`, `stdio/C280LIBC.SUB` | Compile the full library, including those modules |
| `stdio/MAKELIBC.SUB`, `stdio/M280LIBC.SUB` | Link the corresponding objects |
| `cpm/` makefile | CRT and BDOS objects |

`zas` flags are in `tool-zas`. The librarian is `dist/LIBR.COM`. A same-name replace is `libr r libc.lib module.obj`. `libr d` then `libr r` drops one name and adds another, which is what `cpm/BDOS.AS` does for `bdoshl.obj` and `bdos.obj`. Delete plus replace of the same name writes past the library's `0x1A` padding.

Headers ship in `dist/`, not beside the `.C` files. `_HTC_VERSION` in `dist/STDIO.H` is `3.09-21`.
