---
name: library-cpm
description: >
  CP/M startup in cpm/: the Z80 CPU test, ZCPR3, exact file sizes, PIPEMGR,
  bdos return values, and the SIGINT poll. Use when editing the CRT, BDOS,
  or signals, or when an 8085 binary will not start. /library-cpm
---

# Library — `cpm/`

The Z80 CRT is `cpm/ZCRTCPM.AS`. The same CPU test is in `ZNRTCPM.AS`, `ZRRTCPM.AS`, and the Z280 CRT variants. Why `jp po` means different things on a Z80 and an 8085 is in `cpu-8085`. This file is the instruction sequence.

## Startup

The image begins with a DOS stub (`0EBh, 04h`, then `0C3h` and a word) so an MS-DOS load prints a message and exits. The word is `defw`, not `jp`, so `zas -j` cannot turn it into a relative branch.

```text
begin:
	sub	a
	jp	po,okver
	ld	de,bvmes
	ld	c,9
	jp	5
```

`bvmes` is `This CP/M program requires a Z80 CPU.` A failed test prints it and jumps to BDOS at address 5. The flag reason that test rejects an 8080 and an 8085 is in `cpu-8085`. Leave the test in place while the Z80 helpers are still linked. An 8085 port is a separate CRT and a separate `gen/` set.

After the test, HL is checked as a ZCPR3 environment: page starts with `0C3h`, byte at offset `1Bh` is 0, the next byte equals the page, and offset 3 is the five characters `Z3ENV`. A hit is stored in `__z3env` and later pushed as the third argument to `main`. A miss stores 0.

The memory check is `__Hbss` against the BDOS base at address 6, minus 256 bytes (`dec h`). Failure prints `Not enough memory to run.` and jumps to 0. SP is then set to the BDOS base. BSS is cleared with `ldir`. Arguments come from the command tail at `0080h`. `main` is called as `main(argc, argv, z3env)`.

CP/M version is BDOS function 12. MP/M (`H == 1`) and CP/M 2.2 (`L < 30h`) skip the RSX. CP/M Plus increments `__exact` from `'C'` to `'D'` (DOSplus exact-size mode). BDOS function 60 is probed for the RSX name `PIPEMGR`. A hit calls `__initrsx` and sets `__piped`.

`sbrk` refuses to come within 1024 bytes of SP and returns -1 (`gen/SBRK.AS`). `brk` stores its argument with no check.

## bdos

`cpm/BDOS.AS` (Jon Saxton, 2012) replaces `bdos` and `bdoshl`. One function: `short bdos(short func, ...)`. The result is B in H and A in L, with no sign extension of an 8-bit result. Callers that tested `< 0` for an 8-bit error must test `(rc & 0xFF) == 0xFF`.

On CP/M Plus, A = 0xFF with an extended error in B is not a universal error. Function 25 (login vector) and function 31 (DPB address) can return 0xFF in A legally. The body of the errno path was not line-audited; the header comment is the contract above. Password support stays off unless `PWDREC` is enabled and the module is rebuilt.

## Time

`cpm/TIME.C` reads the CP/M date with BDOS function `CPMGDAT` and converts it through `convtime`. `clock` is in that file. CP/M has no processor-time counter, so `clock` returns `(clock_t)-1`. `CLOCKS_PER_SEC` is 1. `difftime` is in `float/DIFFTIME.C` (`library-float`) because it calls `altof`.

`cpm/MKTIME.C` normalizes `tm_sec`, `tm_min`, `tm_hour`, `tm_mday`, and `tm_mon` into range, then sets `tm_yday` and `tm_wday`. `tm_wday` uses the same `(days + 4) % 7` count as `gmtime`, with Sunday as 0. The old body left the caller's `tm_wday` and `tm_yday` alone, and a month past December indexed past `monthDays`. `timezone` stays after `mktime` in the library. After `libr r`, 2 January 1970 was 86400 with `tm_wday` 5 and `tm_yday` 1, month 12 of 1970 became 1 January 1971, and day 0 of January 1970 became 31 December 1969.

## Signals

`cpm/SIGNAL.C`: only `SIGINT` is accepted. Any other signal returns `(signal_t)-1`. `SIG_DFL` exits with `-SIGINT`. `SIG_IGN` returns. `_sigchk` polls BDOS console status and runs only from `cpm/READ.C` and `cpm/WRITE.C`. It is not an asynchronous interrupt. `signal_t` is `void *`. `NSIG` is 1 outside `#ifdef unix`.
