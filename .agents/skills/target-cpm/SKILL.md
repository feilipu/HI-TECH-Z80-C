---
name: target-cpm
description: >
  CP/M target facts for HI-TECH Z80 C: TPA at 0100h, stack under the BDOS,
  how LIBC is rebuilt, which headers the shipped library does not satisfy,
  and the RunCPM disk that holds the compiler.
  Use when linking a CP/M program, rebuilding LIBC, judging a missing symbol,
  or running C, LINQ, or LIBR. /target-cpm
---

# Target — CP/M

Programs load at `0100h`. `cpm/ZCRTCPM.AS` pads with `defs 100h` at the start of `text`. The stack is the gap from the BDOS base (address 6) down toward BSS and `sbrk`. The CRT refuses to start unless that gap is at least 256 bytes above `__Hbss`. `sbrk` keeps a further 1024 bytes clear of SP. A large auto array (`qsort`'s 800-byte buffer is the example in `library-gen`) comes out of that same gap.

File size: CP/M 2 records are 128 bytes and the last record's unused count is the low byte of the random-record field. Exact-size mode is selected at startup (`library-cpm`): `__exact` is `'C'` on CP/M 2 and `'D'` on CP/M Plus. Do not recompute a file length as `records * 128` and ignore that byte.

`msx2dist/` is an MSX-DOS port. Do not cite it as the CP/M implementation. `z280dist/` is the Z280 compiler and its `OPTIMH.C`. `huff/*.HUF` are archives, not the sources; the sources are `cpm/`, `gen/`, `float/`, and `stdio/`.

## What a link of `dist/LIBC.LIB` provides

Present, and wrong: see `library-gen` and `library-stdio`. `lmul` and `adiv` were executed and match their contracts.

Absent from `dist/LIBC.LIB`: `system`. `fdopen` adopts an `open` descriptor (`library-stdio`). The declaration list and the `LONG_MIN` spelling live in `dialect-kr`. `labs`, `memchr`, `strerror`, and the C-locale `strcoll` / span functions are in the library (`library-gen`). `setlocale` and `localeconv` are the C locale only. `strtol` and `strtoul` are in `LIBC`. `atof`, `strtod`, and `difftime` are in `dist/LIBF.LIB`. `C file.c` links `LIBC.LIB` only. `-LF` adds `LIBF.LIB`, and that library is scanned before `LIBC`. A helper named only from a `LIBC` module is missed if it lives in `LIBF`. `difftime` is ahead of `ltof` for that reason.

The linker scans a library once. A module that calls another library function has to appear earlier than that function, unless the program already named the callee. `strcoll` is ahead of `strcmp`. `div` is ahead of `idiv`, `cldiv` is ahead of the assembly `ldiv`, and `bsearch` is ahead of `imul`. `strtol` is ahead of `ldiv`, `lmul`, `ladd`, `ctype_`, and `sys_err`. `locale` is ahead of `wrelop`. `strdup` is ahead of `malloc`, `strcpy`, and `strlen`. `malloc` is ahead of `bmove` and `sbrk`. Those five sit at the end of both libraries so a later module can still reach them. `mktime` uses `time_zone`, so `timezone` is after `mktime`. A program that called only `mktime` used to fail with `undefined symbol: _time_zone`. After `timezone` moved to the end, `mktime` of 1970-01-01 returned 0. Moving an existing module is `libr x` to extract it, `libr d` to drop it, then `libr r` of that same object. The tail stayed `0x1A` when the object was the one just extracted. Extract the object from the library being edited. The Z280 helper objects are not the Z80 bytes.

## Rebuild

| Script | What it builds |
|--------|----------------|
| `gen/BUILDGEN.SUB`, `gen/MAKEFILE` | `gen/` modules through `xtoi.as`, plus `locale.c` and the v3.09-4 string modules. `strdup` is ahead of `malloc` (`library-gen`) |
| `stdio/COMPLIBC.SUB`, `stdio/C280LIBC.SUB` | Compile the full library, including those modules |
| `stdio/MAKELIBC.SUB`, `stdio/M280LIBC.SUB` | Link the corresponding objects |
| `cpm/` makefile | CRT and BDOS objects |

`zas` flags are in `tool-zas`. The librarian is `dist/LIBR.COM`. A same-name replace is `libr r libc.lib module.obj`. `libr d` then `libr r` drops one name and adds another, which is what `cpm/BDOS.AS` does for `bdoshl.obj` and `bdos.obj`. Delete plus replace of the same name writes past the library's `0x1A` padding. `stdio/M280LIBC.SUB` used to name `close.obj` twice. The linker keeps the first. The script names it once, and `z280dist/LIB280C.LIB` has that one module. The kept object matches the `libr x` extract, and the tail is still `0x1A`.

Headers ship in `dist/`, not beside the `.C` files. `_HTC_VERSION` in `dist/STDIO.H` is `3.09-21`.

## RunCPM disk

The compiler disk is `/opt/RunCPM`. Run `runcpm` (`/usr/local/bin/runcpm`) with that directory as the current directory. Drive A user 0 is `A/0`. Names are uppercase. Emulator rebuild notes are `/opt/RunCPM/USAGE.txt`.

`dist/HTC-INS.SUB` is the CP/M Plus install. The extract line is `nulu htc-bin.lbr -e A0: -x`. That has been run here with NULU 1.52. `NULU.COM` and `HTC-BIN.LBR` are still on `A/0`. The `.COM`, `.LIB`, and `.OBJ` members match `dist/`. Headers are that same text padded to a 128-byte record. `SET` from the rest of `HTC-INS.SUB` is CP/M Plus and was not run.

`C.COM` is a copy of `C309-21.COM`, the v3.09-21 driver. `C309.COM` is the older driver and is still on the disk. `A/0/ENVIRON` holds `HITECH=0:A:` and `TMP=A:`. `$EXEC.COM` is the program the driver runs to chain CPP, P1, CGEN, OPTIM, ZAS, and LINQ. ZAS invocation is `tool-zas`.

This RunCPM treats `$$$.SUB` on drive A as a submit file. The stock check was `$???????.???`, which also matches `$EXEC.COM`: the CCP runs that file and deletes it. `/opt/RunCPM/RunCPM/disk.h` `_CheckSUB` now names `$$$.SUB` only. Keep that if you rebuild.

Not in `htc-bin.lbr`: `DEHUFF.COM`, `C-ORIG.COM`, `LIBCORIG.LIB`, `LIBFORIG.LIB`. They stay in `dist/`.

ZXCC (https://github.com/agn453/ZXCC) runs these `.COM` files from the host shell, including the `$$EXEC.$$$` batch file. It is not installed. Use it when the command must return to the shell with no CCP session. RunCPM is the disk and the runtime. A finished `.COM` is debugged with z88dk-ticks (`methodology-review`).
