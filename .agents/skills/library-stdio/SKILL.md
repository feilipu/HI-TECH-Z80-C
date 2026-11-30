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

On the Z80, `dist/STDIO.H` sets `BUFSIZ` to 512 and `_NFILE` to 8. `_iob` is that many `FILE`s. `offsetof` casts to `unsigned`.

`_IOMYBUF` set means the user owns `_base` and `fclose` must not free it. Clear means the library allocated it and `fclose` calls `_buffree`. `stdio/FCLOSE.C` and `stdio/SETBUF.C` agree. Do not invert the flag.

## Confirmed

`stdio/EXIT.C` runs the `atexit` list in reverse, then `_cleanup`, then `__exit`. The list holds 32 functions. A 33rd `atexit` returns non-zero. The old `exit` called `_cleanup` only. A program that registered two handlers and returned 4 came back as 42: the later handler ran first. `atexit` is in this file so the list stays next to `exit`.

`stdio/GETS.C`, `gets`: calls `fgets(s, -1, stdin)` and strips the last character only when it is a newline. A line that ends at EOF keeps its last data character. Immediate EOF returns NULL. The old body always wrote `s[strlen(s)-1] = 0`. A 128-byte file of `A` with no newline returned ticks status 4. The same program after `libr r` returned 42, and a newline-terminated line still came back without the newline. The existence of `gets` is not the bug.

`fgets(s, 1, f)` stores a NUL and returns `s`. The old body decremented `n` to 0, skipped the loop, and returned NULL because nothing was stored (ticks status 4). The same program after `libr r` returned 42: the buffer was empty, the following `fgets` still read the line, and an immediate EOF still returned NULL. The `--n` guard still stops a write past the buffer. A count below 1 is unchanged.

`stdio/PERROR.C` prints the prefix only when it is not a null pointer and not empty, then `": "`, then `strerror(errno)`. A null prefix used to be passed to `putc` through address 0. An empty prefix printed a stray colon. `errno` of -1 indexed `sys_err[-1]`. `dist/STDIO.H` declares `perror`. After `libr r`, an empty prefix with `errno` 0 was `Unknown error`, `errno` -1 with prefix `x` was `x: Unknown error`, `errno` 7 was `e: File not found`, and a null prefix did not crash.

`setvbuf` with `_IONBF` clears `_base`, `_ptr`, and `_size`, and sets `_IONBF`. `setbuf(f, 0)` takes that path. The old body left `_size` at `BUFSIZ`, so `fputc` stored through address 0 and the file stayed empty while `fputc` returned the character. After `libr r`, `setbuf(f, 0)` then `fputc('A', f)` wrote that byte. `_flsbuf` already writes one byte when `_size` is 0.

`stdio/UNGETC.C` pushes one character. When `_ptr` is already `_base`, it steps the pointer forward, stores the character, and increments `_cnt`. The old body skipped that increment, so `fseek` to the start, `ungetc('X')`, then `fgetc` returned the file's first byte and the pushed character was gone. After `libr r` the same program returned 42: the first read was `X` and the next was `A`.

`fflush(NULL)` flushes every stream whose last operation was a write (`_IOWRT` and `_IODIRN`). It does not touch a read buffer. The old body loaded `_flag` through address 0, so the pending bytes stayed in the buffer (ticks status 5). After `libr r` the same program returned 42: the file held `ZQ` before `fclose`.

`stdio/BUF.C` `_bufallo` returns NULL when `sbrk` returns -1 (`gen/SBRK.AS`). `setvbuf` then returns -1. The old body handed back `(char *)-1`, and `setvbuf` treated that pointer as a buffer: with the heap full, ticks status was 4 and `stdout->_base` was `(char *)-1`. The same program after `libr r` returned 42. `fopen` of a new file still succeeded before the heap was full. `freopen` maps a null buffer onto the existing `(char *)-1` failure path. `_flsbuf` treats a null buffer as no buffer. A user buffer that replaces a library buffer is passed to `_buffree` first. `_IOMYBUF` set still means the user owns the buffer.

## Not the bug

`fopen` / `freopen` mode fall-through: `'r'` is 0, `'a'` is 1, `'w'` is 2. `'+'` sets `_IORW`. `'b'` sets `_IOBINARY`. Append seeks to the end only for mode 1. `'w+'` creates, closes, and reopens for update. Failure when the allocated base is `(char *)-1` is handled on that path.

