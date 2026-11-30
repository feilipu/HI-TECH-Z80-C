# Library repairs

These are the C library repairs in release V3.09-21a, dated 30 November 2026. Each one was proved before the module was replaced. A shared module is in `dist/LIBC.LIB` and `z280dist/LIB280C.LIB`, or in `dist/LIBF.LIB` and `z280dist/LIB280F.LIB` when it belongs to the floating-point library.

## 1. memcpy returns the destination

The shipped `memcpy` copied the bytes and returned a null pointer, because the copy loop left HL at 0. The repaired module saves the original destination and returns it.

## 2. memcmp compares bytes as unsigned char

`memcmp` subtracted the bytes as signed `char` values, so `0x80` compared below `0x01`. Each byte is now cast to `unsigned char` before the subtract.

## 3. strtok is the two-argument function

`STRING.H` declares `strtok` with two arguments, but the body copied into a caller buffer and returned the remainder of the source. It now skips leading delimiters, terminates the token in place, and resumes from a static pointer when the first argument is null. The old four-argument copier remains in the file as `tokscan`, and `STRING.H` declares it.

## 4. gets strips a newline only

`gets` always wrote a NUL over the last stored character, so a line that ended at EOF lost its last byte. It now removes a character only when that character is a newline. An immediate EOF still returns NULL.

## 5. realloc allocates the new block first

`realloc` freed the caller's block and then called `malloc`. When the heap was full, the grow failed and the next allocation was given that same pointer. A null pointer is now `malloc`. Otherwise the new block is allocated first, and a failed grow leaves the old block busy.

## 6. free(NULL) does nothing

`free(NULL)` cleared the busy flag in the header below address 0, the byte at `0xFFFF`. It now returns immediately when the pointer is null.

## 7. setvbuf rejects an sbrk failure

When `sbrk` failed, the buffer allocator returned that failure pointer and `setvbuf` treated it as a buffer. The allocator now returns NULL, and the existing test in `setvbuf` returns -1.

## 8. calloc rejects a product that does not fit

`calloc` multiplied the count and the size in a signed `int`, so `calloc(300, 300)` returned a wrapped block. The multiply is unsigned. When the size is non-zero and the count does not fit in 16 bits, `calloc` returns NULL.

## 9. malloc rejects a request the rounding would wrap

The rounding expression wraps when the request is 65531 bytes or more, and `malloc` returned a tiny block. It now returns NULL when that sum wraps and the request is not zero. `malloc(0)` is unchanged.

## 10. qsort indexes the pivot without a signed overflow

The pivot `(i + j) / 2` overflowed a signed add once both ends passed about 16383, and a sort of 16416 bytes did not finish. The indexes and the explicit stack are unsigned, and the pivot is `i + (j - i) / 2`. A count below 2 returns immediately.

## 11. ctype classifies values 128..255 as controls

`_ctype_` stopped after character 127, so an `int` in 128..255 read past the table. The table now has 128 more control entries. The slot for EOF is unchanged.

## 12. isprint is false for the space controls

`isprint` included the space class, so tab, newline, vertical tab, form feed, and carriage return were printable. A blank bit is set on space only, and `isprint` tests that bit. `isspace` still tests the space class.

## 13. fgets of one byte returns the empty string

`fgets` of a one-byte buffer stored a NUL and returned NULL. A count that started at 1 now returns that buffer. An immediate EOF still returns NULL.

## 14. FLT_EPSILON matches the 24-bit format

On the Z80, `FLT_EPSILON` and `DBL_EPSILON` were negative and about 1. Both are now `1.19209290e-07`. The 8086 and 68000 half of the header was left as it was.

## 15. atoi and atol skip every isspace character

`atoi` and `atol` skipped only space and tab, so a leading newline produced 0. They now skip every `isspace` character. The digit test uses the byte as `unsigned char`, so a value in 128..255 is not a digit. Overflow still wraps.

## 16. index and rindex find the terminator

`index` tested the NUL before the sought character, so a search for 0 returned NULL. `index` and `rindex` now find the terminator the way `strchr` and `strrchr` do. A failed search returns NULL. The two pairs remain separate modules.

## 17. labs returns the absolute value of a long

`labs` was declared and had no body, so a call did not link. It negates a 32-bit value. `labs(LONG_MIN)` stays negative, which is left as the undefined case.

## 18. memmove copies an overlap and returns the destination

