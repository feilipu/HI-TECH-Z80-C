---
name: library-stdio
description: >
  HI-TECH stdio faults and the FILE contract: fgets(n==1) returns NULL,
  setvbuf treats sbrk failure as a buffer. gets strips a newline only.
  Use when editing stdio/, or when printf, fopen, or buffering looks wrong.
  /library-stdio
---

# Library — `stdio/`

On the Z80, `dist/STDIO.H` sets `BUFSIZ` to 512 and `_NFILE` to 8. `_iob` is that many `FILE`s. `offsetof` in this header returns `int`.

`_IOMYBUF` set means the user owns `_base` and `fclose` must not free it. Clear means the library allocated it and `fclose` calls `_buffree`. `stdio/FCLOSE.C` and `stdio/SETBUF.C` agree. Do not invert the flag.

## Confirmed

`stdio/GETS.C`, `gets`: calls `fgets(s, -1, stdin)` and strips the last character only when it is a newline. A line that ends at EOF keeps its last data character. Immediate EOF returns NULL. The old body always wrote `s[strlen(s)-1] = 0`. A 128-byte file of `A` with no newline returned ticks status 4. The same program after `libr r` returned 42, and a newline-terminated line still came back without the newline. The existence of `gets` is not the bug.

`fgets(s, 1, f)` decrements `n` to 0, skips the loop, writes a NUL, and returns NULL because nothing was stored. Callers that pass 1 get NULL rather than an empty string. The `--n` guard is the fix that stopped `fgets` writing past the buffer (README, Mark Ogden). Leave that guard in place.

`stdio/BUF.C` `_bufallo` returns `(char *)sbrk(BUFSIZ)` with no test. `sbrk` failure is HL = -1 (`gen/SBRK.AS`). `setvbuf` accepts that pointer because it only tests the pointer as a boolean, and `(char *)-1` is true. `freopen` does compare `_base` with `(char *)-1`. A second `setvbuf` that installs a user buffer over a library buffer overwrites `_base` without `_buffree`, so the old block leaks. `setvbuf` then sets `_cnt` to 0. The header's C89 rule is to call it before other I/O on that stream.

## Not the bug

`fopen` / `freopen` mode fall-through: `'r'` is 0, `'a'` is 1, `'w'` is 2. `'+'` sets `_IORW`. `'b'` sets `_IOBINARY`. Append seeks to the end only for mode 1. `'w+'` creates, closes, and reopens for update. Failure when the allocated base is `(char *)-1` is handled on that path.

`_bufallo` / `_buffree` share a freelist of `BUFSIZ` unions. The buffer address is the union address, so the free cast lines up.

## Not reviewed

`DOPRNT.C` and `DOSCAN.C` (printf and scanf) were not line-audited. Do not claim they match C89, and do not invent a format bug without reading them.