`_bufallo` / `_buffree` share a freelist of `BUFSIZ` unions. The buffer address is the union address, so the free cast lines up.

## C89 names

`clearerr` clears `_IOERR` and `_IOEOF`. `clrerr` and `clreof` still clear one flag each. Those two macros take a pointer: `clrerr(&f)` becomes `&f->_flag`, which is not the flag.

`fdopen` is in `stdio/FOPEN.C`. It adopts the descriptor `open` or `creat` already stores in `_file`. It does not open, create, or truncate. A null return leaves that descriptor open. Append mode seeks to the end, the same as `freopen`.

`vfprintf` is in `stdio/FPRINTF.C` and `vsprintf` is in `stdio/SPRINTF.C`. `va_start` stores the address of the first varying argument, stepping at least an `int` (`dialect-kr`). The wrapper passes that pointer to `_doprnt`. `printf` and `fprintf` return that count. `vsprintf` returns the pointer difference, as `sprintf` does.

`fgetpos` and `fsetpos` are in `stdio/FSEEK.C`. `fpos_t` is `long`. They call `ftell` and `fseek`.

`tmpnam` builds `Tdddd.$$$` and returns the first name `open` cannot read. `TMP_MAX` is 25. `tmpfile` opens that name with `"w+b"` and `fclose` unlinks it. The name is kept in `stdio/FCLOSE.C`. `rename` was already `cpm/RENAME.C`. `stdio.h` now declares it.

A program that called the missing names used to fail the link (`_fdopen`, `_tmpnam`, `_tmpfile`, `_fgetpos`, `_fsetpos`, `_vfprintf`, `_vsprintf`). `clearerr` was compiled as `_clearerr`. The same program after `libr r` returned 42.

## printf and scanf

`stdio/DOPRNT.C` and `float/DOPRNT.C` handle `d`, `i`, `u`, `o`, `x`, `c`, `s`, and `l`. Upper case `D`, `O`, and `X` are long. The float copy also handles `e`, `f`, `g`, and `U`. There is no `p` or `n`. `%%` prints `%` through the default case. A null `%s` prints `(null)`. The destination `FILE` is a static. A printf that re-enters printf corrupts the outer call. That stays. The field width, precision, and `*` width are `int`. A negative `*` width sets the left flag and then uses the positive width. The old width was an `unsigned char`, so `%300s` wrote 44 characters and `%*s` of -5 padded on the left with 251 spaces. `gen/PNUM.C` and `float/FNUM.C` take that width as an `int` as well. After `libr r`, `%300s`, `%300d`, `%*s` of -5, and `%300f` with `-LF` were 300 characters, and the negative width was left-justified.

`stdio/DOSCAN.C` and `float/DOSCAN.C` handle `d`, `u`, `o`, `x`, `s`, `c`, and `l`. The float copy also handles `f`. `%h` changes nothing, because `short` is `int`. A leading `+` is accepted on an integer conversion, the same way `-` is. `sscanf("+12", "%d")` used to assign nothing. After `libr r` it assigned 12, with `LIBC` and again with `-LF`. `%i` is base 0: a leading `0x` is hex when a hex digit follows, and a leading `0` is octal. `sscanf("010", "%i")` is 8 and `sscanf("0x10", "%i")` is 16. `sscanf("0x", "%i")` is 0 and leaves the `x`. There is no `%p`, `%n`, or scan set. `%s` still stops when the character equals the next character of the format. The field width was a `char`, so an unlimited `%s` stopped after 256 characters. It is an `int`. A program returned 70: `%i` printed `i`, `%u` assigned nothing, and a 300-character `%s` was short. `%d`, `%5s`, and a negative `%d` were already right. The same program returned 42 with `LIBC` and again with `-LF`.

`_doprnt` counts characters in `pputc` and returns that count, or `EOF` when `putc` fails. `printf("hi")` used to return an indeterminate value (ticks status 1). After `libr r` it returned 2, with `LIBC` and again with `-LF`. The count is a static, so a printf that re-enters printf still corrupts the outer call. Do not make it re-entrant.