There was no `memmove`. The routine returns the original destination. It copies forward when the destination is at or below the source, and backward when the destination is above the source. A zero count copies nothing.

## 19. memchr scans unsigned bytes

`memchr` and `strerror` were missing. `memchr` compares each byte as `unsigned char`. `strerror` returns the CP/M message for a code in the existing table, and "Unknown error" for a negative code or a code past the table.

## 20. The C-locale searches are in the library

`strcoll`, `strxfrm`, `strcspn`, `strpbrk`, and `strspn` were missing. `strcoll` calls `strcmp`. `strxfrm` copies and returns the length, and a count of 0 writes nothing. The span and break functions walk the set. `strcoll` is ahead of `strcmp` so the one-pass linker can see it.

## 21. div, ldiv, bsearch, and atexit are in the library

`div` and `ldiv` were missing. They divide toward zero through the existing divide helpers. The Z80 and Z280 divide modules stay separate. `bsearch` and `atexit` are in the library, and `bsearch` is ahead of the multiply it calls.

## 22. strtol, strtoul, and strtod

The three conversions were missing. `strtol` and `strtoul` skip whitespace, accept a sign, and read base 0 as decimal, a leading 0 as octal, and `0x` as hex when a hex digit follows. Overflow clamps to the limit and sets `ERANGE`. `strtod` is in the float library. It accepts a leading plus and does not set `errno`.

## 23. The missing stdio names

`clearerr`, `fdopen`, `vfprintf`, `vsprintf`, `fgetpos`, `fsetpos`, `tmpnam`, and `tmpfile` were missing, so a call did not link. `clearerr` clears the error and end-of-file flags. `fdopen` adopts a descriptor that is already open. `fgetpos` and `fsetpos` use `ftell` and `fseek`. `tmpfile` opens a temporary name and `fclose` removes it. `vfprintf` and `vsprintf` pass the varying arguments to the existing formatter.

## 24. clock returns -1 and difftime subtracts

CP/M has no processor-time counter, so `clock` returns -1. `difftime` returns the difference of two `time_t` values as a `double`. It lives in the float library because that conversion is there.

## 25. errno.h defines EDOM and ERANGE

The math routines had no `errno`. `EDOM` is 33 and `ERANGE` is 34, above the CP/M codes. A negative `sqrt`, `log`, or out-of-range `asin` sets `EDOM` and returns 0. `log(0)` sets `ERANGE` and returns 0. `pow` of a negative base with a non-integer exponent sets `EDOM` and returns 0.

## 26. setlocale and localeconv are the C locale

`locale.h` was missing. `setlocale` accepts `"C"`, `""`, and a null pointer, and returns `"C"`. Any other name returns NULL. `localeconv` returns a static C locale: decimal point `"."`, the other strings empty, and the numeric fields `CHAR_MAX`.

## 27. printf %i, scanf %u, and a long scanf field

`printf` of `%i` did not take the decimal conversion, and `scanf` of `%u` assigned nothing. A `scanf` `%s` wider than 255 characters was cut short because the field width was a `char`. `%i` now matches `%d`, `%u` assigns an unsigned value, and the `scanf` field width is an `int`.

## 28. LONG_MIN is the most negative long

`LONG_MIN` was spelled `-2147483648`, which this compiler folded to 0. It is now `(-2147483647L - 1)`.

## 29. offsetof casts to unsigned

`offsetof` cast the byte offset to `int`, so a member at offset 32768 became the long value -32768. Every copy of the macro now casts to `unsigned`.

## 30. va_start steps a char parameter by an int

`sizeof` of a `char` parameter is 1, so the next varying argument was read one byte early. A `long` and a pointer already had the right width. The macro rounds a smaller step up to `sizeof(int)`.

## 31. The gen rebuild lists name the v3.09-4 modules

The generated library lists had dropped the string modules added in v3.09-4. `strdup` is named ahead of `malloc`. `strnicmp`, `stristr`, and `strnistr` are named ahead of the helpers they call.

## 32. intptr_t is a signed int

`intptr_t` was an unsigned typedef, so a pointer at `0x8000` compared greater than zero. It is now `int`. The value still converts back to the same pointer.

## 33. malloc rejects a rounded size whose block multiple would wrap

A request near 65278 bytes passed the guard from repair 9. The later block multiple wrapped, `sbrk` of that size succeeded, and the next `malloc` returned NULL. `malloc` now rejects that size before the multiple is formed.

