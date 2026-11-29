---
name: library-stdio
description: >
  HI-TECH stdio faults and the FILE contract. fgets(n==1) returns
  the empty string. gets strips a newline only. setvbuf rejects an
  sbrk failure.
  Use when editing stdio/, or when printf, fopen, or buffering looks wrong.
  /library-stdio
---

# Library — `stdio/`

On the Z80, `dist/STDIO.H` sets `BUFSIZ` to 512 and `_NFILE` to 8. `_iob` is that many `FILE`s. `offsetof` in this header returns `int`.

`_IOMYBUF` set means the user owns `_base` and `fclose` must not free it. Clear means the library allocated it and `fclose` calls `_buffree`. `stdio/FCLOSE.C` and `stdio/SETBUF.C` agree. Do not invert the flag.

## Confirmed

`stdio/EXIT.C` runs the `atexit` list in reverse, then `_cleanup`, then `__exit`. The list holds 32 functions. A 33rd `atexit` returns non-zero. The old `exit` called `_cleanup` only. A program that registered two handlers and returned 4 came back as 42: the later handler ran first. `atexit` is in this file so the list stays next to `exit`.

`stdio/GETS.C`, `gets`: calls `fgets(s, -1, stdin)` and strips the last character only when it is a newline. A line that ends at EOF keeps its last data character. Immediate EOF returns NULL. The old body always wrote `s[strlen(s)-1] = 0`. A 128-byte file of `A` with no newline returned ticks status 4. The same program after `libr r` returned 42, and a newline-terminated line still came back without the newline. The existence of `gets` is not the bug.

`fgets(s, 1, f)` stores a NUL and returns `s`. The old body decremented `n` to 0, skipped the loop, and returned NULL because nothing was stored (ticks status 4). The same program after `libr r` returned 42: the buffer was empty, the following `fgets` still read the line, and an immediate EOF still returned NULL. The `--n` guard still stops a write past the buffer. A count below 1 is unchanged.

`stdio/BUF.C` `_bufallo` returns NULL when `sbrk` returns -1 (`gen/SBRK.AS`). `setvbuf` then returns -1. The old body handed back `(char *)-1`, and `setvbuf` treated that pointer as a buffer: with the heap full, ticks status was 4 and `stdout->_base` was `(char *)-1`. The same program after `libr r` returned 42. `fopen` of a new file still succeeded before the heap was full. `freopen` maps a null buffer onto the existing `(char *)-1` failure path. `_flsbuf` treats a null buffer as no buffer. A user buffer that replaces a library buffer is passed to `_buffree` first. `_IOMYBUF` set still means the user owns the buffer.

## Not the bug

`fopen` / `freopen` mode fall-through: `'r'` is 0, `'a'` is 1, `'w'` is 2. `'+'` sets `_IORW`. `'b'` sets `_IOBINARY`. Append seeks to the end only for mode 1. `'w+'` creates, closes, and reopens for update. Failure when the allocated base is `(char *)-1` is handled on that path.

`_bufallo` / `_buffree` share a freelist of `BUFSIZ` unions. The buffer address is the union address, so the free cast lines up.

## Not reviewed

`DOPRNT.C` and `DOSCAN.C` (printf and scanf) were not line-audited. Do not claim they match C89, and do not invent a format bug without reading them.
