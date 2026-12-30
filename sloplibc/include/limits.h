#ifndef SLOP_LIMITS_H
#define SLOP_LIMITS_H

/*
 * Sizes of the integer types (C17 5.2.4.2.1) on x86_64, and the POSIX limits that are
 * fixed on Slopinux. A limit that depends on the file system or the user is only the
 * value that is always allowed.
 */

#define CHAR_BIT   8
#define SCHAR_MIN  (-SCHAR_MAX - 1)
#define SCHAR_MAX  127
#define UCHAR_MAX  255
#define CHAR_MIN   SCHAR_MIN
#define CHAR_MAX   SCHAR_MAX
#define SHRT_MIN   (-SHRT_MAX - 1)
#define SHRT_MAX   32767
#define USHRT_MAX  65535
#define INT_MIN    (-INT_MAX - 1)
#define INT_MAX    2147483647
#define UINT_MAX   4294967295U
#define LONG_MIN   (-LONG_MAX - 1L)
#define LONG_MAX   9223372036854775807L
#define ULONG_MAX  18446744073709551615UL
#define LLONG_MIN  (-LLONG_MAX - 1LL)
#define LLONG_MAX  9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL

/* Only the "C" locale exists (D-014): one byte is one character. */
#define MB_LEN_MAX 1

/* POSIX <limits.h>. */
#define SSIZE_MAX     LONG_MAX
#define ATEXIT_MAX    32    /* stdlib.h: atexit */
#define HOST_NAME_MAX 64
#define LINE_MAX      2048
#define NAME_MAX      255   /* bytes in one name, without the NUL */
#define PATH_MAX      4096  /* bytes in a path, with the NUL */
#define PIPE_BUF      4096  /* a write to a pipe up to this size is not split */

#endif