## 34. setbuf of a null buffer clears the size

`setbuf(f, 0)` selected the unbuffered path but left the buffer size at `BUFSIZ`. `fputc` then stored through address 0 and the file stayed empty. The size is now cleared with the buffer pointer.

## 35. strdup is ahead of malloc, strcpy, and strlen

The linker scans a library once. `strdup` called `malloc`, `strcpy`, and `strlen`, which stood earlier, so a program that called only `strdup` failed to link. Those modules now follow `strdup`.

## 36. mktime is ahead of timezone

`mktime` calls `timezone`. That module stood earlier in the library, so a program that called only `mktime` failed with an undefined `time_zone`. `timezone` now follows `mktime` in both C libraries.

## 37. atol, atof, and strtod classify a byte as unsigned char

A signed high byte was used as a subscript of `_ctype_`, and it was sometimes treated as a digit. `atol` of a string beginning with `0xC3` was not 0. The classification and the digit value now use the byte as `unsigned char`.

## 38. atof accepts a leading plus

`atof("+12")` returned 0. The sign test now accepts `+` the way `strtod` already did. A leading minus is unchanged.

## 39. strftime of a zero size returns 0

A size of 0 made `maxs - 1` wrap, so `%Y` returned 4 and stored a digit in the caller's buffer. A zero size now returns 0 and writes nothing.

## 40. perror skips an empty prefix

A null prefix was printed through address 0. An empty prefix left a stray colon. A negative `errno` indexed before the message table. `perror` now prints a prefix only when it is a non-empty string, and it uses `strerror` for the code.

## 41. RELIBGEN names the v3.09-4 string modules

`RELIBGEN.SUB` still stopped at `xtoi`, so a gen rebuild omitted the modules from repair 31. `strdup` is named before `malloc`, and the callers of `toupper` and `rcsv` are named before those helpers.

## 42. pow sets EDOM when the base is 0 and the exponent is not positive

`pow(0, 0)` and `pow(0, -1)` returned 0 and left `errno` clear. Both now set `EDOM` and still return 0. `pow(0, 2)` stays 0 with `errno` unchanged.

## 43. strftime %x prints the day and month names

The `%x` format passed the day name and the month name to an integer conversion, so the date was garbage. It now uses the string conversion for those two fields.

## 44. ungetc after fseek keeps the pushed character

When the buffer pointer was already at the base, `ungetc` stored the character and left the count at 0. The next read discarded it and refilled from the file. The count is now incremented on that path as well.

## 45. mktime normalizes the broken-down time

`mktime` of 2 January 1970 returned 86400 but left `tm_wday` and `tm_yday` at the caller's values. A month past December indexed past the month-length table. The fields are normalized first, and the weekday and yearday are then set from the same day count `gmtime` uses.

## 46. scanf accepts a leading plus

`sscanf("+12", "%d")` assigned nothing. An integer conversion now skips a leading `+` the way it skips a leading `-`. The float `scanf` uses the same test.

## 47. scanf %i reads decimal, octal, or hexadecimal

`%i` had no base of its own. It is now base 0, the same rule as `strtol`: a leading `0x` is hex when a hex digit follows, and any other leading 0 is octal. `010` converts as 8, `0x10` as 16, and `0x` as 0.

## 48. printf field width is an int

The field width and the precision were narrow, so a width of 300 was truncated and a star width of -5 became a large positive pad. Both are `int` in the integer formatter, the float formatter, `_pnum`, and `_fnum`. A negative star width is left justification.

## 49. printf and fprintf return the character count

`printf` and `fprintf` left an indeterminate value in HL. The formatter now counts each character it writes and returns that count, or EOF if a write failed. `sprintf` still returns the pointer difference. The count is static, beside the existing static `FILE`.

## 50. fflush of a null stream flushes unwritten output

`fflush(NULL)` loaded a flag word through address 0, so a buffered write stayed in memory until `fclose`. A null stream now flushes every stream that has unwritten output. A stream that is only open for reading is left alone.

## 51. strerror names a domain error and a range error

`EDOM` and `ERANGE` sit above the CP/M message table, so `strerror` returned "Unknown error" for both. It now returns "Domain error" and "Range error". A negative code is still "Unknown error".

## 52. LIB280C contains one close module

The Z280 library script named `close.obj` twice, and the linker keeps the first. The second copy has been removed. The object that remains is the one extracted from the library, and the library tail is still `0x1A`.
